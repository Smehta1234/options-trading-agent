"""Real cross-language serialization tests (P03).

Extends the integration smoke gate: Python-serialized envelopes must parse and
validate in the C++ tool, and C++-serialized (natively authored) envelopes must
parse and validate in Python, with exact value equality in both directions.

The C++ tool (agota_contracts_xlang) is expected at
build/release/contracts/agota_contracts_xlang (override with
AGOTA_XLANG_TOOL). CI sets AGOTA_REQUIRE_XLANG=1: a missing tool FAILS this
suite rather than skipping it. Locally the suite skips when no build exists —
build the release preset to run it (docs/DEVELOPMENT.md).
"""

from __future__ import annotations

import os
import shutil
import subprocess
from pathlib import Path

import pytest
from agota.contracts.v1 import critical_pb2 as crit_pb
from agota.contracts.v1 import envelope_pb2 as env_pb
from agota.contracts.v1 import events_pb2 as ev_pb
from agota.contracts.v1 import financial_types_pb2 as fin_pb

from agota_contracts.validation import validate_envelope

_REPO_ROOT = Path(__file__).resolve().parents[2]
_DEFAULT_TOOL = _REPO_ROOT / "build" / "release" / "contracts" / "agota_contracts_xlang"
_INR = fin_pb.CURRENCY_CODE_INR
_USD = fin_pb.CURRENCY_CODE_USD


def _tool_path() -> Path:
    override = os.environ.get("AGOTA_XLANG_TOOL")
    return Path(override) if override else _DEFAULT_TOOL


def _tool_or_skip() -> Path:
    tool = _tool_path()
    if not tool.exists():
        if os.environ.get("AGOTA_REQUIRE_XLANG") == "1":
            pytest.fail(f"cross-language tool missing and required: {tool}")
        pytest.skip(f"cross-language tool not built ({tool}); build the release preset")
    return tool


def _run_tool(tool: Path, *args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(tool), *args], capture_output=True, text=True, timeout=120, check=False
    )


def _python_authored_envelopes() -> dict[str, env_pb.Envelope]:
    """Python-authored messages spanning all three delivery classes."""

    tick = env_pb.Envelope()
    tick.schema_version = 1
    tick.message_id = "py-authored-tick"
    tick.delivery_class = env_pb.DELIVERY_CLASS_TELEMETRY
    tick.payload_type = env_pb.PAYLOAD_TYPE_MARKET_TICK
    tick.emitted_at.epoch_nanoseconds = 1_798_121_730_000_000_000
    tick.sequence = 33
    tick.market_tick.instrument.value = "TCS"
    tick.market_tick.venue.market = fin_pb.MARKET_INDIA
    tick.market_tick.venue.exchange = fin_pb.EXCHANGE_NSE
    tick.market_tick.price.currency = _INR
    tick.market_tick.price.units = 3_500_250_000
    tick.market_tick.last_quantity.units = 150_000_000
    tick.market_tick.event_time.epoch_nanoseconds = 1_798_121_730_000_000_000

    proposal = env_pb.Envelope()
    proposal.schema_version = 1
    proposal.message_id = "py-authored-proposal"
    proposal.delivery_class = env_pb.DELIVERY_CLASS_CRITICAL
    proposal.payload_type = env_pb.PAYLOAD_TYPE_RISK_DECISION
    proposal.emitted_at.epoch_nanoseconds = 1_798_169_400_000_000_000
    proposal.sequence = 103
    proposal.correlation_id.value = "corr-py-authored"
    proposal.expires_at.epoch_nanoseconds = 1_798_169_400_000_000_000 + 300_000_000_000
    decision = proposal.risk_decision
    decision.risk_decision_id.value = "riskd-py-authored"
    decision.proposal_id.value = "prop-py-authored"
    decision.verdict = crit_pb.RISK_VERDICT_REJECTED
    decision.reason_codes.append("POSITION_CAP_EXCEEDED")
    decision.decision_time.epoch_nanoseconds = 1_798_169_400_000_000_000
    decision.risk_config_version = 7

    fill = env_pb.Envelope()
    fill.schema_version = 1
    fill.message_id = "py-authored-fill"
    fill.delivery_class = env_pb.DELIVERY_CLASS_DURABLE
    fill.payload_type = env_pb.PAYLOAD_TYPE_FILL_EVENT
    fill.emitted_at.epoch_nanoseconds = 1_798_121_760_000_000_000
    fill.sequence = 1006
    fill_event = fill.fill_event
    fill_event.fill_id.value = "fill-py-authored"
    fill_event.order_id.value = "ord-py-authored"
    fill_event.venue.market = fin_pb.MARKET_INDIA
    fill_event.venue.exchange = fin_pb.EXCHANGE_NSE
    fill_event.instrument.value = "TCS"
    fill_event.side = ev_pb.ORDER_SIDE_SELL
    fill_event.quantity.units = 50_000_000
    fill_event.price.currency = _INR
    fill_event.price.units = 3_501_000_000
    fill_event.fill_time.epoch_nanoseconds = 1_798_121_760_000_000_000
    fee = fill_event.fees.add()
    fee.kind = ev_pb.FEE_KIND_BROKERAGE
    fee.amount.currency = _INR
    fee.amount.minor_units = 1_050

    conversion = env_pb.Envelope()
    conversion.schema_version = 1
    conversion.message_id = "py-authored-conversion"
    conversion.delivery_class = env_pb.DELIVERY_CLASS_DURABLE
    conversion.payload_type = env_pb.PAYLOAD_TYPE_CURRENCY_CONVERSION_EVENT
    conversion.emitted_at.epoch_nanoseconds = 1_798_177_200_000_000_000
    conversion.sequence = 1025
    record = conversion.currency_conversion_event.record
    record.source_amount.currency = _USD
    record.source_amount.minor_units = 10_001_000
    record.converted_amount.currency = _INR
    record.converted_amount.minor_units = 831_333
    record.rate.source = _USD
    record.rate.target = _INR
    record.rate.numerator = 665
    record.rate.denominator = 8
    record.rounding_mode = fin_pb.ROUNDING_MODE_NEAREST_TIES_EVEN
    record.rate_source = "pinned-daily-usdinr"
    record.rate_timestamp.epoch_nanoseconds = 1_798_177_200_000_000_000
    record.available_from.epoch_nanoseconds = 1_798_177_200_000_000_000 + 1_000_000_000

    return {
        "py_authored_tick": tick,
        "py_authored_risk_decision": proposal,
        "py_authored_fill": fill,
        "py_authored_conversion": conversion,
    }


def test_python_serializes_cpp_parses_and_validates(tmp_path: Path) -> None:
    tool = _tool_or_skip()
    from_dir = tmp_path / "from_python"
    to_dir = tmp_path / "from_cpp_echo"
    from_dir.mkdir()

    authored = _python_authored_envelopes()
    for name, envelope in authored.items():
        (from_dir / f"{name}.bin").write_bytes(envelope.SerializeToString())

    result = _run_tool(tool, "roundtrip", str(from_dir), str(to_dir))
    assert result.returncode == 0, f"C++ roundtrip failed ({result.returncode}): {result.stderr}"

    # The C++ tool echoed every message; Python must parse them back with
    # exact value equality (envelope-for-envelope, field-for-field).
    for name, original in authored.items():
        echo = env_pb.Envelope()
        echo.ParseFromString((to_dir / f"{name}.bin").read_bytes())
        assert echo == original, name
        assert validate_envelope(echo).ok, name


def test_cpp_authored_messages_parse_and_validate_in_python(tmp_path: Path) -> None:
    tool = _tool_or_skip()
    out_dir = tmp_path / "from_cpp"
    out_dir.mkdir()

    # Feed one committed golden through the tool to seed the output directory,
    # then parse the four C++-authored envelopes it also emits.
    golden = _REPO_ROOT / "contracts" / "testing" / "goldens" / "telemetry_tick_usd.bin"
    seed_dir = tmp_path / "seed"
    seed_dir.mkdir()
    shutil.copy(golden, seed_dir / golden.name)
    result = _run_tool(tool, "roundtrip", str(seed_dir), str(out_dir))
    assert result.returncode == 0, result.stderr

    tick = env_pb.Envelope()
    tick.ParseFromString((out_dir / "cpp_authored_tick.bin").read_bytes())
    assert validate_envelope(tick).ok
    assert tick.market_tick.price.units == 512_750_000  # $512.750000
    assert tick.market_tick.price.currency == _USD
    assert tick.market_tick.venue.exchange == fin_pb.EXCHANGE_NASDAQ
    assert tick.sequence == 77

    checkpoint = env_pb.Envelope()
    checkpoint.ParseFromString((out_dir / "cpp_authored_checkpoint.bin").read_bytes())
    assert validate_envelope(checkpoint).ok
    equity = checkpoint.equity_checkpoint
    assert equity.equity.minor_units == 100_279_500
    assert equity.corrections.minor_units == 12_000
    assert equity.previous_equity.minor_units == 100_030_000
    assert equity.level == ev_pb.CHECKPOINT_LEVEL_GLOBAL_DAILY
    assert equity.reward_config_hash == "rewardconfig-v3-ff00aa"

    proposal = env_pb.Envelope()
    proposal.ParseFromString((out_dir / "cpp_authored_proposal.bin").read_bytes())
    assert validate_envelope(proposal).ok
    trade = proposal.trade_proposal
    assert trade.action == crit_pb.ORDER_ACTION_SELL
    assert trade.quantity.units == 25_000_000
    assert trade.proposed_price.units == 3_500_250_000
    assert trade.estimated_risk_bps == 180
    assert trade.confidence_micro == 640_000

    conversion = env_pb.Envelope()
    conversion.ParseFromString((out_dir / "cpp_authored_conversion.bin").read_bytes())
    assert validate_envelope(conversion).ok
    record = conversion.currency_conversion_event.record
    assert record.source_amount.minor_units == 10_001_000
    assert record.converted_amount.minor_units == 831_333
    assert (record.rate.numerator, record.rate.denominator) == (665, 8)
    assert record.rounding_mode == fin_pb.ROUNDING_MODE_NEAREST_TIES_EVEN


def test_cpp_rejects_invalid_envelopes_with_declared_rules(tmp_path: Path) -> None:
    tool = _tool_or_skip()
    goldens = _REPO_ROOT / "contracts" / "testing" / "goldens"
    cases = [
        ("neg_unknown_schema_version.bin", "envelope.schema_version"),
        ("neg_risk_decision_missing_verdict.bin", "riskdecision.verdict"),
        ("neg_fx_same_currency.bin", "exchangerate.same_currency"),
        ("neg_checkpoint_market_missing.bin", "equitycheckpoint.market_required"),
        ("neg_conversion_pair_mismatch.bin", "conversionrecord.pair_mismatch"),
    ]
    for filename, rule in cases:
        result = _run_tool(tool, "expect-reject", str(goldens / filename), rule)
        assert result.returncode == 0, (
            f"{filename}: expected C++ rejection with rule {rule}, "
            f"got rc={result.returncode}: {result.stdout} {result.stderr}"
        )

    # A valid golden must NOT be rejected by the tool.
    ok = _run_tool(
        tool,
        "expect-reject",
        str(goldens / "telemetry_tick_usd.bin"),
        "envelope.schema_version",
    )
    assert ok.returncode != 0  # validation passed, so the expectation fails


def test_truncated_message_fails_in_cpp_tool(tmp_path: Path) -> None:
    tool = _tool_or_skip()
    goldens = _REPO_ROOT / "contracts" / "testing" / "goldens"
    only_dir = tmp_path / "only_truncated"
    only_dir.mkdir()
    shutil.copy(goldens / "neg_truncated_tick.bin", only_dir / "neg_truncated_tick.bin")
    result = _run_tool(tool, "roundtrip", str(only_dir), str(tmp_path / "out"))
    assert result.returncode == 2  # parse failure must be visible, never skipped
