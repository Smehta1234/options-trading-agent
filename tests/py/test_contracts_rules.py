"""Contract rule tests (P03, Python mirror of the C++ rule suite).

The rule inventory is exercised symmetrically in both languages so behavior
parity is testable; cross-language fixtures (test_contracts_golden.py,
test_cross_language.py) pin the shared semantics.
"""

from __future__ import annotations

from typing import Any, cast

import pytest
from agota.contracts.v1 import critical_pb2 as crit_pb
from agota.contracts.v1 import envelope_pb2 as env_pb
from agota.contracts.v1 import events_pb2 as ev_pb
from agota.contracts.v1 import financial_types_pb2 as fin_pb
from agota.contracts.v1 import telemetry_pb2 as tele_pb

from agota_contracts.validation import (
    ValidationResult,
    is_valid_identifier,
    validate_envelope,
)

_NS = 1_798_121_730_000_000_000
_INR = fin_pb.CURRENCY_CODE_INR
_USD = fin_pb.CURRENCY_CODE_USD


def _has(result: ValidationResult, rule: str) -> bool:
    return result.has_rule(rule)


def _inr_price(units: int) -> fin_pb.Price:
    price = fin_pb.Price(currency=_INR, units=units)
    return price


def _inr_money(minor: int) -> fin_pb.Money:
    return fin_pb.Money(currency=_INR, minor_units=minor)


def _usd_inr_rate() -> fin_pb.ExchangeRate:
    return fin_pb.ExchangeRate(source=_USD, target=_INR, numerator=665, denominator=8)


def _base_proposal(action: Any) -> crit_pb.TradeProposal:
    proposal = crit_pb.TradeProposal(
        venue=fin_pb.MarketVenue(market=fin_pb.MARKET_US, exchange=fin_pb.EXCHANGE_NASDAQ),
    )
    proposal.proposal_id.value = "prop-rule"
    proposal.decision_id.value = "dec-rule"
    proposal.originating_agent = "us-agent"
    proposal.instrument.value = "AAPL"
    proposal.action = action
    proposal.decision_time.epoch_nanoseconds = _NS
    proposal.expires_at.epoch_nanoseconds = _NS + 60_000_000_000
    return proposal


def _valid_tick_envelope() -> env_pb.Envelope:
    envelope = env_pb.Envelope()
    envelope.schema_version = 1
    envelope.message_id = "env-rule-tick"
    envelope.delivery_class = env_pb.DELIVERY_CLASS_TELEMETRY
    envelope.payload_type = env_pb.PAYLOAD_TYPE_MARKET_TICK
    envelope.emitted_at.epoch_nanoseconds = _NS
    envelope.sequence = 42
    tick = envelope.market_tick
    tick.instrument.value = "TCS"
    tick.venue.market = fin_pb.MARKET_INDIA
    tick.venue.exchange = fin_pb.EXCHANGE_NSE
    tick.price.currency = _INR
    tick.price.units = 3_500_250_000
    tick.event_time.epoch_nanoseconds = _NS
    return envelope


def _valid_proposal_envelope() -> env_pb.Envelope:
    envelope = env_pb.Envelope()
    envelope.schema_version = 1
    envelope.message_id = "env-rule-proposal"
    envelope.delivery_class = env_pb.DELIVERY_CLASS_CRITICAL
    envelope.payload_type = env_pb.PAYLOAD_TYPE_TRADE_PROPOSAL
    envelope.emitted_at.epoch_nanoseconds = _NS
    envelope.sequence = 1
    envelope.correlation_id.value = "corr-env-rule"
    envelope.expires_at.epoch_nanoseconds = _NS + 300_000_000_000
    proposal = envelope.trade_proposal
    proposal.proposal_id.value = "prop-env-rule"
    proposal.decision_id.value = "dec-env-rule"
    proposal.originating_agent = "us-agent"
    proposal.venue.market = fin_pb.MARKET_US
    proposal.venue.exchange = fin_pb.EXCHANGE_NASDAQ
    proposal.instrument.value = "AAPL"
    proposal.action = crit_pb.ORDER_ACTION_BUY
    proposal.quantity.units = 100_000_000
    proposal.proposed_price.currency = _USD
    proposal.proposed_price.units = 258_790_000
    proposal.decision_time.epoch_nanoseconds = _NS
    proposal.expires_at.epoch_nanoseconds = _NS + 60_000_000_000
    return envelope


def test_valid_envelopes_validate_cleanly() -> None:
    assert validate_envelope(_valid_tick_envelope()).ok
    assert validate_envelope(_valid_proposal_envelope()).ok


def test_schema_version_must_be_exactly_one() -> None:
    for version in (0, 2, 99):
        envelope = _valid_tick_envelope()
        envelope.schema_version = version
        assert _has(validate_envelope(envelope), "envelope.schema_version"), version
    envelope = _valid_tick_envelope()
    envelope.ClearField("schema_version")
    assert _has(validate_envelope(envelope), "envelope.schema_version")


def test_payload_required_and_type_must_match() -> None:
    envelope = _valid_tick_envelope()
    envelope.ClearField("market_tick")
    assert _has(validate_envelope(envelope), "envelope.payload_required")
    mismatch = _valid_tick_envelope()
    mismatch.payload_type = env_pb.PAYLOAD_TYPE_MARKET_SNAPSHOT
    result = validate_envelope(mismatch)
    assert _has(result, "envelope.payload_type_mismatch")
    assert len(result.issues) == 1


def test_delivery_class_must_match_payload_class() -> None:
    envelope = _valid_proposal_envelope()
    envelope.delivery_class = env_pb.DELIVERY_CLASS_TELEMETRY
    assert _has(validate_envelope(envelope), "envelope.delivery_class_mismatch")


def test_unknown_payload_type_is_rejected() -> None:
    envelope = _valid_tick_envelope()
    envelope.payload_type = cast("env_pb.PayloadType", 99)
    assert _has(validate_envelope(envelope), "envelope.payload_type")


def test_sequence_required_and_presence_aware() -> None:
    envelope = _valid_tick_envelope()
    envelope.ClearField("sequence")
    assert _has(validate_envelope(envelope), "envelope.sequence_required")
    envelope.sequence = 0
    assert validate_envelope(envelope).ok


def test_critical_metadata_matrix() -> None:
    envelope = _valid_proposal_envelope()
    envelope.ClearField("correlation_id")
    assert _has(validate_envelope(envelope), "envelope.correlation_required")
    envelope.correlation_id.value = "corr-restored"
    envelope.ClearField("expires_at")
    assert _has(validate_envelope(envelope), "envelope.expires_required")
    envelope.expires_at.epoch_nanoseconds = 1
    assert _has(validate_envelope(envelope), "envelope.expires_before_emitted")


def test_telemetry_must_not_carry_correlation_or_expiry() -> None:
    envelope = _valid_tick_envelope()
    envelope.correlation_id.value = "corr-forbidden"
    assert _has(validate_envelope(envelope), "envelope.correlation_forbidden")
    envelope.ClearField("correlation_id")
    envelope.expires_at.epoch_nanoseconds = _NS + 1
    assert _has(validate_envelope(envelope), "envelope.expires_forbidden")


def test_identifier_shape_matches_p02_domain_rules() -> None:
    assert is_valid_identifier("abc-123_X")
    assert is_valid_identifier("z" * 64)
    assert not is_valid_identifier("")
    assert not is_valid_identifier("z" * 65)
    assert not is_valid_identifier("has space")
    assert not is_valid_identifier("bad\nid")
    assert not is_valid_identifier("€uro")


def test_money_requires_known_currency_and_stays_signed() -> None:
    from agota_contracts.validation import validate

    assert validate(fin_pb.Money(currency=_INR, minor_units=-12_345)).ok
    assert _has(validate(fin_pb.Money(minor_units=5)), "money.currency")
    assert _has(validate(fin_pb.Money(currency=cast("Any", 99), minor_units=5)), "money.currency")


def test_price_rejects_negative_units() -> None:
    from agota_contracts.validation import validate

    assert validate(fin_pb.Price(currency=_INR, units=0)).ok
    assert _has(validate(fin_pb.Price(currency=_INR, units=-1)), "price.rule")


def test_quantity_rejects_negative_units() -> None:
    from agota_contracts.validation import validate

    assert _has(validate(fin_pb.Quantity(units=-5)), "quantity.rule")
    assert validate(fin_pb.Quantity(units=0)).ok


def test_exchange_rate_rules() -> None:
    from agota_contracts.validation import validate

    assert validate(_usd_inr_rate()).ok
    same = _usd_inr_rate()
    same.target = _USD
    assert _has(validate(same), "exchangerate.same_currency")
    unknown = _usd_inr_rate()
    unknown.source = cast("fin_pb.CurrencyCode", 99)
    assert _has(validate(unknown), "exchangerate.currency")
    zero = _usd_inr_rate()
    zero.numerator = 0
    assert _has(validate(zero), "exchangerate.numerator")
    over = _usd_inr_rate()
    over.numerator = 10**15 + 1
    assert _has(validate(over), "exchangerate.term_bound")
    exact = _usd_inr_rate()
    exact.numerator = 10**15
    assert validate(exact).ok


def test_conversion_record_pair_and_time_order() -> None:
    from agota_contracts.validation import validate

    record = fin_pb.CurrencyConversionRecord(
        source_amount=fin_pb.Money(currency=_USD, minor_units=10_001_000),
        converted_amount=fin_pb.Money(currency=_INR, minor_units=831_333),
        rate=_usd_inr_rate(),
        rounding_mode=fin_pb.ROUNDING_MODE_NEAREST_TIES_EVEN,
        rate_source="pinned-daily-usdinr",
    )
    record.rate_timestamp.epoch_nanoseconds = _NS
    record.available_from.epoch_nanoseconds = _NS + 1
    assert validate(record).ok
    record.source_amount.currency = _INR
    assert _has(validate(record), "conversionrecord.pair_mismatch")
    record.source_amount.currency = _USD
    record.available_from.epoch_nanoseconds = _NS
    assert validate(record).ok
    record.available_from.epoch_nanoseconds = _NS - 1
    assert _has(validate(record), "conversionrecord.time_order")


def test_proposal_market_facing_and_passive_rules() -> None:
    from agota_contracts.validation import validate

    proposal = _base_proposal(crit_pb.ORDER_ACTION_BUY)
    proposal.quantity.units = 100_000_000
    proposal.proposed_price.CopyFrom(_inr_price(1))
    assert validate(proposal).ok
    proposal.ClearField("quantity")
    assert _has(validate(proposal), "tradeproposal.quantity_required")
    proposal.quantity.units = 100_000_000
    proposal.ClearField("proposed_price")
    assert _has(validate(proposal), "tradeproposal.proposed_price_required")

    hold = _base_proposal(crit_pb.ORDER_ACTION_HOLD)
    assert validate(hold).ok
    hold.quantity.units = 100_000_000
    assert _has(validate(hold), "tradeproposal.quantity_forbidden")
    hold.ClearField("quantity")
    hold.proposed_price.CopyFrom(_inr_price(1))
    assert _has(validate(hold), "tradeproposal.proposed_price_forbidden")


def test_proposal_expiry_order() -> None:
    from agota_contracts.validation import validate

    proposal = _base_proposal(crit_pb.ORDER_ACTION_SELL)
    proposal.quantity.units = 1
    proposal.proposed_price.CopyFrom(_inr_price(1))
    proposal.expires_at.epoch_nanoseconds = _NS
    assert _has(validate(proposal), "tradeproposal.expiry_order")


def test_risk_decision_missing_verdict_never_implies_approval() -> None:
    from agota_contracts.validation import validate

    decision = crit_pb.RiskDecision()
    decision.risk_decision_id.value = "riskd-rule"
    decision.proposal_id.value = "prop-rule"
    decision.verdict = crit_pb.RISK_VERDICT_APPROVED
    decision.decision_time.epoch_nanoseconds = _NS
    decision.risk_config_version = 7
    assert validate(decision).ok
    decision.verdict = crit_pb.RISK_VERDICT_UNSPECIFIED
    assert _has(validate(decision), "riskdecision.verdict")
    decision.verdict = cast("crit_pb.RiskVerdict", 42)
    assert _has(validate(decision), "riskdecision.verdict")
    decision.verdict = crit_pb.RISK_VERDICT_REJECTED
    decision.ClearField("risk_config_version")
    assert _has(validate(decision), "riskdecision.config_reference")
    decision.risk_config_hash = "riskconfig-v7-a1b2c3"
    assert validate(decision).ok


def test_equity_checkpoint_currency_and_market_scoping() -> None:
    from agota_contracts.validation import validate

    checkpoint = ev_pb.EquityCheckpoint()
    checkpoint.checkpoint_id.value = "ckpt-rule"
    checkpoint.level = ev_pb.CHECKPOINT_LEVEL_GLOBAL_DAILY
    checkpoint.as_of.epoch_nanoseconds = _NS
    checkpoint.equity.CopyFrom(_inr_money(100_279_500))
    assert validate(checkpoint).ok
    checkpoint.equity.currency = _USD
    assert _has(validate(checkpoint), "equitycheckpoint.equity_currency")
    checkpoint.equity.CopyFrom(_inr_money(100_279_500))
    checkpoint.level = ev_pb.CHECKPOINT_LEVEL_MARKET_CLOSE
    assert _has(validate(checkpoint), "equitycheckpoint.market_required")
    checkpoint.market = fin_pb.MARKET_INDIA
    assert validate(checkpoint).ok
    checkpoint.level = ev_pb.CHECKPOINT_LEVEL_GLOBAL_DAILY
    assert _has(validate(checkpoint), "equitycheckpoint.market_forbidden")
    checkpoint.ClearField("market")
    checkpoint.deposits.CopyFrom(_inr_money(-1))
    assert _has(validate(checkpoint), "equitycheckpoint.deposits")
    checkpoint.deposits.CopyFrom(_inr_money(0))
    assert validate(checkpoint).ok


def test_reward_event_rules() -> None:
    from agota_contracts.validation import validate

    reward = ev_pb.RewardEvent()
    reward.reward_id.value = "reward-rule"
    reward.checkpoint_id.value = "ckpt-rule"
    reward.reward_config_hash = "rewardconfig-v3-ff00aa"
    reward.financial_points_micro = 10_000_000
    reward.penalty_drawdown_micro = -5_000_000
    assert validate(reward).ok
    reward.ClearField("checkpoint_id")
    assert _has(validate(reward), "rewardevent.checkpoint_id")
    reward.checkpoint_id.value = "ckpt-rule"
    reward.penalty_violation_micro = 1
    assert _has(validate(reward), "rewardevent.penalty_violation")
    reward.penalty_violation_micro = 0
    assert validate(reward).ok


def test_order_update_unknown_state_semantics() -> None:
    from agota_contracts.validation import validate

    update = ev_pb.OrderUpdate()
    update.order_id.value = "ord-rule"
    update.execution_state = ev_pb.EXECUTION_STATE_UNKNOWN
    update.update_time.epoch_nanoseconds = _NS
    update.venue.market = fin_pb.MARKET_US
    update.venue.exchange = fin_pb.EXCHANGE_NASDAQ
    update.instrument.value = "AAPL"
    update.reason = "submission timed out; state unknown"
    assert validate(update).ok
    update.execution_state = ev_pb.EXECUTION_STATE_UNSPECIFIED
    assert _has(validate(update), "orderupdate.execution_state")
    update.execution_state = cast("ev_pb.ExecutionState", 42)
    assert _has(validate(update), "orderupdate.execution_state")


def test_correction_reward_treatment_required() -> None:
    from agota_contracts.validation import validate

    correction = ev_pb.CorrectionEvent()
    correction.correction_id.value = "corr-ev-rule"
    correction.kind = ev_pb.CORRECTION_KIND_FEE_MIS_BILLING
    correction.amount.CopyFrom(_inr_money(12_000))
    correction.reward_treatment = ev_pb.REWARD_TREATMENT_REWARD_EXCLUDED
    correction.finalized_at.epoch_nanoseconds = _NS
    assert validate(correction).ok
    correction.reward_treatment = ev_pb.REWARD_TREATMENT_UNSPECIFIED
    assert _has(validate(correction), "correctionevent.reward_treatment")


def test_fill_rules() -> None:
    from agota_contracts.validation import validate

    fill = ev_pb.FillEvent()
    fill.fill_id.value = "fill-rule"
    fill.order_id.value = "ord-rule"
    fill.venue.market = fin_pb.MARKET_INDIA
    fill.venue.exchange = fin_pb.EXCHANGE_NSE
    fill.instrument.value = "TCS"
    fill.side = ev_pb.ORDER_SIDE_SELL
    fill.quantity.units = 50_000_000
    fill.price.CopyFrom(_inr_price(3_501_000_000))
    fill.fill_time.epoch_nanoseconds = _NS
    fee = fill.fees.add()
    fee.kind = ev_pb.FEE_KIND_TAX
    fee.amount.CopyFrom(_inr_money(6_300))
    assert validate(fill).ok
    fill.quantity.units = 0
    assert _has(validate(fill), "fillevent.quantity")
    fill.quantity.units = 50_000_000
    fee.amount.minor_units = -1
    assert _has(validate(fill), "feeline.amount")


def test_evidence_time_order() -> None:
    from agota_contracts.validation import validate

    item = ev_pb.EvidenceItem()
    item.reference = "news-item-5521"
    item.source = "news-ingest"
    item.published_at.epoch_nanoseconds = _NS
    item.available_from.epoch_nanoseconds = _NS - 1
    assert _has(validate(item), "evidenceitem.time_order")
    item.available_from.epoch_nanoseconds = _NS
    item.expires_at.epoch_nanoseconds = _NS
    assert _has(validate(item), "evidenceitem.expiry_order")
    item.expires_at.epoch_nanoseconds = _NS + 1
    item.confidence_micro = 1_000_001
    assert _has(validate(item), "evidenceitem.confidence")


def test_xlang_tool_expect_reject_contract() -> None:
    """Documented cross-check: the C++ tool rejects the same fixture/rule pair.

    Kept here as a pure-python sanity probe of the committed fixture; the real
    cross-language pipeline lives in test_cross_language.py.
    """
    envelope = _valid_proposal_envelope()
    envelope.ClearField("correlation_id")
    result = validate_envelope(envelope)
    assert not result.ok
    assert result.has_rule("envelope.correlation_required")


def test_unused_import_guard() -> None:
    # tele_pb / ev_pb are exercised via the enum sets imported by validation;
    # this guard keeps them referenced for linters.
    assert tele_pb.SERVICE_STATE_RUNNING == 2
    assert ev_pb.SETTLEMENT_CYCLE_T_PLUS_1 == 1


@pytest.mark.parametrize(
    "rule_fixture",
    ["neg_truncated_tick", "neg_garbage_bytes"],
)
def test_parse_fail_fixtures_fail_in_python_too(rule_fixture: str) -> None:
    from pathlib import Path

    goldens = Path(__file__).resolve().parents[2] / "contracts/testing/goldens"
    envelope = env_pb.Envelope()
    with pytest.raises(Exception):  # noqa: B017, PT011 - protobuf DecodeError family
        envelope.ParseFromString(goldens.joinpath(f"{rule_fixture}.bin").read_bytes())
