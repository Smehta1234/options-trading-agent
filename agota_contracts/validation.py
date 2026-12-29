"""Contract-boundary structural validation (Python mirror of the C++ rules).

Scope: lightweight, envelope-and-message-level structure only. This layer
distinguishes successful Protobuf parsing (a wire-format property) from
semantic validation (a contract property, implemented here). Protobuf itself
provides no delivery guarantees, durable storage or exactly-once execution.

Rule identifiers are stable and shared verbatim with the C++ implementation
(contracts/cpp/src/validation.cpp); the table is documented in
docs/DATA_CONTRACTS.md. Cross-language tests assert parity.
"""

from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass
from typing import Any

from agota.contracts.v1 import critical_pb2 as crit
from agota.contracts.v1 import envelope_pb2 as env
from agota.contracts.v1 import events_pb2 as ev
from agota.contracts.v1 import financial_types_pb2 as fin
from agota.contracts.v1 import telemetry_pb2 as tele

_MAX_RATE_TERM = 10**15
_MAX_CONFIDENCE_MICRO = 1_000_000
_MAX_NOTE_BYTES = 4096
_MAX_SUBJECT_BYTES = 512
_MAX_IDENTIFIER_BYTES = 64


@dataclass(frozen=True)
class ValidationIssue:
    """One failed validation rule (stable dotted identifier + explanation)."""

    rule: str
    message: str


@dataclass(frozen=True)
class ValidationResult:
    """Accumulated validation outcome, ordered by evaluation."""

    issues: tuple[ValidationIssue, ...]

    @property
    def ok(self) -> bool:
        return not self.issues

    def has_rule(self, rule: str) -> bool:
        return any(issue.rule == rule for issue in self.issues)


class _Accumulator:
    """Collects issues while validation walks a message."""

    def __init__(self) -> None:
        self._issues: list[ValidationIssue] = []

    def add(self, rule: str, message: str) -> None:
        self._issues.append(ValidationIssue(rule=rule, message=message))

    def result(self) -> ValidationResult:
        return ValidationResult(issues=tuple(self._issues))


def is_valid_identifier(value: str) -> bool:
    """P02 identifier shape: non-empty, <= 64 printable ASCII [0x21, 0x7E]."""
    if not value or len(value.encode("utf-8")) > _MAX_IDENTIFIER_BYTES:
        return False
    return all(0x21 <= ord(character) <= 0x7E for character in value)


# ---------------------------------------------------------------------------
# Declared enum sets (open enums: unknown wire values must be rejected here).
# ---------------------------------------------------------------------------

_KNOWN_CURRENCY = frozenset(
    {fin.CURRENCY_CODE_UNSPECIFIED, fin.CURRENCY_CODE_INR, fin.CURRENCY_CODE_USD}
)
_KNOWN_MARKET = frozenset({fin.MARKET_UNSPECIFIED, fin.MARKET_INDIA, fin.MARKET_US})
_KNOWN_EXCHANGE = frozenset(
    {
        fin.EXCHANGE_UNSPECIFIED,
        fin.EXCHANGE_NSE,
        fin.EXCHANGE_BSE,
        fin.EXCHANGE_NYSE,
        fin.EXCHANGE_NASDAQ,
    }
)
_KNOWN_ROUNDING = frozenset(
    {
        fin.ROUNDING_MODE_UNSPECIFIED,
        fin.ROUNDING_MODE_TOWARD_ZERO,
        fin.ROUNDING_MODE_FLOOR,
        fin.ROUNDING_MODE_CEILING,
        fin.ROUNDING_MODE_NEAREST_TIES_EVEN,
    }
)
_KNOWN_DATA_QUALITY = frozenset(
    {
        tele.DATA_QUALITY_UNSPECIFIED,
        tele.DATA_QUALITY_FRESH,
        tele.DATA_QUALITY_STALE,
        tele.DATA_QUALITY_CONSERVATIVE_MARK,
        tele.DATA_QUALITY_GAPPED,
    }
)
_KNOWN_SERVICE_STATE = frozenset(
    {
        tele.SERVICE_STATE_UNSPECIFIED,
        tele.SERVICE_STATE_STARTING,
        tele.SERVICE_STATE_RUNNING,
        tele.SERVICE_STATE_DEGRADED,
        tele.SERVICE_STATE_STOPPING,
    }
)
_KNOWN_BAR_PERIOD = frozenset(
    {
        tele.BAR_PERIOD_UNSPECIFIED,
        tele.BAR_PERIOD_MIN_1,
        tele.BAR_PERIOD_MIN_5,
        tele.BAR_PERIOD_MIN_15,
        tele.BAR_PERIOD_MIN_60,
        tele.BAR_PERIOD_SESSION,
        tele.BAR_PERIOD_DAILY,
    }
)
_KNOWN_ORDER_ACTION = frozenset(
    {
        crit.ORDER_ACTION_UNSPECIFIED,
        crit.ORDER_ACTION_BUY,
        crit.ORDER_ACTION_SELL,
        crit.ORDER_ACTION_HOLD,
        crit.ORDER_ACTION_REDUCE,
        crit.ORDER_ACTION_STAY_FLAT,
    }
)
_KNOWN_ACK_STATUS = frozenset(
    {
        crit.ACK_STATUS_UNSPECIFIED,
        crit.ACK_STATUS_ACCEPTED,
        crit.ACK_STATUS_REJECTED_DUPLICATE,
        crit.ACK_STATUS_REJECTED_EXPIRED,
        crit.ACK_STATUS_REJECTED_MALFORMED,
        crit.ACK_STATUS_REJECTED_OTHER,
    }
)
_KNOWN_RISK_VERDICT = frozenset(
    {
        crit.RISK_VERDICT_UNSPECIFIED,
        crit.RISK_VERDICT_APPROVED,
        crit.RISK_VERDICT_REJECTED,
    }
)
_KNOWN_CONTROL_ACTION = frozenset(
    {
        crit.CONTROL_ACTION_UNSPECIFIED,
        crit.CONTROL_ACTION_PAUSE_ENTRIES,
        crit.CONTROL_ACTION_RESUME_ENTRIES,
        crit.CONTROL_ACTION_HALT_TRADING,
        crit.CONTROL_ACTION_RESUME_TRADING,
        crit.CONTROL_ACTION_REQUEST_SNAPSHOT,
    }
)
_KNOWN_CONTROL_ACK_STATUS = frozenset(
    {
        crit.CONTROL_ACK_STATUS_UNSPECIFIED,
        crit.CONTROL_ACK_STATUS_ACCEPTED,
        crit.CONTROL_ACK_STATUS_APPLIED,
        crit.CONTROL_ACK_STATUS_REJECTED_UNKNOWN,
        crit.CONTROL_ACK_STATUS_REJECTED_EXPIRED,
        crit.CONTROL_ACK_STATUS_REJECTED_NOT_PERMITTED,
    }
)
_KNOWN_MARKET_DATA_KIND = frozenset(
    {
        ev.MARKET_DATA_KIND_UNSPECIFIED,
        ev.MARKET_DATA_KIND_TICK,
        ev.MARKET_DATA_KIND_BAR,
        ev.MARKET_DATA_KIND_SNAPSHOT,
    }
)
_KNOWN_ORDER_SIDE = frozenset({ev.ORDER_SIDE_UNSPECIFIED, ev.ORDER_SIDE_BUY, ev.ORDER_SIDE_SELL})
_KNOWN_ORDER_TYPE = frozenset(
    {ev.ORDER_TYPE_UNSPECIFIED, ev.ORDER_TYPE_MARKET, ev.ORDER_TYPE_LIMIT}
)
_KNOWN_TIME_IN_FORCE = frozenset(
    {
        ev.TIME_IN_FORCE_UNSPECIFIED,
        ev.TIME_IN_FORCE_DAY,
        ev.TIME_IN_FORCE_IOC,
        ev.TIME_IN_FORCE_FOK,
    }
)
_KNOWN_EXECUTION_STATE = frozenset(
    {
        ev.EXECUTION_STATE_UNSPECIFIED,
        ev.EXECUTION_STATE_PENDING_NEW,
        ev.EXECUTION_STATE_ACKNOWLEDGED,
        ev.EXECUTION_STATE_PARTIALLY_FILLED,
        ev.EXECUTION_STATE_FILLED,
        ev.EXECUTION_STATE_CANCELLED,
        ev.EXECUTION_STATE_REJECTED,
        ev.EXECUTION_STATE_EXPIRED,
        ev.EXECUTION_STATE_UNKNOWN,
    }
)
_KNOWN_FEE_KIND = frozenset(
    {
        ev.FEE_KIND_UNSPECIFIED,
        ev.FEE_KIND_BROKERAGE,
        ev.FEE_KIND_TAX,
        ev.FEE_KIND_EXCHANGE_FEE,
        ev.FEE_KIND_REGULATORY,
        ev.FEE_KIND_OTHER,
    }
)
_KNOWN_POSITION_CAUSE = frozenset(
    {
        ev.POSITION_CHANGE_CAUSE_UNSPECIFIED,
        ev.POSITION_CHANGE_CAUSE_TRADE,
        ev.POSITION_CHANGE_CAUSE_CORPORATE_ACTION,
        ev.POSITION_CHANGE_CAUSE_SETTLEMENT,
        ev.POSITION_CHANGE_CAUSE_MANUAL_CORRECTION,
        ev.POSITION_CHANGE_CAUSE_TRANSFER,
    }
)
_KNOWN_CORPORATE_ACTION = frozenset(
    {
        ev.CORPORATE_ACTION_KIND_UNSPECIFIED,
        ev.CORPORATE_ACTION_KIND_STOCK_SPLIT,
        ev.CORPORATE_ACTION_KIND_REVERSE_SPLIT,
        ev.CORPORATE_ACTION_KIND_DIVIDEND_CASH,
        ev.CORPORATE_ACTION_KIND_BONUS_ISSUE,
        ev.CORPORATE_ACTION_KIND_RIGHTS_ISSUE,
        ev.CORPORATE_ACTION_KIND_SYMBOL_CHANGE,
        ev.CORPORATE_ACTION_KIND_DELISTING,
    }
)
_KNOWN_SETTLEMENT_CYCLE = frozenset(
    {
        ev.SETTLEMENT_CYCLE_UNSPECIFIED,
        ev.SETTLEMENT_CYCLE_T_PLUS_1,
        ev.SETTLEMENT_CYCLE_T_PLUS_2,
    }
)
_KNOWN_FX_PLANE = frozenset({ev.FX_PLANE_UNSPECIFIED, ev.FX_PLANE_ACCOUNTING, ev.FX_PLANE_RISK})
_KNOWN_CHECKPOINT_LEVEL = frozenset(
    {
        ev.CHECKPOINT_LEVEL_UNSPECIFIED,
        ev.CHECKPOINT_LEVEL_PERIODIC,
        ev.CHECKPOINT_LEVEL_MARKET_CLOSE,
        ev.CHECKPOINT_LEVEL_GLOBAL_DAILY,
        ev.CHECKPOINT_LEVEL_EPISODE_TERMINAL,
    }
)
_KNOWN_VIOLATION_SEVERITY = frozenset(
    {
        ev.VIOLATION_SEVERITY_UNSPECIFIED,
        ev.VIOLATION_SEVERITY_SOFT,
        ev.VIOLATION_SEVERITY_HARD,
    }
)
_KNOWN_DECISION_OUTCOME = frozenset(
    {
        ev.DECISION_OUTCOME_UNSPECIFIED,
        ev.DECISION_OUTCOME_POSITIVE,
        ev.DECISION_OUTCOME_NEGATIVE,
        ev.DECISION_OUTCOME_NEUTRAL,
        ev.DECISION_OUTCOME_EXPIRED_UNACTIONED,
    }
)
_KNOWN_INTEL_KIND = frozenset(
    {
        ev.INTEL_KIND_UNSPECIFIED,
        ev.INTEL_KIND_FINDING,
        ev.INTEL_KIND_SIGNAL,
        ev.INTEL_KIND_HYPOTHESIS,
        ev.INTEL_KIND_ANALYSIS,
    }
)
_KNOWN_THESIS_TYPE = frozenset(
    {
        ev.THESIS_TYPE_UNSPECIFIED,
        ev.THESIS_TYPE_ENTRY,
        ev.THESIS_TYPE_HOLD_REVIEW,
        ev.THESIS_TYPE_EXIT,
        ev.THESIS_TYPE_MARKET_REGIME,
    }
)
_KNOWN_THESIS_VALIDITY = frozenset(
    {
        ev.THESIS_VALIDITY_UNSPECIFIED,
        ev.THESIS_VALIDITY_PROPOSED,
        ev.THESIS_VALIDITY_ACTIVE,
        ev.THESIS_VALIDITY_WEAKENED,
        ev.THESIS_VALIDITY_INVALIDATED,
        ev.THESIS_VALIDITY_RETIRED,
        ev.THESIS_VALIDITY_EXPIRED,
    }
)
_KNOWN_SIGNAL_KIND = frozenset(
    {
        ev.SIGNAL_KIND_UNSPECIFIED,
        ev.SIGNAL_KIND_AGENT_TO_AGENT,
        ev.SIGNAL_KIND_NEWS,
        ev.SIGNAL_KIND_COMPUTED,
    }
)
_KNOWN_CORRECTION_KIND = frozenset(
    {
        ev.CORRECTION_KIND_UNSPECIFIED,
        ev.CORRECTION_KIND_BROKER_ERROR,
        ev.CORRECTION_KIND_FEE_MIS_BILLING,
        ev.CORRECTION_KIND_MIS_POSTED_FILL,
        ev.CORRECTION_KIND_DATA_FIX,
        ev.CORRECTION_KIND_CORPORATE_ACTION_ADJUSTMENT,
    }
)
_KNOWN_REWARD_TREATMENT = frozenset(
    {
        ev.REWARD_TREATMENT_UNSPECIFIED,
        ev.REWARD_TREATMENT_REWARD_EXCLUDED,
        ev.REWARD_TREATMENT_REWARD_INCLUDED,
    }
)
_KNOWN_SESSION_STATE = frozenset(
    {
        ev.SESSION_STATE_UNSPECIFIED,
        ev.SESSION_STATE_PRE_OPEN,
        ev.SESSION_STATE_OPEN,
        ev.SESSION_STATE_CLOSED,
        ev.SESSION_STATE_HOLIDAY,
        ev.SESSION_STATE_HALF_DAY,
    }
)
_KNOWN_CONFIG_KIND = frozenset(
    {
        ev.CONFIG_KIND_UNSPECIFIED,
        ev.CONFIG_KIND_RISK,
        ev.CONFIG_KIND_REWARD,
        ev.CONFIG_KIND_SESSIONS,
        ev.CONFIG_KIND_CURRENCIES,
        ev.CONFIG_KIND_UNIVERSE,
        ev.CONFIG_KIND_ENGINE,
    }
)
_KNOWN_DELIVERY_CLASS = frozenset(
    {
        env.DELIVERY_CLASS_UNSPECIFIED,
        env.DELIVERY_CLASS_TELEMETRY,
        env.DELIVERY_CLASS_CRITICAL,
        env.DELIVERY_CLASS_DURABLE,
    }
)
_KNOWN_PAYLOAD_TYPE = frozenset(range(0, 31))

# PayloadType value N maps to oneof field 15 + N (documented in envelope.proto).
_ONEOF_FIELD_BY_PAYLOAD_TYPE = {payload_type: 15 + payload_type for payload_type in range(1, 31)}
_PAYLOAD_TYPES_BY_CLASS = {
    env.DELIVERY_CLASS_TELEMETRY: frozenset(range(1, 7)),
    env.DELIVERY_CLASS_CRITICAL: frozenset(range(7, 12)),
    env.DELIVERY_CLASS_DURABLE: frozenset(range(12, 31)),
}


# ---------------------------------------------------------------------------
# Shared field helpers.
# ---------------------------------------------------------------------------


def _check_identifier(out: _Accumulator, value: str, rule: str) -> None:
    if not is_valid_identifier(value):
        out.add(rule, "identifier must be non-empty printable ASCII, at most 64 bytes")


def _check_note(out: _Accumulator, value: str, present: bool, limit: int, rule: str) -> None:
    if present and len(value.encode("utf-8")) > limit:
        out.add(rule, "text field exceeds length limit")


def _known_non_unspecified(known: frozenset[int], value: int) -> bool:
    return value in known and value != 0


def _check_money(out: _Accumulator, money: fin.Money, rule: str) -> None:
    if money.currency not in _KNOWN_CURRENCY or money.currency == 0:
        out.add(rule, "money requires a known currency")


def _check_price(out: _Accumulator, price: fin.Price, rule: str) -> None:
    if price.currency not in _KNOWN_CURRENCY or price.currency == 0:
        out.add(rule, "price requires a known currency")
    if price.units < 0:
        out.add(rule, "price units must be non-negative")


def _check_quantity(out: _Accumulator, quantity: fin.Quantity, rule: str) -> None:
    if quantity.units < 0:
        out.add(rule, "quantity units must be non-negative")


def _check_venue(out: _Accumulator, venue: fin.MarketVenue, rule: str) -> None:
    if not _known_non_unspecified(_KNOWN_MARKET, venue.market):
        out.add(rule, "venue requires a known market")
    if not _known_non_unspecified(_KNOWN_EXCHANGE, venue.exchange):
        out.add(rule, "venue requires a known exchange")
    india_exchange = venue.exchange in (fin.EXCHANGE_NSE, fin.EXCHANGE_BSE)
    us_exchange = venue.exchange in (fin.EXCHANGE_NYSE, fin.EXCHANGE_NASDAQ)
    if india_exchange and venue.market != fin.MARKET_INDIA:
        out.add(rule, "exchange does not belong to the declared market")
    if us_exchange and venue.market != fin.MARKET_US:
        out.add(rule, "exchange does not belong to the declared market")


def _check_evidence(out: _Accumulator, item: ev.EvidenceItem) -> None:
    _check_identifier(out, item.reference, "evidenceitem.reference")
    _check_identifier(out, item.source, "evidenceitem.source")
    if (
        item.HasField("published_at")
        and item.HasField("available_from")
        and item.available_from.epoch_nanoseconds < item.published_at.epoch_nanoseconds
    ):
        out.add(
            "evidenceitem.time_order",
            "available_from must be at or after published_at",
        )
    if (
        item.HasField("available_from")
        and item.HasField("expires_at")
        and item.expires_at.epoch_nanoseconds <= item.available_from.epoch_nanoseconds
    ):
        out.add(
            "evidenceitem.expiry_order",
            "expires_at must be strictly after available_from",
        )
    if item.HasField("confidence_micro") and not (
        0 <= item.confidence_micro <= _MAX_CONFIDENCE_MICRO
    ):
        out.add("evidenceitem.confidence", "confidence_micro must be in [0, 1000000]")


def _check_alternative(out: _Accumulator, alternative: ev.AlternativeConsidered) -> None:
    _check_identifier(out, alternative.label, "alternativeconsidered.label")
    if alternative.HasField("estimated_risk_bps") and alternative.estimated_risk_bps < 0:
        out.add(
            "alternativeconsidered.estimated_risk",
            "estimated_risk_bps must be non-negative when present",
        )
    if alternative.HasField("confidence_micro") and not (
        0 <= alternative.confidence_micro <= _MAX_CONFIDENCE_MICRO
    ):
        out.add(
            "alternativeconsidered.confidence",
            "confidence_micro must be in [0, 1000000]",
        )


def _check_exchange_rate(out: _Accumulator, rate: fin.ExchangeRate) -> None:
    if (
        rate.source not in _KNOWN_CURRENCY
        or rate.source == 0
        or rate.target not in _KNOWN_CURRENCY
        or rate.target == 0
    ):
        out.add(
            "exchangerate.currency",
            "rate requires known source and target currencies",
        )
    if (
        rate.source in _KNOWN_CURRENCY
        and rate.source != 0
        and rate.target in _KNOWN_CURRENCY
        and rate.target != 0
        and rate.source == rate.target
    ):
        out.add("exchangerate.same_currency", "rate source and target must differ")
    if rate.numerator <= 0:
        out.add("exchangerate.numerator", "rate numerator must be positive")
    if rate.denominator <= 0:
        out.add("exchangerate.denominator", "rate denominator must be positive")
    if rate.numerator > _MAX_RATE_TERM or rate.denominator > _MAX_RATE_TERM:
        out.add("exchangerate.term_bound", "rate terms must not exceed 10^15")


def _check_conversion_record(out: _Accumulator, record: fin.CurrencyConversionRecord) -> None:
    if not record.HasField("source_amount"):
        out.add("conversionrecord.source", "source_amount is required")
    else:
        _check_money(out, record.source_amount, "conversionrecord.source")
    if not record.HasField("converted_amount"):
        out.add("conversionrecord.converted", "converted_amount is required")
    else:
        _check_money(out, record.converted_amount, "conversionrecord.converted")
    if not record.HasField("rate"):
        out.add("conversionrecord.rate", "rate is required")
    else:
        _check_exchange_rate(out, record.rate)
    if not _known_non_unspecified(_KNOWN_ROUNDING, record.rounding_mode):
        out.add(
            "conversionrecord.rounding_mode",
            "rounding_mode must be a known non-UNSPECIFIED value",
        )
    _check_identifier(out, record.rate_source, "conversionrecord.rate_source")
    if not record.HasField("rate_timestamp"):
        out.add("conversionrecord.rate_timestamp", "rate_timestamp is required")
    if not record.HasField("available_from"):
        out.add("conversionrecord.available_from", "available_from is required")
    if (
        record.HasField("rate")
        and record.HasField("source_amount")
        and record.HasField("converted_amount")
        and record.rate.source in _KNOWN_CURRENCY
        and record.rate.target in _KNOWN_CURRENCY
        and (
            record.source_amount.currency != record.rate.source
            or record.converted_amount.currency != record.rate.target
        )
    ):
        out.add(
            "conversionrecord.pair_mismatch",
            "amounts must match the rate's source and target currencies",
        )
    if (
        record.HasField("rate_timestamp")
        and record.HasField("available_from")
        and record.available_from.epoch_nanoseconds < record.rate_timestamp.epoch_nanoseconds
    ):
        out.add(
            "conversionrecord.time_order",
            "available_from must be at or after rate_timestamp",
        )


# ---------------------------------------------------------------------------
# Telemetry payloads.
# ---------------------------------------------------------------------------


def _validate_market_tick(out: _Accumulator, message: tele.MarketTick) -> None:
    _check_identifier(out, message.instrument.value, "markettick.instrument")
    _check_venue(out, message.venue, "markettick.venue")
    _check_price(out, message.price, "markettick.price")
    if message.HasField("last_quantity"):
        _check_quantity(out, message.last_quantity, "markettick.last_quantity")
    if not message.HasField("event_time"):
        out.add("markettick.event_time", "event_time is required")


def _validate_market_snapshot(out: _Accumulator, message: tele.MarketSnapshot) -> None:
    _check_identifier(out, message.instrument.value, "marketsnapshot.instrument")
    _check_venue(out, message.venue, "marketsnapshot.venue")
    if message.HasField("bid"):
        _check_price(out, message.bid, "marketsnapshot.bid")
    if message.HasField("ask"):
        _check_price(out, message.ask, "marketsnapshot.ask")
    if message.HasField("last"):
        _check_price(out, message.last, "marketsnapshot.last")
    if not message.HasField("event_time"):
        out.add("marketsnapshot.event_time", "event_time is required")


def _validate_bar_close(out: _Accumulator, message: tele.BarClose) -> None:
    _check_identifier(out, message.instrument.value, "barclose.instrument")
    _check_venue(out, message.venue, "barclose.venue")
    if not _known_non_unspecified(_KNOWN_BAR_PERIOD, message.period):
        out.add("barclose.period", "period must be a known non-UNSPECIFIED value")
    _check_price(out, message.open, "barclose.open")
    _check_price(out, message.high, "barclose.high")
    _check_price(out, message.low, "barclose.low")
    _check_price(out, message.close, "barclose.close")
    _check_quantity(out, message.volume, "barclose.volume")
    if not message.HasField("open_time"):
        out.add("barclose.open_time", "open_time is required")
    if not message.HasField("close_time"):
        out.add("barclose.close_time", "close_time is required")
    if (
        message.HasField("open_time")
        and message.HasField("close_time")
        and message.close_time.epoch_nanoseconds <= message.open_time.epoch_nanoseconds
    ):
        out.add("barclose.time_order", "close_time must be strictly after open_time")


def _validate_portfolio_snapshot(out: _Accumulator, message: tele.PortfolioSnapshot) -> None:
    if not message.HasField("as_of"):
        out.add("portfoliosnapshot.as_of", "as_of is required")
    if not message.HasField("consolidated_equity"):
        out.add("portfoliosnapshot.equity", "consolidated_equity is required")
    elif message.consolidated_equity.currency != fin.CURRENCY_CODE_INR:
        out.add(
            "portfoliosnapshot.equity_currency",
            "consolidated equity must be INR (canonical consolidation currency)",
        )
    for cash in message.cash_by_currency:
        _check_money(out, cash, "portfoliosnapshot.cash")
    for position in message.positions:
        _check_identifier(out, position.instrument.value, "portfoliosnapshot.position_instrument")
        _check_venue(out, position.venue, "portfoliosnapshot.position_venue")
        _check_quantity(out, position.quantity, "portfoliosnapshot.position_quantity")
        if position.HasField("marked_value"):
            _check_money(out, position.marked_value, "portfoliosnapshot.position_marked_value")
    if not _known_non_unspecified(_KNOWN_DATA_QUALITY, message.quality):
        out.add("portfoliosnapshot.quality", "quality must be a known non-UNSPECIFIED value")


def _validate_heartbeat_info(out: _Accumulator, info: tele.HeartbeatInfo) -> None:
    _check_identifier(out, info.component, "heartbeatinfo.component")
    if not _known_non_unspecified(_KNOWN_SERVICE_STATE, info.state):
        out.add("heartbeatinfo.state", "state must be a known non-UNSPECIFIED value")
    if not info.HasField("as_of"):
        out.add("heartbeatinfo.as_of", "as_of is required")
    _check_note(
        out,
        info.detail,
        info.HasField("detail"),
        _MAX_NOTE_BYTES,
        "heartbeatinfo.detail",
    )


def _validate_engine_heartbeat(out: _Accumulator, message: tele.EngineHeartbeat) -> None:
    if not message.HasField("status"):
        out.add("engineheartbeat.status", "status is required")
    else:
        _validate_heartbeat_info(out, message.status)


def _validate_intel_heartbeat(out: _Accumulator, message: tele.IntelHeartbeat) -> None:
    if not message.HasField("status"):
        out.add("intelheartbeat.status", "status is required")
    else:
        _validate_heartbeat_info(out, message.status)


# ---------------------------------------------------------------------------
# Critical payloads.
# ---------------------------------------------------------------------------


def _validate_trade_proposal(out: _Accumulator, message: crit.TradeProposal) -> None:
    _check_identifier(out, message.proposal_id.value, "tradeproposal.proposal_id")
    _check_identifier(out, message.decision_id.value, "tradeproposal.decision_id")
    _check_identifier(out, message.originating_agent, "tradeproposal.originating_agent")
    _check_venue(out, message.venue, "tradeproposal.venue")
    _check_identifier(out, message.instrument.value, "tradeproposal.instrument")
    if not _known_non_unspecified(_KNOWN_ORDER_ACTION, message.action):
        out.add("tradeproposal.action", "action must be a known non-UNSPECIFIED value")
    market_facing = message.action in (
        crit.ORDER_ACTION_BUY,
        crit.ORDER_ACTION_SELL,
        crit.ORDER_ACTION_REDUCE,
    )
    passive = message.action in (crit.ORDER_ACTION_HOLD, crit.ORDER_ACTION_STAY_FLAT)
    if market_facing and not message.HasField("quantity"):
        out.add(
            "tradeproposal.quantity_required",
            "market-facing actions require quantity",
        )
    if market_facing and not message.HasField("proposed_price"):
        out.add(
            "tradeproposal.proposed_price_required",
            "market-facing actions require proposed_price",
        )
    if passive and message.HasField("quantity"):
        out.add("tradeproposal.quantity_forbidden", "HOLD/STAY_FLAT must not carry quantity")
    if passive and message.HasField("proposed_price"):
        out.add(
            "tradeproposal.proposed_price_forbidden",
            "HOLD/STAY_FLAT must not carry proposed_price",
        )
    if message.HasField("quantity"):
        _check_quantity(out, message.quantity, "tradeproposal.quantity")
    if message.HasField("proposed_price"):
        _check_price(out, message.proposed_price, "tradeproposal.proposed_price")
    if not message.HasField("decision_time"):
        out.add("tradeproposal.decision_time", "decision_time is required")
    if not message.HasField("expires_at"):
        out.add("tradeproposal.expires_at", "expires_at is required")
    if (
        message.HasField("decision_time")
        and message.HasField("expires_at")
        and message.expires_at.epoch_nanoseconds <= message.decision_time.epoch_nanoseconds
    ):
        out.add(
            "tradeproposal.expiry_order",
            "expires_at must be strictly after decision_time",
        )
    for reference in message.evidence_references:
        _check_identifier(out, reference, "tradeproposal.evidence_reference")
    if message.HasField("thesis_reference"):
        _check_identifier(out, message.thesis_reference, "tradeproposal.thesis_reference")
    if message.HasField("estimated_risk_bps") and message.estimated_risk_bps < 0:
        out.add(
            "tradeproposal.estimated_risk",
            "estimated_risk_bps must be non-negative when present",
        )
    if message.HasField("confidence_micro") and not (
        0 <= message.confidence_micro <= _MAX_CONFIDENCE_MICRO
    ):
        out.add("tradeproposal.confidence", "confidence_micro must be in [0, 1000000]")


def _validate_proposal_ack(out: _Accumulator, message: crit.ProposalAck) -> None:
    _check_identifier(out, message.proposal_id.value, "proposalack.proposal_id")
    if not _known_non_unspecified(_KNOWN_ACK_STATUS, message.status):
        out.add("proposalack.status", "status must be a known non-UNSPECIFIED value")
    if not message.HasField("received_at"):
        out.add("proposalack.received_at", "received_at is required")
    _check_identifier(out, message.acked_by, "proposalack.acked_by")
    _check_note(
        out,
        message.detail,
        message.HasField("detail"),
        _MAX_NOTE_BYTES,
        "proposalack.detail",
    )
    if message.HasField("decision_id"):
        _check_identifier(out, message.decision_id.value, "proposalack.decision_id")


def _validate_risk_decision(out: _Accumulator, message: crit.RiskDecision) -> None:
    _check_identifier(out, message.risk_decision_id.value, "riskdecision.risk_decision_id")
    _check_identifier(out, message.proposal_id.value, "riskdecision.proposal_id")
    # A missing or unrecognized verdict must never imply approval: UNSPECIFIED
    # (the default) and any out-of-range value are rejected outright.
    if not _known_non_unspecified(_KNOWN_RISK_VERDICT, message.verdict):
        out.add(
            "riskdecision.verdict",
            "verdict must be APPROVED or REJECTED; missing/unknown is rejected",
        )
    for reason in message.reason_codes:
        _check_identifier(out, reason, "riskdecision.reason_code")
    if not message.HasField("decision_time"):
        out.add("riskdecision.decision_time", "decision_time is required")
    if not message.HasField("risk_config_version") and not message.HasField("risk_config_hash"):
        out.add(
            "riskdecision.config_reference",
            "risk configuration version or hash is required",
        )
    if message.HasField("risk_config_hash"):
        _check_identifier(out, message.risk_config_hash, "riskdecision.config_hash")


def _validate_control_command(out: _Accumulator, message: crit.ControlCommand) -> None:
    _check_identifier(out, message.command_id.value, "controlcommand.command_id")
    if not _known_non_unspecified(_KNOWN_CONTROL_ACTION, message.action):
        out.add("controlcommand.action", "action must be a known non-UNSPECIFIED value")
    if not message.HasField("issued_at"):
        out.add("controlcommand.issued_at", "issued_at is required")
    if not message.HasField("expires_at"):
        out.add("controlcommand.expires_at", "expires_at is required")
    if (
        message.HasField("issued_at")
        and message.HasField("expires_at")
        and message.expires_at.epoch_nanoseconds <= message.issued_at.epoch_nanoseconds
    ):
        out.add("controlcommand.expiry_order", "expires_at must be strictly after issued_at")
    _check_identifier(out, message.issued_by, "controlcommand.issued_by")
    _check_note(
        out,
        message.rationale,
        message.HasField("rationale"),
        _MAX_NOTE_BYTES,
        "controlcommand.rationale",
    )


def _validate_control_ack(out: _Accumulator, message: crit.ControlAck) -> None:
    _check_identifier(out, message.command_id.value, "controlack.command_id")
    if not _known_non_unspecified(_KNOWN_CONTROL_ACK_STATUS, message.status):
        out.add("controlack.status", "status must be a known non-UNSPECIFIED value")
    if not message.HasField("completed_at"):
        out.add("controlack.completed_at", "completed_at is required")
    _check_identifier(out, message.acked_by, "controlack.acked_by")
    _check_note(
        out,
        message.detail,
        message.HasField("detail"),
        _MAX_NOTE_BYTES,
        "controlack.detail",
    )


# ---------------------------------------------------------------------------
# Durable payloads.
# ---------------------------------------------------------------------------


def _validate_market_data_event(out: _Accumulator, message: ev.MarketDataEvent) -> None:
    if not _known_non_unspecified(_KNOWN_MARKET_DATA_KIND, message.kind):
        out.add("marketdataevent.kind", "kind must be a known non-UNSPECIFIED value")
    _check_identifier(out, message.instrument.value, "marketdataevent.instrument")
    _check_venue(out, message.venue, "marketdataevent.venue")
    if not message.HasField("event_time"):
        out.add("marketdataevent.event_time", "event_time is required")
    if not message.HasField("received_time"):
        out.add("marketdataevent.received_time", "received_time is required")
    if (
        message.HasField("event_time")
        and message.HasField("received_time")
        and message.received_time.epoch_nanoseconds < message.event_time.epoch_nanoseconds
    ):
        out.add(
            "marketdataevent.time_order",
            "received_time must be at or after event_time",
        )
    if not _known_non_unspecified(_KNOWN_DATA_QUALITY, message.quality):
        out.add("marketdataevent.quality", "quality must be a known non-UNSPECIFIED value")
    detail = message.WhichOneof("detail")
    if detail is None:
        out.add("marketdataevent.detail", "detail is required")
    else:
        expected = {
            ev.MARKET_DATA_KIND_TICK: "tick",
            ev.MARKET_DATA_KIND_BAR: "bar",
            ev.MARKET_DATA_KIND_SNAPSHOT: "snapshot",
        }.get(message.kind)
        if expected is not None and detail != expected:
            out.add("marketdataevent.detail_mismatch", "detail does not match kind")
        if detail == "tick":
            _validate_market_tick(out, message.tick)
        elif detail == "bar":
            _validate_bar_close(out, message.bar)
        elif detail == "snapshot":
            _validate_market_snapshot(out, message.snapshot)


def _validate_order_intent(out: _Accumulator, message: ev.OrderIntent) -> None:
    _check_identifier(out, message.intent_id.value, "orderintent.intent_id")
    _check_identifier(out, message.order_id.value, "orderintent.order_id")
    _check_venue(out, message.venue, "orderintent.venue")
    _check_identifier(out, message.instrument.value, "orderintent.instrument")
    if not _known_non_unspecified(_KNOWN_ORDER_SIDE, message.side):
        out.add("orderintent.side", "side must be a known non-UNSPECIFIED value")
    if not _known_non_unspecified(_KNOWN_ORDER_TYPE, message.order_type):
        out.add("orderintent.order_type", "order_type must be a known non-UNSPECIFIED value")
    _check_quantity(out, message.quantity, "orderintent.quantity")
    if message.order_type == ev.ORDER_TYPE_LIMIT and not message.HasField("limit_price"):
        out.add("orderintent.limit_price_required", "LIMIT orders require limit_price")
    if message.order_type == ev.ORDER_TYPE_MARKET and message.HasField("limit_price"):
        out.add(
            "orderintent.limit_price_forbidden",
            "MARKET orders must not carry limit_price",
        )
    if message.HasField("limit_price"):
        _check_price(out, message.limit_price, "orderintent.limit_price")
    if not _known_non_unspecified(_KNOWN_TIME_IN_FORCE, message.time_in_force):
        out.add(
            "orderintent.time_in_force",
            "time_in_force must be a known non-UNSPECIFIED value",
        )
    if not message.HasField("created_at"):
        out.add("orderintent.created_at", "created_at is required")
    if message.HasField("proposal_id"):
        _check_identifier(out, message.proposal_id.value, "orderintent.proposal_id")


def _validate_order_update(out: _Accumulator, message: ev.OrderUpdate) -> None:
    _check_identifier(out, message.order_id.value, "orderupdate.order_id")
    # UNKNOWN is a legitimate, preserved state meaning "reconcile before
    # acting"; only UNSPECIFIED and out-of-range values are rejected.
    if not _known_non_unspecified(_KNOWN_EXECUTION_STATE, message.execution_state):
        out.add(
            "orderupdate.execution_state",
            "execution_state must be a known non-UNSPECIFIED value (UNKNOWN allowed)",
        )
    if not message.HasField("update_time"):
        out.add("orderupdate.update_time", "update_time is required")
    _check_venue(out, message.venue, "orderupdate.venue")
    _check_identifier(out, message.instrument.value, "orderupdate.instrument")
    if message.HasField("intent_id"):
        _check_identifier(out, message.intent_id.value, "orderupdate.intent_id")
    if message.HasField("broker_order_id"):
        _check_identifier(out, message.broker_order_id, "orderupdate.broker_order_id")
    if message.HasField("cumulative_filled_quantity"):
        _check_quantity(
            out,
            message.cumulative_filled_quantity,
            "orderupdate.cumulative_filled_quantity",
        )
    if message.HasField("leaves_quantity"):
        _check_quantity(out, message.leaves_quantity, "orderupdate.leaves_quantity")
    _check_note(
        out,
        message.reason,
        message.HasField("reason"),
        _MAX_NOTE_BYTES,
        "orderupdate.reason",
    )


def _validate_fee_line(out: _Accumulator, line: ev.FeeLine) -> None:
    if not _known_non_unspecified(_KNOWN_FEE_KIND, line.kind):
        out.add("feeline.kind", "fee kind must be a known non-UNSPECIFIED value")
    if not line.HasField("amount"):
        out.add("feeline.amount", "fee amount is required")
    else:
        _check_money(out, line.amount, "feeline.amount")
        if line.amount.minor_units < 0:
            out.add(
                "feeline.amount",
                "fee amounts must be non-negative (cost convention)",
            )


def _validate_fill_event(out: _Accumulator, message: ev.FillEvent) -> None:
    _check_identifier(out, message.fill_id.value, "fillevent.fill_id")
    _check_identifier(out, message.order_id.value, "fillevent.order_id")
    _check_venue(out, message.venue, "fillevent.venue")
    _check_identifier(out, message.instrument.value, "fillevent.instrument")
    if not _known_non_unspecified(_KNOWN_ORDER_SIDE, message.side):
        out.add("fillevent.side", "side must be a known non-UNSPECIFIED value")
    if message.quantity.units <= 0:
        out.add("fillevent.quantity", "fill quantity must be positive")
    _check_price(out, message.price, "fillevent.price")
    if message.price.units <= 0:
        out.add("fillevent.price", "fill price must be positive")
    if not message.HasField("fill_time"):
        out.add("fillevent.fill_time", "fill_time is required")
    for line in message.fees:
        _validate_fee_line(out, line)
    if message.HasField("intent_id"):
        _check_identifier(out, message.intent_id.value, "fillevent.intent_id")


def _validate_position_transition(out: _Accumulator, message: ev.PositionTransition) -> None:
    _check_identifier(out, message.instrument.value, "positiontransition.instrument")
    _check_venue(out, message.venue, "positiontransition.venue")
    _check_quantity(out, message.from_quantity, "positiontransition.from_quantity")
    _check_quantity(out, message.to_quantity, "positiontransition.to_quantity")
    if not _known_non_unspecified(_KNOWN_POSITION_CAUSE, message.cause):
        out.add("positiontransition.cause", "cause must be a known non-UNSPECIFIED value")
    if not message.HasField("transition_time"):
        out.add("positiontransition.transition_time", "transition_time is required")
    if message.HasField("reference_id"):
        _check_identifier(out, message.reference_id.value, "positiontransition.reference_id")


def _validate_corporate_action(out: _Accumulator, message: ev.CorporateActionEvent) -> None:
    _check_identifier(out, message.instrument.value, "corporateaction.instrument")
    _check_venue(out, message.venue, "corporateaction.venue")
    if not _known_non_unspecified(_KNOWN_CORPORATE_ACTION, message.action):
        out.add("corporateaction.action", "action must be a known non-UNSPECIFIED value")
    if not message.HasField("effective_at"):
        out.add("corporateaction.effective_at", "effective_at is required")
    ratio_kind = message.action in (
        ev.CORPORATE_ACTION_KIND_STOCK_SPLIT,
        ev.CORPORATE_ACTION_KIND_REVERSE_SPLIT,
        ev.CORPORATE_ACTION_KIND_BONUS_ISSUE,
        ev.CORPORATE_ACTION_KIND_RIGHTS_ISSUE,
    )
    if ratio_kind:
        if not message.HasField("ratio_numerator") or not message.HasField("ratio_denominator"):
            out.add(
                "corporateaction.ratio_required",
                "split-like actions require the ratio",
            )
        else:
            if message.ratio_numerator <= 0 or message.ratio_denominator <= 0:
                out.add("corporateaction.ratio", "ratio terms must be positive")
            if message.ratio_numerator == message.ratio_denominator:
                out.add("corporateaction.ratio", "ratio must not be 1:1")
    elif message.HasField("ratio_numerator") or message.HasField("ratio_denominator"):
        out.add(
            "corporateaction.ratio_forbidden",
            "ratio applies only to split-like actions",
        )
    cash_kind = message.action == ev.CORPORATE_ACTION_KIND_DIVIDEND_CASH
    if cash_kind and not message.HasField("cash_amount"):
        out.add("corporateaction.cash_required", "cash dividends require cash_amount")
    if not cash_kind and message.HasField("cash_amount"):
        out.add(
            "corporateaction.cash_forbidden",
            "cash_amount applies only to cash dividends",
        )
    if message.HasField("cash_amount"):
        _check_money(out, message.cash_amount, "corporateaction.cash")
        if message.cash_amount.minor_units < 0:
            out.add("corporateaction.cash", "cash_amount must be non-negative")
    _check_note(
        out,
        message.notes,
        message.HasField("notes"),
        _MAX_NOTE_BYTES,
        "corporateaction.notes",
    )


def _validate_settlement_state(out: _Accumulator, message: ev.SettlementStateEvent) -> None:
    _check_identifier(out, message.instrument.value, "settlementstate.instrument")
    _check_venue(out, message.venue, "settlementstate.venue")
    if not _known_non_unspecified(_KNOWN_SETTLEMENT_CYCLE, message.cycle):
        out.add("settlementstate.cycle", "cycle must be a known non-UNSPECIFIED value")
    _check_quantity(out, message.settled_quantity, "settlementstate.settled_quantity")
    _check_quantity(out, message.pending_quantity, "settlementstate.pending_quantity")
    if not message.HasField("settlement_date"):
        out.add("settlementstate.settlement_date", "settlement_date is required")
    if message.HasField("cash_settlement"):
        _check_money(out, message.cash_settlement, "settlementstate.cash_settlement")


def _validate_fx_mark(out: _Accumulator, message: ev.FXMarkEvent) -> None:
    if not message.HasField("rate"):
        out.add("fxmarkevent.rate", "rate is required")
    else:
        _check_exchange_rate(out, message.rate)
    if not _known_non_unspecified(_KNOWN_FX_PLANE, message.plane):
        out.add("fxmarkevent.plane", "plane must be a known non-UNSPECIFIED value")
    if not message.HasField("mark_time"):
        out.add("fxmarkevent.mark_time", "mark_time is required")
    if not message.HasField("available_from"):
        out.add("fxmarkevent.available_from", "available_from is required")
    if (
        message.HasField("mark_time")
        and message.HasField("available_from")
        and message.available_from.epoch_nanoseconds < message.mark_time.epoch_nanoseconds
    ):
        out.add("fxmarkevent.time_order", "available_from must be at or after mark_time")
    _check_identifier(out, message.rate_source, "fxmarkevent.rate_source")


def _validate_equity_checkpoint(out: _Accumulator, message: ev.EquityCheckpoint) -> None:
    _check_identifier(out, message.checkpoint_id.value, "equitycheckpoint.checkpoint_id")
    if not _known_non_unspecified(_KNOWN_CHECKPOINT_LEVEL, message.level):
        out.add("equitycheckpoint.level", "level must be a known non-UNSPECIFIED value")
    if not message.HasField("as_of"):
        out.add("equitycheckpoint.as_of", "as_of is required")
    if not message.HasField("equity"):
        out.add("equitycheckpoint.equity", "equity is required")
    else:
        _check_money(out, message.equity, "equitycheckpoint.equity")
        if message.equity.currency != fin.CURRENCY_CODE_INR:
            out.add(
                "equitycheckpoint.equity_currency",
                "checkpoint equity must be INR (canonical consolidation currency)",
            )
    if message.HasField("deposits"):
        _check_money(out, message.deposits, "equitycheckpoint.deposits")
        if message.deposits.minor_units < 0:
            out.add("equitycheckpoint.deposits", "deposits must be non-negative")
    if message.HasField("withdrawals"):
        _check_money(out, message.withdrawals, "equitycheckpoint.withdrawals")
        if message.withdrawals.minor_units < 0:
            out.add("equitycheckpoint.withdrawals", "withdrawals must be non-negative")
    if message.HasField("corrections"):
        _check_money(out, message.corrections, "equitycheckpoint.corrections")
    market_scoped = message.level in (
        ev.CHECKPOINT_LEVEL_PERIODIC,
        ev.CHECKPOINT_LEVEL_MARKET_CLOSE,
    )
    global_scoped = message.level in (
        ev.CHECKPOINT_LEVEL_GLOBAL_DAILY,
        ev.CHECKPOINT_LEVEL_EPISODE_TERMINAL,
    )
    if market_scoped and not message.HasField("market"):
        out.add(
            "equitycheckpoint.market_required",
            "PERIODIC and MARKET_CLOSE checkpoints require the market",
        )
    if global_scoped and message.HasField("market"):
        out.add(
            "equitycheckpoint.market_forbidden",
            "GLOBAL_DAILY and EPISODE_TERMINAL checkpoints are consolidated",
        )
    if message.HasField("market") and not _known_non_unspecified(_KNOWN_MARKET, message.market):
        out.add("equitycheckpoint.market", "market must be a known non-UNSPECIFIED value")
    if message.HasField("previous_equity"):
        _check_money(out, message.previous_equity, "equitycheckpoint.previous_equity")
    if message.HasField("reward_config_hash"):
        _check_identifier(out, message.reward_config_hash, "equitycheckpoint.reward_config_hash")


def _validate_reward_event(out: _Accumulator, message: ev.RewardEvent) -> None:
    _check_identifier(out, message.reward_id.value, "rewardevent.reward_id")
    _check_identifier(out, message.checkpoint_id.value, "rewardevent.checkpoint_id")
    _check_identifier(out, message.reward_config_hash, "rewardevent.reward_config_hash")
    # Financial points are freely signed; penalties can only subtract.
    if message.penalty_drawdown_micro > 0:
        out.add("rewardevent.penalty_drawdown", "penalties must be <= 0")
    if message.penalty_exposure_micro > 0:
        out.add("rewardevent.penalty_exposure", "penalties must be <= 0")
    if message.penalty_violation_micro > 0:
        out.add("rewardevent.penalty_violation", "penalties must be <= 0")
    for reference in message.input_event_references:
        _check_identifier(out, reference, "rewardevent.input_event_reference")
    if message.HasField("episode_id"):
        _check_identifier(out, message.episode_id, "rewardevent.episode_id")


def _validate_risk_violation(out: _Accumulator, message: ev.RiskViolationEvent) -> None:
    _check_identifier(out, message.violation_id.value, "riskviolation.violation_id")
    _check_identifier(out, message.violated_policy, "riskviolation.violated_policy")
    if not _known_non_unspecified(_KNOWN_VIOLATION_SEVERITY, message.severity):
        out.add("riskviolation.severity", "severity must be a known non-UNSPECIFIED value")
    if not message.HasField("detection_time"):
        out.add("riskviolation.detection_time", "detection_time is required")
    if message.HasField("proposal_id"):
        _check_identifier(out, message.proposal_id.value, "riskviolation.proposal_id")
    _check_note(
        out,
        message.detail,
        message.HasField("detail"),
        _MAX_NOTE_BYTES,
        "riskviolation.detail",
    )
    if message.HasField("blocked_action") and not _known_non_unspecified(
        _KNOWN_ORDER_ACTION, message.blocked_action
    ):
        out.add(
            "riskviolation.blocked_action",
            "blocked_action must be a known non-UNSPECIFIED value",
        )


def _validate_decision_experience(out: _Accumulator, message: ev.DecisionExperienceRecord) -> None:
    _check_identifier(out, message.decision_id.value, "decisionexperience.decision_id")
    if not message.HasField("decided_at"):
        out.add("decisionexperience.decided_at", "decided_at is required")
    _check_identifier(out, message.originating_agent, "decisionexperience.originating_agent")
    if message.HasField("proposal_id"):
        _check_identifier(out, message.proposal_id.value, "decisionexperience.proposal_id")
    if message.HasField("risk_decision_id"):
        _check_identifier(
            out, message.risk_decision_id.value, "decisionexperience.risk_decision_id"
        )
    for item in message.evidence:
        _check_evidence(out, item)
    for alternative in message.alternatives_considered:
        _check_alternative(out, alternative)
    if message.HasField("verdict") and not _known_non_unspecified(
        _KNOWN_RISK_VERDICT, message.verdict
    ):
        out.add(
            "decisionexperience.verdict",
            "verdict, when present, must be APPROVED or REJECTED",
        )
    if message.HasField("outcome") and not _known_non_unspecified(
        _KNOWN_DECISION_OUTCOME, message.outcome
    ):
        out.add(
            "decisionexperience.outcome",
            "outcome, when present, must be a known non-UNSPECIFIED value",
        )
    for reward_reference in message.reward_event_references:
        _check_identifier(out, reward_reference.value, "decisionexperience.reward_reference")
    if message.HasField("thesis_reference"):
        _check_identifier(out, message.thesis_reference, "decisionexperience.thesis_reference")
    if message.HasField("estimated_risk_bps") and message.estimated_risk_bps < 0:
        out.add(
            "decisionexperience.estimated_risk",
            "estimated_risk_bps must be non-negative when present",
        )
    if message.HasField("confidence_micro") and not (
        0 <= message.confidence_micro <= _MAX_CONFIDENCE_MICRO
    ):
        out.add("decisionexperience.confidence", "confidence_micro must be in [0, 1000000]")


def _validate_intelligence_exchange(
    out: _Accumulator, message: ev.IntelligenceExchangeEvent
) -> None:
    _check_identifier(out, message.exchange_id.value, "intelligenceexchange.exchange_id")
    _check_identifier(out, message.from_agent, "intelligenceexchange.from_agent")
    _check_identifier(out, message.to_agent, "intelligenceexchange.to_agent")
    if not _known_non_unspecified(_KNOWN_INTEL_KIND, message.kind):
        out.add("intelligenceexchange.kind", "kind must be a known non-UNSPECIFIED value")
    _check_note(
        out,
        message.subject,
        message.HasField("subject"),
        _MAX_SUBJECT_BYTES,
        "intelligenceexchange.subject",
    )
    _check_identifier(out, message.payload_reference, "intelligenceexchange.payload_reference")
    if not message.HasField("provenance"):
        out.add("intelligenceexchange.provenance", "provenance is required")
    else:
        _check_evidence(out, message.provenance)
    if message.HasField("content_version"):
        _check_identifier(out, message.content_version, "intelligenceexchange.content_version")
    if message.HasField("correlation_id"):
        _check_identifier(out, message.correlation_id.value, "intelligenceexchange.correlation_id")


def _validate_thesis_record(out: _Accumulator, message: ev.ThesisRecordEvent) -> None:
    _check_identifier(out, message.thesis_id, "thesisrecord.thesis_id")
    if message.HasField("instrument"):
        _check_identifier(out, message.instrument.value, "thesisrecord.instrument")
    if not _known_non_unspecified(_KNOWN_THESIS_TYPE, message.thesis_type):
        out.add("thesisrecord.thesis_type", "thesis_type must be a known non-UNSPECIFIED value")
    statement_bytes = len(message.statement.encode("utf-8"))
    if statement_bytes == 0 or statement_bytes > _MAX_NOTE_BYTES:
        out.add(
            "thesisrecord.statement",
            "statement must be non-empty and at most 4096 bytes",
        )
    if not message.HasField("created_at"):
        out.add("thesisrecord.created_at", "created_at is required")
    if not _known_non_unspecified(_KNOWN_THESIS_VALIDITY, message.validity_state):
        out.add(
            "thesisrecord.validity_state",
            "validity_state must be a known non-UNSPECIFIED value",
        )
    for reference in message.evidence_references:
        _check_identifier(out, reference, "thesisrecord.evidence_reference")
    if message.HasField("superseded_by"):
        _check_identifier(out, message.superseded_by, "thesisrecord.superseded_by")


def _validate_signal_received(out: _Accumulator, message: ev.SignalReceivedEvent) -> None:
    _check_identifier(out, message.signal_id.value, "signalreceived.signal_id")
    _check_identifier(out, message.source, "signalreceived.source")
    if not _known_non_unspecified(_KNOWN_SIGNAL_KIND, message.kind):
        out.add("signalreceived.kind", "kind must be a known non-UNSPECIFIED value")
    _check_identifier(out, message.payload_reference, "signalreceived.payload_reference")
    if not message.HasField("received_at"):
        out.add("signalreceived.received_at", "received_at is required")
    if not message.HasField("available_from"):
        out.add("signalreceived.available_from", "available_from is required")
    if (
        message.HasField("received_at")
        and message.HasField("available_from")
        and message.available_from.epoch_nanoseconds < message.received_at.epoch_nanoseconds
    ):
        out.add(
            "signalreceived.time_order",
            "available_from must be at or after received_at",
        )
    if message.HasField("correlation_id"):
        _check_identifier(out, message.correlation_id.value, "signalreceived.correlation_id")


def _validate_correction(out: _Accumulator, message: ev.CorrectionEvent) -> None:
    _check_identifier(out, message.correction_id.value, "correctionevent.correction_id")
    if not _known_non_unspecified(_KNOWN_CORRECTION_KIND, message.kind):
        out.add("correctionevent.kind", "kind must be a known non-UNSPECIFIED value")
    if not message.HasField("amount"):
        out.add("correctionevent.amount", "amount is required")
    else:
        _check_money(out, message.amount, "correctionevent.amount")
    if not _known_non_unspecified(_KNOWN_REWARD_TREATMENT, message.reward_treatment):
        out.add(
            "correctionevent.reward_treatment",
            "reward_treatment is required (UNSPECIFIED rejected)",
        )
    if not message.HasField("finalized_at"):
        out.add("correctionevent.finalized_at", "finalized_at is required")
    if message.HasField("checkpoint_reference"):
        _check_identifier(
            out,
            message.checkpoint_reference.value,
            "correctionevent.checkpoint_reference",
        )
    _check_note(
        out,
        message.notes,
        message.HasField("notes"),
        _MAX_NOTE_BYTES,
        "correctionevent.notes",
    )


def _validate_session_event(out: _Accumulator, message: ev.SessionEvent) -> None:
    if not _known_non_unspecified(_KNOWN_MARKET, message.market):
        out.add("sessionevent.market", "market must be a known non-UNSPECIFIED value")
    if not _known_non_unspecified(_KNOWN_SESSION_STATE, message.state):
        out.add("sessionevent.state", "state must be a known non-UNSPECIFIED value")
    if not message.HasField("session_date"):
        out.add("sessionevent.session_date", "session_date is required")
    if not message.HasField("transition_time"):
        out.add("sessionevent.transition_time", "transition_time is required")
    if message.HasField("venue") and not _known_non_unspecified(_KNOWN_EXCHANGE, message.venue):
        out.add("sessionevent.venue", "venue must be a known non-UNSPECIFIED exchange")
    _check_note(
        out,
        message.detail,
        message.HasField("detail"),
        _MAX_NOTE_BYTES,
        "sessionevent.detail",
    )


def _validate_config_version(out: _Accumulator, message: ev.ConfigVersionEvent) -> None:
    if not _known_non_unspecified(_KNOWN_CONFIG_KIND, message.config_kind):
        out.add(
            "configversion.config_kind",
            "config_kind must be a known non-UNSPECIFIED value",
        )
    if not message.config_hash:
        out.add("configversion.config_hash", "config_hash is required")
    else:
        _check_identifier(out, message.config_hash, "configversion.config_hash")
    if not message.HasField("activated_at"):
        out.add("configversion.activated_at", "activated_at is required")
    _check_identifier(out, message.activated_by, "configversion.activated_by")
    if message.HasField("superseded_hash"):
        _check_identifier(out, message.superseded_hash, "configversion.superseded_hash")
    _check_note(
        out,
        message.notes,
        message.HasField("notes"),
        _MAX_NOTE_BYTES,
        "configversion.notes",
    )


def _validate_conversion_event(out: _Accumulator, message: ev.CurrencyConversionEvent) -> None:
    if not message.HasField("record"):
        out.add("conversionevent.record", "record is required")
    else:
        _check_conversion_record(out, message.record)


# ---------------------------------------------------------------------------
# Envelope.
# ---------------------------------------------------------------------------

_PAYLOAD_VALIDATORS: dict[str, Callable[[_Accumulator, Any], None]] = {
    "market_tick": _validate_market_tick,
    "market_snapshot": _validate_market_snapshot,
    "bar_close": _validate_bar_close,
    "portfolio_snapshot": _validate_portfolio_snapshot,
    "engine_heartbeat": _validate_engine_heartbeat,
    "intel_heartbeat": _validate_intel_heartbeat,
    "trade_proposal": _validate_trade_proposal,
    "proposal_ack": _validate_proposal_ack,
    "risk_decision": _validate_risk_decision,
    "control_command": _validate_control_command,
    "control_ack": _validate_control_ack,
    "market_data_event": _validate_market_data_event,
    "order_intent": _validate_order_intent,
    "order_update": _validate_order_update,
    "fill_event": _validate_fill_event,
    "position_transition": _validate_position_transition,
    "corporate_action_event": _validate_corporate_action,
    "settlement_state_event": _validate_settlement_state,
    "fx_mark_event": _validate_fx_mark,
    "equity_checkpoint": _validate_equity_checkpoint,
    "reward_event": _validate_reward_event,
    "risk_violation_event": _validate_risk_violation,
    "decision_experience_record": _validate_decision_experience,
    "intelligence_exchange_event": _validate_intelligence_exchange,
    "thesis_record_event": _validate_thesis_record,
    "signal_received_event": _validate_signal_received,
    "correction_event": _validate_correction,
    "session_event": _validate_session_event,
    "config_version_event": _validate_config_version,
    "currency_conversion_event": _validate_conversion_event,
}

_PAYLOAD_FIELD_TO_TYPE = {
    field: payload_type for payload_type, field in _ONEOF_FIELD_BY_PAYLOAD_TYPE.items()
}


def validate_envelope(envelope: env.Envelope) -> ValidationResult:
    """Full envelope validation: metadata rules plus payload dispatch."""
    out = _Accumulator()

    if envelope.schema_version != 1:
        out.add(
            "envelope.schema_version",
            "schema_version must be exactly 1 (absent, zero and unknown values are rejected)",
        )
    _check_identifier(out, envelope.message_id, "envelope.message_id")

    if not _known_non_unspecified(_KNOWN_DELIVERY_CLASS, envelope.delivery_class):
        out.add(
            "envelope.delivery_class",
            "delivery_class must be a known non-UNSPECIFIED value",
        )
    if not _known_non_unspecified(_KNOWN_PAYLOAD_TYPE, envelope.payload_type):
        out.add("envelope.payload_type", "payload_type must be a known non-UNSPECIFIED value")

    payload_field = envelope.WhichOneof("payload")
    if payload_field is None:
        out.add("envelope.payload_required", "a payload is required")
    else:
        field_number = envelope.DESCRIPTOR.fields_by_name[payload_field].number
        payload_type = _PAYLOAD_FIELD_TO_TYPE.get(field_number)
        if payload_type is None:
            out.add(
                "envelope.payload_type_mismatch",
                "payload field is outside the declared payload range",
            )
        elif envelope.payload_type != payload_type:
            out.add(
                "envelope.payload_type_mismatch",
                "payload_type does not match the set payload",
            )
        elif _known_non_unspecified(
            _KNOWN_DELIVERY_CLASS, envelope.delivery_class
        ) and envelope.delivery_class != _payload_delivery_class(payload_type):
            out.add(
                "envelope.delivery_class_mismatch",
                "delivery_class does not match the payload's delivery class",
            )

    if not envelope.HasField("emitted_at"):
        out.add("envelope.emitted_at", "emitted_at is required for every delivery class")

    if not envelope.HasField("sequence"):
        out.add("envelope.sequence_required", "sequence is required for every delivery class")

    if envelope.delivery_class == env.DELIVERY_CLASS_CRITICAL:
        if not envelope.HasField("correlation_id"):
            out.add(
                "envelope.correlation_required",
                "critical messages require a correlation id",
            )
        if not envelope.HasField("expires_at"):
            out.add("envelope.expires_required", "critical messages require expiry")
        if (
            envelope.HasField("expires_at")
            and envelope.HasField("emitted_at")
            and envelope.expires_at.epoch_nanoseconds <= envelope.emitted_at.epoch_nanoseconds
        ):
            out.add(
                "envelope.expires_before_emitted",
                "expires_at must be strictly after emitted_at",
            )
    elif envelope.delivery_class == env.DELIVERY_CLASS_TELEMETRY:
        if envelope.HasField("correlation_id"):
            out.add(
                "envelope.correlation_forbidden",
                "telemetry messages must not carry a correlation id",
            )
        if envelope.HasField("expires_at"):
            out.add(
                "envelope.expires_forbidden",
                "telemetry messages must not carry expiry",
            )
    elif envelope.delivery_class == env.DELIVERY_CLASS_DURABLE and envelope.HasField("expires_at"):
        out.add("envelope.expires_forbidden", "durable messages must not carry expiry")
    if envelope.HasField("correlation_id"):
        _check_identifier(out, envelope.correlation_id.value, "envelope.correlation_invalid")

    if payload_field is not None:
        validator = _PAYLOAD_VALIDATORS.get(payload_field)
        if validator is not None:
            validator(out, getattr(envelope, payload_field))

    return out.result()


def _payload_delivery_class(payload_type: int) -> int:
    for delivery_class, payload_types in _PAYLOAD_TYPES_BY_CLASS.items():
        if payload_type in payload_types:
            return delivery_class
    return 0


# ---------------------------------------------------------------------------
# Per-message validation (mirror of the C++ validate() overloads). Accepts any
# payload or shared-primitive message; envelope validation is separate.
# ---------------------------------------------------------------------------


def _validate_money_primitive(out: _Accumulator, message: fin.Money) -> None:
    _check_money(out, message, "money.currency")


def _validate_price_primitive(out: _Accumulator, message: fin.Price) -> None:
    _check_price(out, message, "price.rule")


def _validate_quantity_primitive(out: _Accumulator, message: fin.Quantity) -> None:
    _check_quantity(out, message, "quantity.rule")


_MESSAGE_VALIDATORS: dict[type[Any], Callable[[_Accumulator, Any], None]] = {
    fin.Money: _validate_money_primitive,
    fin.Price: _validate_price_primitive,
    fin.Quantity: _validate_quantity_primitive,
    fin.ExchangeRate: _check_exchange_rate,
    fin.CurrencyConversionRecord: _check_conversion_record,
    ev.EvidenceItem: _check_evidence,
    tele.MarketTick: _validate_market_tick,
    tele.MarketSnapshot: _validate_market_snapshot,
    tele.BarClose: _validate_bar_close,
    tele.PortfolioSnapshot: _validate_portfolio_snapshot,
    tele.EngineHeartbeat: _validate_engine_heartbeat,
    tele.IntelHeartbeat: _validate_intel_heartbeat,
    crit.TradeProposal: _validate_trade_proposal,
    crit.ProposalAck: _validate_proposal_ack,
    crit.RiskDecision: _validate_risk_decision,
    crit.ControlCommand: _validate_control_command,
    crit.ControlAck: _validate_control_ack,
    ev.MarketDataEvent: _validate_market_data_event,
    ev.OrderIntent: _validate_order_intent,
    ev.OrderUpdate: _validate_order_update,
    ev.FillEvent: _validate_fill_event,
    ev.PositionTransition: _validate_position_transition,
    ev.CorporateActionEvent: _validate_corporate_action,
    ev.SettlementStateEvent: _validate_settlement_state,
    ev.FXMarkEvent: _validate_fx_mark,
    ev.EquityCheckpoint: _validate_equity_checkpoint,
    ev.RewardEvent: _validate_reward_event,
    ev.RiskViolationEvent: _validate_risk_violation,
    ev.DecisionExperienceRecord: _validate_decision_experience,
    ev.IntelligenceExchangeEvent: _validate_intelligence_exchange,
    ev.ThesisRecordEvent: _validate_thesis_record,
    ev.SignalReceivedEvent: _validate_signal_received,
    ev.CorrectionEvent: _validate_correction,
    ev.SessionEvent: _validate_session_event,
    ev.ConfigVersionEvent: _validate_config_version,
    ev.CurrencyConversionEvent: _validate_conversion_event,
}


def validate(message: object) -> ValidationResult:
    """Validate a single message (payload or shared primitive)."""
    validator = _MESSAGE_VALIDATORS.get(type(message))
    if validator is None:
        raise TypeError(f"no validator registered for {type(message).__name__}")
    out = _Accumulator()
    validator(out, message)
    return out.result()
