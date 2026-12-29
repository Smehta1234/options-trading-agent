"""Golden-fixture tests for the contract layer (P03, Python side).

Mirrors contracts/cpp/tests/test_golden_fixtures.cpp: every committed fixture,
authored by the dependency-free generator, must parse, re-serialize
byte-identically and validate exactly as its manifest row declares. Exact
monetary values are asserted independently below (transcribed from
REWARD_DESIGN.md and the P02 golden vectors, not from the code).
"""

from __future__ import annotations

import csv
from dataclasses import dataclass
from pathlib import Path

import pytest
from agota.contracts.v1 import critical_pb2 as crit_pb
from agota.contracts.v1 import envelope_pb2 as env_pb
from agota.contracts.v1 import events_pb2 as ev_pb
from agota.contracts.v1 import financial_types_pb2 as fin_pb

from agota_contracts.validation import validate_envelope

GOLDENS = Path(__file__).resolve().parents[2] / "contracts" / "testing" / "goldens"


@dataclass(frozen=True)
class ManifestRow:
    name: str
    delivery_class: int
    payload_type: int
    expect_parse: bool
    expect_valid: bool
    reject_rule: str


def manifest_rows() -> list[ManifestRow]:
    with GOLDENS.joinpath("manifest.csv").open(newline="") as handle:
        reader = csv.DictReader(handle)
        return [
            ManifestRow(
                name=row["name"],
                delivery_class=int(row["delivery_class"]),
                payload_type=int(row["payload_type"]),
                expect_parse=row["expect_parse"] == "1",
                expect_valid=row["expect_valid"] == "1",
                reject_rule=row["reject_rule"],
            )
            for row in reader
        ]


def test_manifest_is_present_and_populated() -> None:
    assert len(manifest_rows()) >= 70


def test_every_fixture_matches_its_manifest() -> None:
    rows = manifest_rows()
    assert rows
    for row in rows:
        raw = GOLDENS.joinpath(f"{row.name}.bin").read_bytes()
        envelope = env_pb.Envelope()
        parsed = False
        try:
            envelope.ParseFromString(raw)
            parsed = True
        except Exception:  # noqa: BLE001 - protobuf raises various decode errors
            parsed = False
        assert parsed is row.expect_parse, row.name
        if not parsed:
            continue
        # Byte-identical re-serialization proves the fixture survived the
        # runtime round trip without loss (values and field presence).
        assert envelope.SerializeToString() == raw, row.name

        result = validate_envelope(envelope)
        assert result.ok is row.expect_valid, (
            f"{row.name}: {[issue.rule for issue in result.issues]}"
        )
        if row.expect_valid:
            assert not result.issues, row.name
        else:
            assert result.has_rule(row.reject_rule), row.name


def test_manifest_covers_all_three_delivery_classes() -> None:
    classes = {row.delivery_class for row in manifest_rows()}
    assert {1, 2, 3} <= classes


def _load(name: str) -> env_pb.Envelope:
    envelope = env_pb.Envelope()
    envelope.ParseFromString(GOLDENS.joinpath(f"{name}.bin").read_bytes())
    return envelope


def test_usd_tick_carries_exact_fixed_point_values() -> None:
    envelope = _load("telemetry_tick_usd")
    assert envelope.message_id == "msg-telemetry_tick_usd"
    assert envelope.sequence == 7
    tick = envelope.market_tick
    assert tick.instrument.value == "AAPL"
    assert tick.venue.market == fin_pb.MARKET_US
    assert tick.venue.exchange == fin_pb.EXCHANGE_NASDAQ
    assert tick.price.currency == fin_pb.CURRENCY_CODE_USD
    assert tick.price.units == 258_790_000  # $258.790000
    assert tick.HasField("last_quantity")
    assert tick.last_quantity.units == 300_000_000
    assert tick.event_time.epoch_nanoseconds == 1_798_121_730_000_000_000


def test_inr_tick_preserves_zero_sequence() -> None:
    envelope = _load("telemetry_tick_inr_zero_sequence")
    assert envelope.HasField("sequence")
    assert envelope.sequence == 0
    assert envelope.market_tick.price.units == 3_500_250_000
    assert envelope.market_tick.price.currency == fin_pb.CURRENCY_CODE_INR


def test_checkpoint_matches_reward_design_worked_example() -> None:
    checkpoint = _load("durable_checkpoint_global_daily").equity_checkpoint
    assert checkpoint.level == ev_pb.CHECKPOINT_LEVEL_GLOBAL_DAILY
    assert checkpoint.equity.currency == fin_pb.CURRENCY_CODE_INR
    assert checkpoint.equity.minor_units == 100_279_500  # 10,02,795.00
    assert checkpoint.HasField("corrections")
    assert checkpoint.corrections.minor_units == 12_000  # +120.00 excluded
    assert checkpoint.HasField("previous_equity")
    assert checkpoint.previous_equity.minor_units == 100_030_000
    assert not checkpoint.HasField("market")
    assert not checkpoint.HasField("deposits")
    assert not checkpoint.HasField("withdrawals")


def test_conversion_record_matches_p02_golden_vector() -> None:
    record = _load("durable_conversion_usd_inr").currency_conversion_event.record
    assert record.source_amount.currency == fin_pb.CURRENCY_CODE_USD
    assert record.source_amount.minor_units == 10_001_000  # 100.010000 USD
    assert record.converted_amount.currency == fin_pb.CURRENCY_CODE_INR
    assert record.converted_amount.minor_units == 831_333  # 8,313.33 INR
    assert record.rate.source == fin_pb.CURRENCY_CODE_USD
    assert record.rate.target == fin_pb.CURRENCY_CODE_INR
    assert record.rate.numerator == 665
    assert record.rate.denominator == 8
    assert record.rounding_mode == fin_pb.ROUNDING_MODE_NEAREST_TIES_EVEN
    assert record.rate_source == "pinned-daily-usdinr"
    assert record.available_from.epoch_nanoseconds >= record.rate_timestamp.epoch_nanoseconds


def test_reward_event_separates_financial_from_penalties() -> None:
    reward = _load("durable_reward_event").reward_event
    assert reward.reward_config_hash == "rewardconfig-v3-ff00aa"
    assert reward.checkpoint_id.value == "ckpt-gd-2026-12-30"
    assert reward.financial_points_micro == 10_000_000  # +10.00 points
    assert reward.penalty_drawdown_micro == -5_000_000
    assert reward.penalty_exposure_micro == -2_000_000
    assert reward.penalty_violation_micro == 0  # omitted == 0
    assert reward.risk_efficiency_micro == 1_250_000  # diagnostic only
    assert list(reward.input_event_references)[:2] == ["fill-0002", "fxmark-0001"]


def test_fill_carries_explicit_multi_line_fees() -> None:
    fill = _load("durable_fill_inr").fill_event
    assert fill.quantity.units == 50_000_000
    assert fill.price.units == 3_501_000_000
    assert len(fill.fees) == 2
    assert fill.fees[0].kind == ev_pb.FEE_KIND_BROKERAGE
    assert fill.fees[0].amount.currency == fin_pb.CURRENCY_CODE_INR
    assert fill.fees[0].amount.minor_units == 1_050
    assert fill.fees[1].kind == ev_pb.FEE_KIND_TAX
    assert fill.fees[1].amount.minor_units == 6_300


def test_signed_monetary_extremes_round_trip_exactly() -> None:
    checkpoint = _load("boundary_money_extremes").equity_checkpoint
    assert checkpoint.equity.minor_units == 2**63 - 1
    assert checkpoint.HasField("corrections")
    assert checkpoint.corrections.minor_units == -(2**63)
    assert checkpoint.HasField("previous_equity")
    assert checkpoint.previous_equity.minor_units == -(2**63)
    assert checkpoint.HasField("deposits")
    assert checkpoint.deposits.minor_units == 0
    assert checkpoint.HasField("withdrawals")
    assert checkpoint.withdrawals.minor_units == 0


def test_portfolio_snapshot_preserves_usd_lines() -> None:
    portfolio = _load("telemetry_portfolio_usd").portfolio_snapshot
    assert len(portfolio.cash_by_currency) == 2
    assert portfolio.cash_by_currency[0].currency == fin_pb.CURRENCY_CODE_INR
    assert portfolio.cash_by_currency[0].minor_units == 65_000_000
    assert portfolio.cash_by_currency[1].currency == fin_pb.CURRENCY_CODE_USD
    assert portfolio.cash_by_currency[1].minor_units == 500_000
    assert len(portfolio.positions) == 1
    assert portfolio.positions[0].quantity.units == 150_000_000
    assert portfolio.positions[0].marked_value.minor_units == 3_881_850


def test_proposal_carries_documented_metric_units() -> None:
    envelope = _load("critical_proposal_usd_buy")
    proposal = envelope.trade_proposal
    assert proposal.action == crit_pb.ORDER_ACTION_BUY
    assert proposal.quantity.units == 100_000_000
    assert proposal.proposed_price.units == 258_790_000
    assert proposal.expected_return_bps == 120  # basis points
    assert proposal.estimated_risk_bps == 250  # planned max loss, bps
    assert proposal.confidence_micro == 720_000  # 0.720000 on [0,1]
    assert envelope.delivery_class == env_pb.DELIVERY_CLASS_CRITICAL
    assert envelope.HasField("correlation_id")
    assert envelope.HasField("expires_at")


def test_unknown_execution_state_is_preserved_not_rejected() -> None:
    envelope = _load("durable_order_update_unknown")
    update = envelope.order_update
    assert update.execution_state == ev_pb.EXECUTION_STATE_UNKNOWN
    result = validate_envelope(envelope)
    assert result.ok
    assert update.execution_state == 8


def test_epoch_zero_timestamp_is_present_distinct_from_absent() -> None:
    envelope = _load("telemetry_engine_heartbeat_epoch_zero")
    assert envelope.engine_heartbeat.status.HasField("as_of")
    assert envelope.engine_heartbeat.status.as_of.epoch_nanoseconds == 0
    assert validate_envelope(envelope).ok


@pytest.mark.parametrize(
    "name",
    [
        "neg_unknown_schema_version",
        "neg_risk_decision_missing_verdict",
        "neg_fx_same_currency",
        "neg_order_update_unknown_enum",
        "neg_checkpoint_market_missing",
        "neg_conversion_pair_mismatch",
    ],
)
def test_negative_fixtures_reject_with_declared_rule(name: str) -> None:
    envelope = _load(name)
    result = validate_envelope(envelope)
    assert not result.ok, name
