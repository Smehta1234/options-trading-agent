#!/usr/bin/env python3
"""Independent golden-fixture generator for agota contracts (P03).

Writes binary protobuf fixtures by hand-encoding the protobuf wire format.
No protobuf library is imported anywhere in this file: the expected bytes are
authored from the .proto field numbers and the documented value tables, making
the fixtures independent of the C++ and Python protobuf runtimes they test.

Every fixture is a complete Envelope. Field numbers are transcribed from
contracts/proto/agota/contracts/v1/*.proto and cross-checked by the test
suites: both languages must parse each fixture, validate it, and re-serialize
it byte-identically.

Rules encoded here (implicit-presence scalars):
  - non-optional scalar fields are omitted when equal to their default, so a
    real runtime's re-serialization stays byte-identical;
  - optional scalars and message fields are always emitted when set, even when
    zero-valued (presence is preserved).

Usage:
  python3 -I contracts/testing/gen_goldens.py            # (re)write fixtures
  python3 -I contracts/testing/gen_goldens.py --check    # verify determinism
"""

from __future__ import annotations

import sys
from pathlib import Path

GOLDENS_DIR = Path(__file__).resolve().parent / "goldens"

# ---------------------------------------------------------------------------
# Minimal protobuf wire-format encoder (independent by construction).
# ---------------------------------------------------------------------------


def _varint(value: int) -> bytes:
    if value < 0:
        raise ValueError("varint needs a non-negative argument")
    out = bytearray()
    while True:
        byte = value & 0x7F
        value >>= 7
        if value:
            out.append(byte | 0x80)
        else:
            out.append(byte)
            return bytes(out)


def _key(field: int, wire_type: int) -> bytes:
    return _varint((field << 3) | wire_type)


def _uint32(field: int, value: int) -> bytes:
    if value == 0:
        return b""
    return _key(field, 0) + _varint(value)


def _uint64_opt(field: int, value: int, present: bool = True) -> bytes:
    if not present:
        return b""
    return _key(field, 0) + _varint(value)


def _int64(field: int, value: int) -> bytes:
    if value == 0:
        return b""
    return _int64_opt(field, value)


def _int64_opt(field: int, value: int, present: bool = True) -> bytes:
    if not present:
        return b""
    if value < 0:
        value += 1 << 64
    return _key(field, 0) + _varint(value)


def _enum(field: int, value: int) -> bytes:
    if value == 0:
        return b""
    return _key(field, 0) + _varint(value)


def _enum_opt(field: int, value: int, present: bool = True) -> bytes:
    if not present:
        return b""
    return _key(field, 0) + _varint(value)


def _bool(field: int, value: bool) -> bytes:
    if not value:
        return b""
    return _key(field, 0) + _varint(1)


def _bool_opt(field: int, value: bool, present: bool = True) -> bytes:
    if not present:
        return b""
    return _key(field, 0) + _varint(1 if value else 0)


def _string(field: int, value: str) -> bytes:
    if value == "":
        return b""
    raw = value.encode("utf-8")
    return _key(field, 2) + _varint(len(raw)) + raw


def _message(field: int, payload: bytes) -> bytes:
    # Always emitted: message fields carry presence even when their content
    # encodes to zero bytes (e.g. Timestamp(epoch 0)).
    return _key(field, 2) + _varint(len(payload)) + payload


def _ts(field: int, ns: int) -> bytes:
    return _message(field, _int64(1, ns))


def _id(field: int, value: str) -> bytes:
    return _message(field, _string(1, value))


def _money(field: int, currency: int, minor: int) -> bytes:
    return _message(field, _enum(1, currency) + _int64(2, minor))


def _price(field: int, currency: int, units: int) -> bytes:
    return _message(field, _enum(1, currency) + _int64(2, units))


def _quantity(field: int, units: int) -> bytes:
    return _message(field, _int64(1, units))


def _venue(field: int, market: int, exchange: int) -> bytes:
    return _message(field, _enum(1, market) + _enum(2, exchange))


def _rate(field: int, source: int, target: int, num: int, den: int) -> bytes:
    return _message(field, _enum(1, source) + _enum(2, target) + _int64(3, num) + _int64(4, den))


# Enum constants (values mirrored from the .proto files).
INR, USD = 1, 2
MKT_INDIA, MKT_US = 1, 2
NSE, BSE, NYSE, NASDAQ = 1, 2, 3, 4
ROUND_TZ, ROUND_FLOOR, ROUND_CEIL, ROUND_TIES_EVEN = 1, 2, 3, 4
QUAL_FRESH, QUAL_STALE, QUAL_CONSERV = 1, 2, 3
STATE_RUNNING, STATE_DEGRADED = 2, 3
ACT_BUY, ACT_SELL, ACT_HOLD, ACT_REDUCE, ACT_STAY_FLAT = 1, 2, 3, 4, 5
ACK_ACCEPTED, ACK_REJ_EXPIRED = 1, 3
VERDICT_APPROVED, VERDICT_REJECTED = 1, 2
CTRL_HALT, CTRL_RESUME = 3, 4
CTRL_ACK_APPLIED = 2
KIND_TICK, KIND_BAR, KIND_SNAPSHOT = 1, 2, 3
SIDE_BUY, SIDE_SELL = 1, 2
OT_MARKET, OT_LIMIT = 1, 2
TIF_DAY, TIF_IOC = 1, 2
EXEC_PARTIAL, EXEC_UNKNOWN = 3, 8
CAUSE_TRADE = 1
CA_SPLIT, CA_DIVIDEND = 1, 3
CYCLE_T1 = 1
PLANE_ACC, PLANE_RISK = 1, 2
CKPT_MARKET_CLOSE, CKPT_GLOBAL_DAILY, CKPT_EPISODE = 2, 3, 4
SEV_HARD = 2
OUTCOME_POSITIVE, OUTCOME_NEUTRAL = 1, 3
INTEL_FINDING = 1
THESIS_ENTRY, THESIS_HOLD = 1, 2
THESIS_ACTIVE = 2
SIGNAL_NEWS = 2
CORR_FEE_MIS_BILL = 2
TREAT_EXCLUDED, TREAT_INCLUDED = 1, 2
SESS_OPEN = 2
CONFIG_RISK = 1
FEE_BROKERAGE, FEE_TAX = 1, 2

# Delivery classes and payload types (envelope.proto).
CLS_TELEMETRY, CLS_CRITICAL, CLS_DURABLE = 1, 2, 3
PT_MARKET_TICK = 1
PT_MARKET_SNAPSHOT = 2
PT_BAR_CLOSE = 3
PT_PORTFOLIO_SNAPSHOT = 4
PT_ENGINE_HEARTBEAT = 5
PT_INTEL_HEARTBEAT = 6
PT_TRADE_PROPOSAL = 7
PT_PROPOSAL_ACK = 8
PT_RISK_DECISION = 9
PT_CONTROL_COMMAND = 10
PT_CONTROL_ACK = 11
PT_MARKET_DATA_EVENT = 12
PT_ORDER_INTENT = 13
PT_ORDER_UPDATE = 14
PT_FILL_EVENT = 15
PT_POSITION_TRANSITION = 16
PT_CORPORATE_ACTION = 17
PT_SETTLEMENT_STATE = 18
PT_FX_MARK = 19
PT_EQUITY_CHECKPOINT = 20
PT_REWARD_EVENT = 21
PT_RISK_VIOLATION = 22
PT_DECISION_EXPERIENCE = 23
PT_INTELLIGENCE_EXCHANGE = 24
PT_THESIS_RECORD = 25
PT_SIGNAL_RECEIVED = 26
PT_CORRECTION = 27
PT_SESSION_EVENT = 28
PT_CONFIG_VERSION = 29
PT_CURRENCY_CONVERSION = 30

# Envelope oneof payload field numbers (payload_type N -> field 15 + N).
PAYLOAD_FIELD = {pt: 15 + pt for pt in range(1, 31)}

# Synthetic but realistic timestamps (UTC ns, 2026-12-28/29 session window).
T_OPEN = 1798121700000000000  # India open 2026-12-28
T_TICK = 1798121730000000000
T_TICK2 = 1798121760000000000
T_BAR_OPEN = 1798121700000000000
T_BAR_CLOSE = 1798121760000000000
T_US_OPEN = 1798169400000000000  # US session (IST evening)
T_CLOSE_INDIA = 1798143600000000000
T_GLOBAL = 1798177200000000000
T_GLOBAL2 = 1798263600000000000


def envelope(
    message_id: str,
    delivery_class: int,
    payload_type_wire: int,
    emitted_at: int | None,
    payload: bytes | None,
    *,
    payload_field: int | None = None,
    sequence: int | None = None,
    correlation: str | None = None,
    expires_at: int | None = None,
    schema_version: int | None = 1,
) -> bytes:
    out = _uint32(1, schema_version or 0)
    out += _string(2, message_id)
    out += _enum(3, delivery_class)
    out += _enum(4, payload_type_wire)
    if emitted_at is not None:
        out += _ts(5, emitted_at)
    if sequence is not None:
        out += _int64_opt(6, sequence)
    if correlation is not None:
        out += _id(7, correlation)
    if expires_at is not None:
        out += _ts(8, expires_at)
    if payload is not None:
        field = payload_field if payload_field is not None else 15 + payload_type_wire
        out += _message(field, payload)
    return out


# ---------------------------------------------------------------------------
# Payload builders (field numbers transcribed from the .proto files).
# ---------------------------------------------------------------------------


def market_tick(
    *,
    instrument: str,
    market: int,
    exchange: int,
    currency: int,
    units: int,
    qty_units: int | None,
    event_time: int,
) -> bytes:
    out = _id(1, instrument) + _venue(2, market, exchange) + _price(3, currency, units)
    if qty_units is not None:
        out += _quantity(4, qty_units)
    return out + _ts(5, event_time)


def market_snapshot(
    *,
    instrument: str,
    market: int,
    exchange: int,
    currency: int,
    bid: int | None,
    ask: int | None,
    last: int | None,
    event_time: int,
) -> bytes:
    out = _id(1, instrument) + _venue(2, market, exchange)
    if bid is not None:
        out += _price(3, currency, bid)
    if ask is not None:
        out += _price(4, currency, ask)
    if last is not None:
        out += _price(5, currency, last)
    return out + _ts(6, event_time)


def bar_close(
    *,
    instrument: str,
    market: int,
    exchange: int,
    currency: int,
    period: int,
    o: int,
    h: int,
    low: int,
    c: int,
    volume: int,
    open_time: int,
    close_time: int,
) -> bytes:
    return (
        _id(1, instrument)
        + _venue(2, market, exchange)
        + _enum(3, period)
        + _price(4, currency, o)
        + _price(5, currency, h)
        + _price(6, currency, low)
        + _price(7, currency, c)
        + _quantity(8, volume)
        + _ts(9, open_time)
        + _ts(10, close_time)
    )


def portfolio_snapshot(
    *,
    as_of: int,
    equity_currency: int,
    equity_minor: int,
    cash: list[tuple[int, int]],
    positions: list[bytes],
    quality: int,
) -> bytes:
    out = _ts(1, as_of) + _money(2, equity_currency, equity_minor)
    for currency, minor in cash:
        out += _money(3, currency, minor)
    for position in positions:
        out += _message(4, position)
    return out + _enum(5, quality)


def position_line(
    *,
    instrument: str,
    market: int,
    exchange: int,
    qty: int,
    marked_currency: int | None,
    marked_minor: int | None,
) -> bytes:
    out = _id(1, instrument) + _venue(2, market, exchange) + _quantity(3, qty)
    if marked_currency is not None:
        out += _money(4, marked_currency, marked_minor or 0)
    return out


def heartbeat(*, component: str, state: int, as_of: int, detail: str | None = None) -> bytes:
    out = _string(1, component) + _enum(2, state) + _ts(3, as_of)
    if detail is not None:
        out += _string(4, detail)
    return out


def engine_heartbeat(payload: bytes) -> bytes:
    return _message(1, payload)


def trade_proposal(
    *,
    proposal_id: str,
    decision_id: str,
    agent: str,
    market: int,
    exchange: int,
    instrument: str,
    action: int,
    qty: int | None,
    price_currency: int | None,
    price_units: int | None,
    decision_time: int,
    expires_at: int,
    evidence: list[str],
    thesis: str | None,
    exp_ret_bps: int | None,
    est_risk_bps: int | None,
    confidence: int | None,
) -> bytes:
    out = (
        _id(1, proposal_id)
        + _id(2, decision_id)
        + _string(3, agent)
        + _venue(4, market, exchange)
        + _id(5, instrument)
        + _enum(6, action)
    )
    if qty is not None:
        out += _quantity(7, qty)
    if price_currency is not None:
        out += _price(8, price_currency, price_units or 0)
    out += _ts(9, decision_time) + _ts(10, expires_at)
    for reference in evidence:
        out += _string(11, reference)
    if thesis is not None:
        out += _string(12, thesis)
    out += _int64_opt(13, exp_ret_bps or 0, exp_ret_bps is not None)
    out += _int64_opt(14, est_risk_bps or 0, est_risk_bps is not None)
    out += _int64_opt(15, confidence or 0, confidence is not None)
    return out


def proposal_ack(
    *,
    proposal_id: str,
    status: int,
    received_at: int,
    acked_by: str,
    detail: str | None = None,
    decision_id: str | None = None,
) -> bytes:
    out = _id(1, proposal_id) + _enum(2, status) + _ts(3, received_at) + _string(4, acked_by)
    if detail is not None:
        out += _string(5, detail)
    if decision_id is not None:
        out += _id(6, decision_id)
    return out


def risk_decision(
    *,
    decision_id: str,
    proposal_id: str,
    verdict: int | None,
    reasons: list[str],
    decision_time: int,
    version: int | None = None,
    config_hash: str | None = None,
) -> bytes:
    out = _id(1, decision_id) + _id(2, proposal_id)
    out += _enum_opt(3, verdict or 0, verdict is not None)
    for reason in reasons:
        out += _string(4, reason)
    out += _ts(5, decision_time)
    out += _uint32(6, version or 0) if version is not None else b""
    if config_hash is not None:
        out += _string(7, config_hash)
    return out


def control_command(
    *,
    command_id: str,
    action: int,
    issued_at: int,
    expires_at: int,
    issued_by: str,
    rationale: str | None = None,
) -> bytes:
    out = _id(1, command_id) + _enum(2, action) + _ts(3, issued_at) + _ts(4, expires_at)
    out += _string(5, issued_by)
    if rationale is not None:
        out += _string(6, rationale)
    return out


def control_ack(
    *, command_id: str, status: int, completed_at: int, acked_by: str, detail: str | None = None
) -> bytes:
    out = _id(1, command_id) + _enum(2, status) + _ts(3, completed_at) + _string(4, acked_by)
    if detail is not None:
        out += _string(5, detail)
    return out


def market_data_event_tick(
    tick_payload: bytes,
    *,
    instrument: str,
    market: int,
    exchange: int,
    event_time: int,
    received_time: int,
    quality: int,
) -> bytes:
    return (
        _enum(1, KIND_TICK)
        + _id(2, instrument)
        + _venue(3, market, exchange)
        + _ts(4, event_time)
        + _ts(5, received_time)
        + _enum(6, quality)
        + _message(7, tick_payload)
    )


def market_data_event_bar(
    bar_payload: bytes,
    *,
    instrument: str,
    market: int,
    exchange: int,
    event_time: int,
    received_time: int,
    quality: int,
) -> bytes:
    return (
        _enum(1, KIND_BAR)
        + _id(2, instrument)
        + _venue(3, market, exchange)
        + _ts(4, event_time)
        + _ts(5, received_time)
        + _enum(6, quality)
        + _message(8, bar_payload)
    )


def order_intent(
    *,
    intent_id: str,
    order_id: str,
    market: int,
    exchange: int,
    instrument: str,
    side: int,
    order_type: int,
    qty: int,
    limit_currency: int | None,
    limit_units: int | None,
    tif: int,
    created_at: int,
    proposal_id: str | None = None,
) -> bytes:
    out = (
        _id(1, intent_id)
        + _id(2, order_id)
        + _venue(3, market, exchange)
        + _id(4, instrument)
        + _enum(5, side)
        + _enum(6, order_type)
        + _quantity(7, qty)
    )
    if limit_currency is not None:
        out += _price(8, limit_currency, limit_units or 0)
    return (
        out
        + _enum(9, tif)
        + _ts(10, created_at)
        + (_id(11, proposal_id) if proposal_id is not None else b"")
    )


def order_update(
    *,
    order_id: str,
    state: int,
    update_time: int,
    market: int,
    exchange: int,
    instrument: str,
    intent_id: str | None = None,
    broker_order_id: str | None = None,
    cumulative: int | None = None,
    leaves: int | None = None,
    reason: str | None = None,
) -> bytes:
    out = (
        _id(1, order_id)
        + _enum(2, state)
        + _ts(3, update_time)
        + _venue(4, market, exchange)
        + _id(5, instrument)
    )
    if intent_id is not None:
        out += _id(6, intent_id)
    if broker_order_id is not None:
        out += _string(7, broker_order_id)
    if cumulative is not None:
        out += _quantity(8, cumulative)
    if leaves is not None:
        out += _quantity(9, leaves)
    if reason is not None:
        out += _string(10, reason)
    return out


def fill_event(
    *,
    fill_id: str,
    order_id: str,
    market: int,
    exchange: int,
    instrument: str,
    side: int,
    qty: int,
    currency: int,
    units: int,
    fill_time: int,
    fees: list[tuple[int, int, int]],
    intent_id: str | None = None,
) -> bytes:
    out = (
        _id(1, fill_id)
        + _id(2, order_id)
        + _venue(3, market, exchange)
        + _id(4, instrument)
        + _enum(5, side)
        + _quantity(6, qty)
        + _price(7, currency, units)
        + _ts(8, fill_time)
    )
    for kind, fee_currency, fee_minor in fees:
        out += _message(9, _enum(1, kind) + _money(2, fee_currency, fee_minor))
    if intent_id is not None:
        out += _id(10, intent_id)
    return out


def position_transition(
    *,
    instrument: str,
    market: int,
    exchange: int,
    from_qty: int,
    to_qty: int,
    cause: int,
    at: int,
    reference: str | None = None,
) -> bytes:
    out = (
        _id(1, instrument)
        + _venue(2, market, exchange)
        + _quantity(3, from_qty)
        + _quantity(4, to_qty)
        + _enum(5, cause)
        + _ts(6, at)
    )
    if reference is not None:
        out += _id(7, reference)
    return out


def corporate_action(
    *,
    instrument: str,
    market: int,
    exchange: int,
    action: int,
    effective_at: int,
    ratio_num: int | None = None,
    ratio_den: int | None = None,
    cash_currency: int | None = None,
    cash_minor: int | None = None,
    record_date: int | None = None,
    notes: str | None = None,
) -> bytes:
    out = _id(1, instrument) + _venue(2, market, exchange) + _enum(3, action) + _ts(4, effective_at)
    out += _int64_opt(5, ratio_num or 0, ratio_num is not None)
    out += _int64_opt(6, ratio_den or 0, ratio_den is not None)
    if cash_currency is not None:
        out += _money(7, cash_currency, cash_minor or 0)
    if record_date is not None:
        out += _ts(8, record_date)
    if notes is not None:
        out += _string(9, notes)
    return out


def settlement_state(
    *,
    instrument: str,
    market: int,
    exchange: int,
    cycle: int,
    settled: int,
    pending: int,
    settlement_date: int,
    cash_currency: int | None = None,
    cash_minor: int | None = None,
) -> bytes:
    out = (
        _id(1, instrument)
        + _venue(2, market, exchange)
        + _enum(3, cycle)
        + _quantity(4, settled)
        + _quantity(5, pending)
        + _ts(6, settlement_date)
    )
    if cash_currency is not None:
        out += _money(7, cash_currency, cash_minor or 0)
    return out


def fx_mark(
    *,
    source: int,
    target: int,
    num: int,
    den: int,
    plane: int,
    mark_time: int,
    available_from: int,
    rate_source: str,
    source_override: int | None = None,
) -> bytes:
    rate = _rate(1, source_override if source_override is not None else source, target, num, den)
    return (
        rate
        + _enum(2, plane)
        + _ts(3, mark_time)
        + _ts(4, available_from)
        + _string(5, rate_source)
    )


def equity_checkpoint(
    *,
    checkpoint_id: str,
    level: int,
    as_of: int,
    equity_minor: int,
    deposits: int | None = None,
    withdrawals: int | None = None,
    corrections: int | None = None,
    market: int | None = None,
    previous_minor: int | None = None,
    reward_hash: str | None = None,
    equity_currency: int = INR,
) -> bytes:
    out = (
        _id(1, checkpoint_id)
        + _enum(2, level)
        + _ts(3, as_of)
        + _money(4, equity_currency, equity_minor)
    )
    if deposits is not None:
        out += _money(5, INR, deposits)
    if withdrawals is not None:
        out += _money(6, INR, withdrawals)
    if corrections is not None:
        out += _money(7, INR, corrections)
    out += _enum_opt(8, market or 0, market is not None)
    if previous_minor is not None:
        out += _money(9, INR, previous_minor)
    if reward_hash is not None:
        out += _string(10, reward_hash)
    return out


def reward_event(
    *,
    reward_id: str,
    checkpoint_id: str | None,
    config_hash: str,
    financial: int,
    drawdown: int = 0,
    exposure: int = 0,
    violation: int = 0,
    risk_eff: int | None = None,
    inputs: list[str] | None = None,
    episode: str | None = None,
    checkpoint_present: bool = True,
) -> bytes:
    out = _id(1, reward_id)
    if checkpoint_present:
        out += _id(2, checkpoint_id or "")
    out += _string(3, config_hash)
    out += _int64(4, financial) + _int64(5, drawdown) + _int64(6, exposure) + _int64(7, violation)
    out += _int64_opt(8, risk_eff or 0, risk_eff is not None)
    for reference in inputs or []:
        out += _string(9, reference)
    if episode is not None:
        out += _string(10, episode)
    return out


def evidence_item(
    *,
    reference: str,
    source: str,
    published: int | None = None,
    available: int | None = None,
    expires: int | None = None,
    confidence: int | None = None,
) -> bytes:
    out = _string(1, reference) + _string(2, source)
    if published is not None:
        out += _ts(3, published)
    if available is not None:
        out += _ts(4, available)
    if expires is not None:
        out += _ts(5, expires)
    out += _int64_opt(6, confidence or 0, confidence is not None)
    return out


def alternative(
    *,
    label: str,
    exp_ret: int | None = None,
    est_risk: int | None = None,
    confidence: int | None = None,
) -> bytes:
    out = _string(1, label)
    out += _int64_opt(2, exp_ret or 0, exp_ret is not None)
    out += _int64_opt(3, est_risk or 0, est_risk is not None)
    out += _int64_opt(4, confidence or 0, confidence is not None)
    return out


def decision_experience(
    *,
    decision_id: str,
    decided_at: int,
    agent: str,
    proposal_id: str | None = None,
    risk_decision_id: str | None = None,
    evidence: list[bytes] | None = None,
    alternatives: list[bytes] | None = None,
    verdict: int | None = None,
    outcome: int | None = None,
    rewards: list[str] | None = None,
    thesis: str | None = None,
    exp_ret: int | None = None,
    est_risk: int | None = None,
    confidence: int | None = None,
) -> bytes:
    out = _id(1, decision_id) + _ts(2, decided_at) + _string(3, agent)
    if proposal_id is not None:
        out += _id(4, proposal_id)
    if risk_decision_id is not None:
        out += _id(5, risk_decision_id)
    for item in evidence or []:
        out += _message(6, item)
    for item in alternatives or []:
        out += _message(7, item)
    out += _enum_opt(8, verdict or 0, verdict is not None)
    out += _enum_opt(9, outcome or 0, outcome is not None)
    for reference in rewards or []:
        out += _id(10, reference)
    if thesis is not None:
        out += _string(11, thesis)
    out += _int64_opt(12, exp_ret or 0, exp_ret is not None)
    out += _int64_opt(13, est_risk or 0, est_risk is not None)
    out += _int64_opt(14, confidence or 0, confidence is not None)
    return out


def intelligence_exchange(
    *,
    exchange_id: str,
    from_agent: str,
    to_agent: str,
    kind: int,
    subject: str | None,
    payload_reference: str,
    provenance: bytes,
    content_version: str | None = None,
    correlation: str | None = None,
) -> bytes:
    out = _id(1, exchange_id) + _string(2, from_agent) + _string(3, to_agent) + _enum(4, kind)
    if subject is not None:
        out += _string(5, subject)
    out += _string(6, payload_reference) + _message(7, provenance)
    if content_version is not None:
        out += _string(8, content_version)
    if correlation is not None:
        out += _id(9, correlation)
    return out


def thesis_record(
    *,
    thesis_id: str,
    instrument: str | None,
    thesis_type: int,
    statement: str,
    created_at: int,
    validity: int,
    evidence: list[str] | None = None,
    superseded_by: str | None = None,
) -> bytes:
    out = _string(1, thesis_id)
    if instrument is not None:
        out += _id(2, instrument)
    out += _enum(3, thesis_type) + _string(4, statement) + _ts(5, created_at) + _enum(6, validity)
    for reference in evidence or []:
        out += _string(7, reference)
    if superseded_by is not None:
        out += _string(8, superseded_by)
    return out


def signal_received(
    *,
    signal_id: str,
    source: str,
    kind: int,
    payload_reference: str,
    received_at: int,
    available_from: int,
    correlation: str | None = None,
) -> bytes:
    out = (
        _id(1, signal_id)
        + _string(2, source)
        + _enum(3, kind)
        + _string(4, payload_reference)
        + _ts(5, received_at)
        + _ts(6, available_from)
    )
    if correlation is not None:
        out += _id(7, correlation)
    return out


def correction(
    *,
    correction_id: str,
    kind: int,
    currency: int,
    minor: int,
    treatment: int | None,
    finalized_at: int,
    checkpoint: str | None = None,
    notes: str | None = None,
    external: bool | None = None,
) -> bytes:
    out = _id(1, correction_id) + _enum(2, kind) + _money(3, currency, minor)
    out += _enum_opt(4, treatment or 0, treatment is not None)
    out += _ts(5, finalized_at)
    if checkpoint is not None:
        out += _id(6, checkpoint)
    if notes is not None:
        out += _string(7, notes)
    out += _bool_opt(8, external or False, external is not None)
    return out


def session_event(
    *,
    market: int,
    state: int,
    session_date: int,
    at: int,
    venue: int | None = None,
    detail: str | None = None,
) -> bytes:
    out = _enum(1, market) + _enum(2, state) + _ts(3, session_date) + _ts(4, at)
    out += _enum_opt(5, venue or 0, venue is not None)
    if detail is not None:
        out += _string(6, detail)
    return out


def config_version(
    *,
    config_kind: int,
    config_hash: str,
    version: int | None,
    activated_at: int,
    activated_by: str,
    superseded: str | None = None,
    notes: str | None = None,
) -> bytes:
    out = _enum(1, config_kind) + _string(2, config_hash)
    out += _uint64_opt(3, version or 0, version is not None)
    out += _ts(4, activated_at) + _string(5, activated_by)
    if superseded is not None:
        out += _string(6, superseded)
    if notes is not None:
        out += _string(7, notes)
    return out


def conversion_record(
    *,
    src_currency: int,
    src_minor: int,
    dst_currency: int,
    dst_minor: int,
    rate_src: int,
    rate_dst: int,
    num: int,
    den: int,
    rounding: int,
    rate_source: str,
    rate_ts: int,
    available_from: int,
    source_override: int | None = None,
) -> bytes:
    out = _money(1, src_currency, src_minor) + _money(2, dst_currency, dst_minor)
    out += _rate(
        3, source_override if source_override is not None else rate_src, rate_dst, num, den
    )
    out += _enum(4, rounding) + _string(5, rate_source) + _ts(6, rate_ts) + _ts(7, available_from)
    return out


def conversion_event(record: bytes) -> bytes:
    return _message(1, record)


# ---------------------------------------------------------------------------
# Fixture table. Each entry: (name, envelope bytes, delivery class, payload
# type, expect_parse, expect_valid, reject_rule).
# ---------------------------------------------------------------------------

FIXTURES: list[tuple[str, bytes, int, int, bool, bool, str]] = []


def add(
    name: str,
    payload_bytes: bytes | None,
    delivery_class: int,
    payload_type: int,
    *,
    expect_valid: bool | None = None,
    reject_rule: str = "",
    expect_parse: bool = True,
    payload_type_wire: int | None = None,
    payload_field: int | None = None,
    emit_emitted_at: bool = True,
    **envelope_kwargs,
) -> None:
    if expect_valid is None:
        expect_valid = not reject_rule
    wire = envelope(
        envelope_kwargs.pop("message_id", f"msg-{name}"),
        delivery_class,
        payload_type_wire if payload_type_wire is not None else payload_type,
        envelope_kwargs.pop("emitted_at", T_TICK) if emit_emitted_at else None,
        payload_bytes,
        payload_field=payload_field,
        **envelope_kwargs,
    )
    FIXTURES.append(
        (name, wire, delivery_class, payload_type, expect_parse, expect_valid, reject_rule)
    )


def build_fixtures() -> None:
    # --- telemetry ---------------------------------------------------------
    tick_usd = market_tick(
        instrument="AAPL",
        market=MKT_US,
        exchange=NASDAQ,
        currency=USD,
        units=258790000,
        qty_units=300000000,
        event_time=T_TICK,
    )
    add("telemetry_tick_usd", tick_usd, CLS_TELEMETRY, PT_MARKET_TICK, sequence=7)

    tick_inr = market_tick(
        instrument="TCS",
        market=MKT_INDIA,
        exchange=NSE,
        currency=INR,
        units=3500250000,
        qty_units=None,
        event_time=T_TICK,
    )
    add("telemetry_tick_inr_zero_sequence", tick_inr, CLS_TELEMETRY, PT_MARKET_TICK, sequence=0)

    snapshot = market_snapshot(
        instrument="TCS",
        market=MKT_INDIA,
        exchange=NSE,
        currency=INR,
        bid=3500000000,
        ask=3500500000,
        last=3500250000,
        event_time=T_TICK,
    )
    add("telemetry_snapshot_inr", snapshot, CLS_TELEMETRY, PT_MARKET_SNAPSHOT, sequence=8)

    bar = bar_close(
        instrument="RELIANCE",
        market=MKT_INDIA,
        exchange=NSE,
        currency=INR,
        period=5,
        o=3500250000,
        h=3510100000,
        low=3498750000,
        c=3509900000,
        volume=1250000,
        open_time=T_BAR_OPEN,
        close_time=T_BAR_CLOSE,
    )
    add("telemetry_bar_close_inr", bar, CLS_TELEMETRY, PT_BAR_CLOSE, sequence=9)

    portfolio = portfolio_snapshot(
        as_of=T_US_OPEN,
        equity_currency=INR,
        equity_minor=100279500,
        cash=[(INR, 65000000), (USD, 500000)],
        positions=[
            position_line(
                instrument="AAPL",
                market=MKT_US,
                exchange=NASDAQ,
                qty=150000000,
                marked_currency=USD,
                marked_minor=3881850,
            )
        ],
        quality=QUAL_FRESH,
    )
    add("telemetry_portfolio_usd", portfolio, CLS_TELEMETRY, PT_PORTFOLIO_SNAPSHOT, sequence=10)

    add(
        "telemetry_engine_heartbeat_epoch_zero",
        engine_heartbeat(heartbeat(component="engine-core", state=STATE_RUNNING, as_of=0)),
        CLS_TELEMETRY,
        PT_ENGINE_HEARTBEAT,
        sequence=0,
        emitted_at=T_TICK,
    )

    add(
        "telemetry_intel_heartbeat",
        engine_heartbeat(
            heartbeat(
                component="intel-agent",
                state=STATE_DEGRADED,
                as_of=T_TICK,
                detail="news feed lagging",
            )
        ),
        CLS_TELEMETRY,
        PT_INTEL_HEARTBEAT,
        sequence=11,
    )

    # --- critical ----------------------------------------------------------
    proposal_buy = trade_proposal(
        proposal_id="prop-2026-12-28-0001",
        decision_id="dec-2026-12-28-0001",
        agent="us-agent",
        market=MKT_US,
        exchange=NASDAQ,
        instrument="AAPL",
        action=ACT_BUY,
        qty=100000000,
        price_currency=USD,
        price_units=258790000,
        decision_time=T_US_OPEN,
        expires_at=T_US_OPEN + 60_000_000_000,
        evidence=["thesis-aapl-2026-48", "intel-finding-8841"],
        thesis="thesis-aapl-2026-48",
        exp_ret_bps=120,
        est_risk_bps=250,
        confidence=720000,
    )
    add(
        "critical_proposal_usd_buy",
        proposal_buy,
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=100,
        correlation="corr-2026-12-28-0001",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN + 300_000_000_000,
    )

    proposal_hold = trade_proposal(
        proposal_id="prop-2026-12-28-0002",
        decision_id="dec-2026-12-28-0002",
        agent="india-agent",
        market=MKT_INDIA,
        exchange=NSE,
        instrument="TCS",
        action=ACT_HOLD,
        qty=None,
        price_currency=None,
        price_units=None,
        decision_time=T_TICK2,
        expires_at=T_TICK2 + 60_000_000_000,
        evidence=[],
        thesis=None,
        exp_ret_bps=None,
        est_risk_bps=None,
        confidence=640000,
    )
    add(
        "critical_proposal_inr_hold",
        proposal_hold,
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=101,
        correlation="corr-2026-12-28-0002",
        emitted_at=T_TICK2,
        expires_at=T_TICK2 + 300_000_000_000,
    )

    add(
        "critical_proposal_ack",
        proposal_ack(
            proposal_id="prop-2026-12-28-0002",
            status=ACK_REJ_EXPIRED,
            received_at=T_TICK2,
            acked_by="risk-gateway",
            detail="expired before intake",
            decision_id="dec-2026-12-28-0002",
        ),
        CLS_CRITICAL,
        PT_PROPOSAL_ACK,
        sequence=102,
        correlation="corr-2026-12-28-0002",
        emitted_at=T_TICK2,
        expires_at=T_TICK2 + 300_000_000_000,
    )

    add(
        "critical_risk_decision_approved",
        risk_decision(
            decision_id="riskd-0001",
            proposal_id="prop-2026-12-28-0001",
            verdict=VERDICT_APPROVED,
            reasons=[],
            decision_time=T_US_OPEN,
            version=7,
            config_hash="riskconfig-v7-a1b2c3",
        ),
        CLS_CRITICAL,
        PT_RISK_DECISION,
        sequence=103,
        correlation="corr-2026-12-28-0001",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN + 300_000_000_000,
    )

    add(
        "critical_risk_decision_rejected",
        risk_decision(
            decision_id="riskd-0002",
            proposal_id="prop-2026-12-28-0003",
            verdict=VERDICT_REJECTED,
            reasons=["POSITION_CAP_EXCEEDED", "SECTOR_CONCENTRATION"],
            decision_time=T_US_OPEN,
            config_hash="riskconfig-v7-a1b2c3",
        ),
        CLS_CRITICAL,
        PT_RISK_DECISION,
        sequence=104,
        correlation="corr-2026-12-28-0003",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN + 300_000_000_000,
    )

    add(
        "critical_control_command",
        control_command(
            command_id="ctrl-0001",
            action=CTRL_HALT,
            issued_at=T_GLOBAL,
            expires_at=T_GLOBAL + 600_000_000_000,
            issued_by="watchdog",
            rationale="daily drawdown halt",
        ),
        CLS_CRITICAL,
        PT_CONTROL_COMMAND,
        sequence=105,
        correlation="corr-ctrl-0001",
        emitted_at=T_GLOBAL,
        expires_at=T_GLOBAL + 600_000_000_000,
    )

    add(
        "critical_control_ack",
        control_ack(
            command_id="ctrl-0001",
            status=CTRL_ACK_APPLIED,
            completed_at=T_GLOBAL + 5_000_000_000,
            acked_by="engine-core",
            detail="trading halted",
        ),
        CLS_CRITICAL,
        PT_CONTROL_ACK,
        sequence=106,
        correlation="corr-ctrl-0001",
        emitted_at=T_GLOBAL,
        expires_at=T_GLOBAL + 600_000_000_000,
    )

    # --- durable -----------------------------------------------------------
    add(
        "durable_market_data_tick",
        market_data_event_tick(
            market_tick(
                instrument="TCS",
                market=MKT_INDIA,
                exchange=NSE,
                currency=INR,
                units=3500250000,
                qty_units=150000000,
                event_time=T_TICK,
            ),
            instrument="TCS",
            market=MKT_INDIA,
            exchange=NSE,
            event_time=T_TICK,
            received_time=T_TICK + 3_000_000,
            quality=QUAL_FRESH,
        ),
        CLS_DURABLE,
        PT_MARKET_DATA_EVENT,
        sequence=1000,
        emitted_at=T_TICK,
    )

    add(
        "durable_market_data_bar",
        market_data_event_bar(
            bar_close(
                instrument="RELIANCE",
                market=MKT_INDIA,
                exchange=NSE,
                currency=INR,
                period=6,
                o=3500250000,
                h=3510100000,
                low=3498750000,
                c=3509900000,
                volume=1250000,
                open_time=T_BAR_OPEN,
                close_time=T_BAR_CLOSE,
            ),
            instrument="RELIANCE",
            market=MKT_INDIA,
            exchange=NSE,
            event_time=T_BAR_CLOSE,
            received_time=T_BAR_CLOSE + 4_000_000,
            quality=QUAL_STALE,
        ),
        CLS_DURABLE,
        PT_MARKET_DATA_EVENT,
        sequence=1001,
        emitted_at=T_BAR_CLOSE,
    )

    add(
        "durable_order_intent_limit_usd",
        order_intent(
            intent_id="intent-0001",
            order_id="ord-0001",
            market=MKT_US,
            exchange=NASDAQ,
            instrument="AAPL",
            side=SIDE_BUY,
            order_type=OT_LIMIT,
            qty=100000000,
            limit_currency=USD,
            limit_units=258790000,
            tif=TIF_IOC,
            created_at=T_US_OPEN,
            proposal_id="prop-2026-12-28-0001",
        ),
        CLS_DURABLE,
        PT_ORDER_INTENT,
        sequence=1002,
        emitted_at=T_US_OPEN,
    )

    add(
        "durable_order_intent_market_inr",
        order_intent(
            intent_id="intent-0002",
            order_id="ord-0002",
            market=MKT_INDIA,
            exchange=NSE,
            instrument="TCS",
            side=SIDE_SELL,
            order_type=OT_MARKET,
            qty=50000000,
            limit_currency=None,
            limit_units=None,
            tif=TIF_DAY,
            created_at=T_TICK2,
        ),
        CLS_DURABLE,
        PT_ORDER_INTENT,
        sequence=1003,
        emitted_at=T_TICK2,
    )

    add(
        "durable_order_update_partial",
        order_update(
            order_id="ord-0001",
            state=EXEC_PARTIAL,
            update_time=T_US_OPEN + 1_000_000_000,
            market=MKT_US,
            exchange=NASDAQ,
            instrument="AAPL",
            intent_id="intent-0001",
            broker_order_id="BRK-88410",
            cumulative=40000000,
            leaves=60000000,
        ),
        CLS_DURABLE,
        PT_ORDER_UPDATE,
        sequence=1004,
        emitted_at=T_US_OPEN + 1_000_000_000,
    )

    add(
        "durable_order_update_unknown",
        order_update(
            order_id="ord-0002",
            state=EXEC_UNKNOWN,
            update_time=T_TICK2 + 2_000_000_000,
            market=MKT_INDIA,
            exchange=NSE,
            instrument="TCS",
            intent_id="intent-0002",
            broker_order_id="BRK-88411",
            reason="submission timed out; state unknown",
        ),
        CLS_DURABLE,
        PT_ORDER_UPDATE,
        sequence=1005,
        emitted_at=T_TICK2 + 2_000_000_000,
    )

    add(
        "durable_fill_inr",
        fill_event(
            fill_id="fill-0001",
            order_id="ord-0002",
            market=MKT_INDIA,
            exchange=NSE,
            instrument="TCS",
            side=SIDE_SELL,
            qty=50000000,
            currency=INR,
            units=3501000000,
            fill_time=T_TICK2 + 3_000_000_000,
            fees=[(FEE_BROKERAGE, INR, 1050), (FEE_TAX, INR, 6300)],
            intent_id="intent-0002",
        ),
        CLS_DURABLE,
        PT_FILL_EVENT,
        sequence=1006,
        emitted_at=T_TICK2 + 3_000_000_000,
    )

    add(
        "durable_fill_usd",
        fill_event(
            fill_id="fill-0002",
            order_id="ord-0001",
            market=MKT_US,
            exchange=NASDAQ,
            instrument="AAPL",
            side=SIDE_BUY,
            qty=100000000,
            currency=USD,
            units=258790000,
            fill_time=T_US_OPEN + 4_000_000_000,
            fees=[(FEE_BROKERAGE, USD, 100)],
            intent_id="intent-0001",
        ),
        CLS_DURABLE,
        PT_FILL_EVENT,
        sequence=1007,
        emitted_at=T_US_OPEN + 4_000_000_000,
    )

    add(
        "durable_position_transition",
        position_transition(
            instrument="TCS",
            market=MKT_INDIA,
            exchange=NSE,
            from_qty=200000000,
            to_qty=150000000,
            cause=CAUSE_TRADE,
            at=T_TICK2 + 3_000_000_000,
            reference="fill-0001",
        ),
        CLS_DURABLE,
        PT_POSITION_TRANSITION,
        sequence=1008,
        emitted_at=T_TICK2 + 3_000_000_000,
    )

    add(
        "durable_corporate_action_split",
        corporate_action(
            instrument="RELIANCE",
            market=MKT_INDIA,
            exchange=NSE,
            action=CA_SPLIT,
            effective_at=T_GLOBAL2,
            ratio_num=2,
            ratio_den=1,
            record_date=T_GLOBAL2,
        ),
        CLS_DURABLE,
        PT_CORPORATE_ACTION,
        sequence=1009,
        emitted_at=T_GLOBAL2,
    )

    add(
        "durable_corporate_action_dividend_usd",
        corporate_action(
            instrument="AAPL",
            market=MKT_US,
            exchange=NASDAQ,
            action=CA_DIVIDEND,
            effective_at=T_GLOBAL2,
            cash_currency=USD,
            cash_minor=25,
        ),
        CLS_DURABLE,
        PT_CORPORATE_ACTION,
        sequence=1010,
        emitted_at=T_GLOBAL2,
    )

    add(
        "durable_settlement_inr",
        settlement_state(
            instrument="TCS",
            market=MKT_INDIA,
            exchange=NSE,
            cycle=CYCLE_T1,
            settled=50000000,
            pending=0,
            settlement_date=T_GLOBAL2,
            cash_currency=INR,
            cash_minor=3501000000,
        ),
        CLS_DURABLE,
        PT_SETTLEMENT_STATE,
        sequence=1011,
        emitted_at=T_GLOBAL2,
    )

    add(
        "durable_fx_mark_accounting",
        fx_mark(
            source=USD,
            target=INR,
            num=665,
            den=8,
            plane=PLANE_ACC,
            mark_time=T_GLOBAL,
            available_from=T_GLOBAL + 1_000_000_000,
            rate_source="pinned-daily-usdinr",
        ),
        CLS_DURABLE,
        PT_FX_MARK,
        sequence=1012,
        emitted_at=T_GLOBAL,
    )

    add(
        "durable_fx_mark_risk",
        fx_mark(
            source=INR,
            target=USD,
            num=1,
            den=83,
            plane=PLANE_RISK,
            mark_time=T_TICK,
            available_from=T_TICK,
            rate_source="risk-fx-intraday",
        ),
        CLS_DURABLE,
        PT_FX_MARK,
        sequence=1013,
        emitted_at=T_TICK,
    )

    # Equity checkpoint mirroring the REWARD_DESIGN worked example (T+2 global
    # daily): equity 100279500 paise, correction +12000 paise excluded.
    add(
        "durable_checkpoint_global_daily",
        equity_checkpoint(
            checkpoint_id="ckpt-gd-2026-12-30",
            level=CKPT_GLOBAL_DAILY,
            as_of=T_GLOBAL,
            equity_minor=100279500,
            corrections=12000,
            previous_minor=100030000,
            reward_hash="rewardconfig-v3-ff00aa",
        ),
        CLS_DURABLE,
        PT_EQUITY_CHECKPOINT,
        sequence=1014,
        emitted_at=T_GLOBAL,
    )

    add(
        "durable_checkpoint_market_close",
        equity_checkpoint(
            checkpoint_id="ckpt-in-2026-12-28",
            level=CKPT_MARKET_CLOSE,
            as_of=T_CLOSE_INDIA,
            equity_minor=100100000,
            market=MKT_INDIA,
            previous_minor=100000000,
        ),
        CLS_DURABLE,
        PT_EQUITY_CHECKPOINT,
        sequence=1015,
        emitted_at=T_CLOSE_INDIA,
    )

    add(
        "durable_reward_event",
        reward_event(
            reward_id="reward-0001",
            checkpoint_id="ckpt-gd-2026-12-30",
            config_hash="rewardconfig-v3-ff00aa",
            financial=10000000,
            drawdown=-5000000,
            exposure=-2000000,
            violation=0,
            risk_eff=1250000,
            inputs=["fill-0002", "fxmark-0001"],
            episode="episode-2026-12",
        ),
        CLS_DURABLE,
        PT_REWARD_EVENT,
        sequence=1016,
        emitted_at=T_GLOBAL,
    )

    add(
        "durable_risk_violation",
        (
            _id(1, "viol-0001")
            + _string(2, "MAX_SINGLE_ORDER_NOTIONAL")
            + _enum(3, SEV_HARD)
            + _ts(4, T_US_OPEN)
            + _id(5, "prop-2026-12-28-0001")
            + _string(6, "notional 2,587,900 USD exceeds single-order cap")
            + _enum(7, ACT_BUY)
        ),
        CLS_DURABLE,
        PT_RISK_VIOLATION,
        sequence=1017,
        emitted_at=T_US_OPEN,
    )

    add(
        "durable_decision_experience",
        decision_experience(
            decision_id="dec-2026-12-28-0001",
            decided_at=T_US_OPEN,
            agent="us-agent",
            proposal_id="prop-2026-12-28-0001",
            risk_decision_id="riskd-0001",
            evidence=[
                evidence_item(
                    reference="news-item-5521",
                    source="news-ingest",
                    published=T_OPEN - 600_000_000_000,
                    available=T_OPEN - 590_000_000_000,
                    expires=T_US_OPEN + 3_600_000_000_000,
                    confidence=780000,
                )
            ],
            alternatives=[
                alternative(label="stay-flat", exp_ret=0, est_risk=0, confidence=1000000)
            ],
            verdict=VERDICT_APPROVED,
            outcome=OUTCOME_POSITIVE,
            rewards=["reward-0001"],
            thesis="thesis-aapl-2026-48",
            exp_ret=120,
            est_risk=250,
            confidence=720000,
        ),
        CLS_DURABLE,
        PT_DECISION_EXPERIENCE,
        sequence=1018,
        emitted_at=T_US_OPEN,
    )

    add(
        "durable_intelligence_exchange",
        intelligence_exchange(
            exchange_id="intel-0001",
            from_agent="us-agent",
            to_agent="india-agent",
            kind=INTEL_FINDING,
            subject="IT spend momentum in US mega-caps",
            payload_reference="artifact-intel-0001",
            provenance=evidence_item(
                reference="news-item-5521",
                source="news-ingest",
                published=T_OPEN - 600_000_000_000,
                available=T_OPEN - 590_000_000_000,
                expires=T_GLOBAL2,
                confidence=780000,
            ),
            content_version="v1",
            correlation="corr-2026-12-28-0001",
        ),
        CLS_DURABLE,
        PT_INTELLIGENCE_EXCHANGE,
        sequence=1019,
        emitted_at=T_OPEN,
    )

    add(
        "durable_thesis_record",
        thesis_record(
            thesis_id="thesis-aapl-2026-48",
            instrument="AAPL",
            thesis_type=THESIS_ENTRY,
            statement="US mega-cap IT spend momentum supports a 2-3 week long bias in AAPL.",
            created_at=T_OPEN,
            validity=THESIS_ACTIVE,
            evidence=["news-item-5521", "intel-finding-8841"],
        ),
        CLS_DURABLE,
        PT_THESIS_RECORD,
        sequence=1020,
        emitted_at=T_OPEN,
    )

    add(
        "durable_signal_received",
        signal_received(
            signal_id="signal-0001",
            source="us-agent",
            kind=SIGNAL_NEWS,
            payload_reference="artifact-intel-0001",
            received_at=T_OPEN,
            available_from=T_OPEN + 1_000_000_000,
            correlation="corr-2026-12-28-0001",
        ),
        CLS_DURABLE,
        PT_SIGNAL_RECEIVED,
        sequence=1021,
        emitted_at=T_OPEN,
    )

    # REWARD_DESIGN worked example: broker refunds 120 INR of mis-billed fees,
    # excluded from reward (non-reward correction, external origin).
    add(
        "durable_correction_excluded",
        correction(
            correction_id="corr-ev-0001",
            kind=CORR_FEE_MIS_BILL,
            currency=INR,
            minor=12000,
            treatment=TREAT_EXCLUDED,
            finalized_at=T_GLOBAL - 1_000_000_000,
            checkpoint="ckpt-gd-2026-12-30",
            notes="fee refund, mis-billed",
            external=True,
        ),
        CLS_DURABLE,
        PT_CORRECTION,
        sequence=1022,
        emitted_at=T_GLOBAL,
    )

    add(
        "durable_session_event",
        session_event(market=MKT_INDIA, state=SESS_OPEN, session_date=T_OPEN, at=T_OPEN, venue=NSE),
        CLS_DURABLE,
        PT_SESSION_EVENT,
        sequence=1023,
        emitted_at=T_OPEN,
    )

    add(
        "durable_config_version",
        config_version(
            config_kind=CONFIG_RISK,
            config_hash="riskconfig-v7-a1b2c3",
            version=7,
            activated_at=T_OPEN,
            activated_by="owner",
            superseded="riskconfig-v6-000011",
        ),
        CLS_DURABLE,
        PT_CONFIG_VERSION,
        sequence=1024,
        emitted_at=T_OPEN,
    )

    # P02-parity conversion record: 100.01 USD -> 8313.33 INR at 665/8,
    # nearest-ties-even (8313.33125 -> 8313.33; paise = 831333).
    add(
        "durable_conversion_usd_inr",
        conversion_event(
            conversion_record(
                src_currency=USD,
                src_minor=10001000,
                dst_currency=INR,
                dst_minor=831333,
                rate_src=USD,
                rate_dst=INR,
                num=665,
                den=8,
                rounding=ROUND_TIES_EVEN,
                rate_source="pinned-daily-usdinr",
                rate_ts=T_GLOBAL,
                available_from=T_GLOBAL + 1_000_000_000,
            )
        ),
        CLS_DURABLE,
        PT_CURRENCY_CONVERSION,
        sequence=1025,
        emitted_at=T_GLOBAL,
    )

    # Signed monetary boundaries on an INR checkpoint (INT64 extremes pass
    # through byte-exactly).
    add(
        "boundary_money_extremes",
        equity_checkpoint(
            checkpoint_id="ckpt-extreme",
            level=CKPT_EPISODE,
            as_of=T_GLOBAL2,
            equity_minor=(1 << 63) - 1,
            deposits=0,
            withdrawals=0,
            corrections=-(1 << 63),
            previous_minor=-(1 << 63),
        ),
        CLS_DURABLE,
        PT_EQUITY_CHECKPOINT,
        sequence=1026,
        emitted_at=T_GLOBAL2,
    )

    # --- negative fixtures (parse ok, validation must fail) ----------------
    add(
        "neg_unknown_schema_version",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        schema_version=2,
        reject_rule="envelope.schema_version",
    )
    add(
        "neg_zero_schema_version",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        schema_version=None,
        reject_rule="envelope.schema_version",
    )
    add(
        "neg_missing_payload",
        None,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        reject_rule="envelope.payload_required",
    )
    add(
        "neg_payload_type_mismatch",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_SNAPSHOT,
        sequence=1,
        payload_type_wire=PT_MARKET_SNAPSHOT,
        payload_field=16,
        reject_rule="envelope.payload_type_mismatch",
    )
    add(
        "neg_delivery_class_mismatch",
        proposal_buy,
        CLS_TELEMETRY,
        PT_TRADE_PROPOSAL,
        sequence=1,
        reject_rule="envelope.delivery_class_mismatch",
    )
    add(
        "neg_unknown_payload_type",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        reject_rule="envelope.payload_type",
        payload_type_wire=99,
        payload_field=16,
    )
    add(
        "neg_missing_emitted_at",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        emit_emitted_at=False,
        reject_rule="envelope.emitted_at",
    )
    add(
        "neg_telemetry_with_correlation",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        correlation="corr-should-not-be-here",
        reject_rule="envelope.correlation_forbidden",
    )
    add(
        "neg_telemetry_with_expiry",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        expires_at=T_TICK + 60_000_000_000,
        reject_rule="envelope.expires_forbidden",
    )
    add(
        "neg_critical_missing_sequence",
        proposal_buy,
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        correlation="corr-x",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN + 300_000_000_000,
        reject_rule="envelope.sequence_required",
    )
    add(
        "neg_critical_missing_expiry",
        proposal_buy,
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=1,
        correlation="corr-x",
        emitted_at=T_US_OPEN,
        reject_rule="envelope.expires_required",
    )
    add(
        "neg_expiry_before_emitted",
        proposal_buy,
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=1,
        correlation="corr-x",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN - 1,
        reject_rule="envelope.expires_before_emitted",
    )
    add(
        "neg_bad_message_id",
        tick_usd,
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=1,
        message_id="msg id!",
        reject_rule="envelope.message_id",
    )

    add(
        "neg_risk_decision_missing_verdict",
        risk_decision(
            decision_id="riskd-0009",
            proposal_id="prop-0009",
            verdict=None,
            reasons=[],
            decision_time=T_US_OPEN,
            version=7,
        ),
        CLS_CRITICAL,
        PT_RISK_DECISION,
        sequence=2001,
        correlation="corr-0009",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN + 300_000_000_000,
        reject_rule="riskdecision.verdict",
    )

    add(
        "neg_proposal_buy_missing_quantity",
        trade_proposal(
            proposal_id="prop-0010",
            decision_id="dec-0010",
            agent="us-agent",
            market=MKT_US,
            exchange=NASDAQ,
            instrument="AAPL",
            action=ACT_BUY,
            qty=None,
            price_currency=USD,
            price_units=258790000,
            decision_time=T_US_OPEN,
            expires_at=T_US_OPEN + 60_000_000_000,
            evidence=[],
            thesis=None,
            exp_ret_bps=None,
            est_risk_bps=None,
            confidence=None,
        ),
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=2002,
        correlation="corr-0010",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN + 300_000_000_000,
        reject_rule="tradeproposal.quantity_required",
    )

    add(
        "neg_proposal_hold_with_quantity",
        trade_proposal(
            proposal_id="prop-0011",
            decision_id="dec-0011",
            agent="india-agent",
            market=MKT_INDIA,
            exchange=NSE,
            instrument="TCS",
            action=ACT_HOLD,
            qty=100000000,
            price_currency=None,
            price_units=None,
            decision_time=T_TICK2,
            expires_at=T_TICK2 + 60_000_000_000,
            evidence=[],
            thesis=None,
            exp_ret_bps=None,
            est_risk_bps=None,
            confidence=None,
        ),
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=2003,
        correlation="corr-0011",
        emitted_at=T_TICK2,
        expires_at=T_TICK2 + 300_000_000_000,
        reject_rule="tradeproposal.quantity_forbidden",
    )

    add(
        "neg_proposal_expiry_before_decision",
        trade_proposal(
            proposal_id="prop-0012",
            decision_id="dec-0012",
            agent="india-agent",
            market=MKT_INDIA,
            exchange=NSE,
            instrument="TCS",
            action=ACT_SELL,
            qty=10000000,
            price_currency=INR,
            price_units=3500250000,
            decision_time=T_TICK2,
            expires_at=T_TICK2 - 1,
            evidence=[],
            thesis=None,
            exp_ret_bps=None,
            est_risk_bps=None,
            confidence=None,
        ),
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=2004,
        correlation="corr-0012",
        emitted_at=T_TICK2,
        expires_at=T_TICK2 + 300_000_000_000,
        reject_rule="tradeproposal.expiry_order",
    )

    add(
        "neg_price_negative",
        market_tick(
            instrument="AAPL",
            market=MKT_US,
            exchange=NASDAQ,
            currency=USD,
            units=-1,
            qty_units=None,
            event_time=T_TICK,
        ),
        CLS_TELEMETRY,
        PT_MARKET_TICK,
        sequence=2005,
        reject_rule="markettick.price",
    )

    add(
        "neg_fill_zero_quantity",
        fill_event(
            fill_id="fill-0009",
            order_id="ord-0009",
            market=MKT_INDIA,
            exchange=NSE,
            instrument="TCS",
            side=SIDE_BUY,
            qty=0,
            currency=INR,
            units=3500250000,
            fill_time=T_TICK2,
            fees=[],
        ),
        CLS_DURABLE,
        PT_FILL_EVENT,
        sequence=2006,
        reject_rule="fillevent.quantity",
    )

    add(
        "neg_fx_same_currency",
        fx_mark(
            source=USD,
            target=USD,
            num=1,
            den=1,
            plane=PLANE_RISK,
            mark_time=T_TICK,
            available_from=T_TICK,
            rate_source="fx-bad",
        ),
        CLS_DURABLE,
        PT_FX_MARK,
        sequence=2007,
        reject_rule="exchangerate.same_currency",
    )

    add(
        "neg_fx_unknown_currency",
        fx_mark(
            source=USD,
            target=INR,
            num=665,
            den=8,
            plane=PLANE_RISK,
            mark_time=T_TICK,
            available_from=T_TICK,
            rate_source="fx-bad",
            source_override=99,
        ),
        CLS_DURABLE,
        PT_FX_MARK,
        sequence=2008,
        reject_rule="exchangerate.currency",
    )

    add(
        "neg_fx_term_overflow",
        fx_mark(
            source=USD,
            target=INR,
            num=1 << 62,
            den=8,
            plane=PLANE_ACC,
            mark_time=T_TICK,
            available_from=T_TICK,
            rate_source="fx-bad",
        ),
        CLS_DURABLE,
        PT_FX_MARK,
        sequence=2009,
        reject_rule="exchangerate.term_bound",
    )

    add(
        "neg_order_update_unknown_enum",
        (
            _id(1, "ord-0042")
            + _enum_opt(2, 42, True)
            + _ts(3, T_TICK)
            + _venue(4, MKT_INDIA, NSE)
            + _id(5, "TCS")
        ),
        CLS_DURABLE,
        PT_ORDER_UPDATE,
        sequence=2010,
        reject_rule="orderupdate.execution_state",
    )

    add(
        "neg_portfolio_equity_not_inr",
        portfolio_snapshot(
            as_of=T_US_OPEN,
            equity_currency=USD,
            equity_minor=100279500,
            cash=[],
            positions=[],
            quality=QUAL_FRESH,
        ),
        CLS_TELEMETRY,
        PT_PORTFOLIO_SNAPSHOT,
        sequence=2011,
        reject_rule="portfoliosnapshot.equity_currency",
    )

    add(
        "neg_identifier_too_long",
        trade_proposal(
            proposal_id="p" * 65,
            decision_id="dec-0043",
            agent="us-agent",
            market=MKT_US,
            exchange=NASDAQ,
            instrument="AAPL",
            action=ACT_BUY,
            qty=100000000,
            price_currency=USD,
            price_units=258790000,
            decision_time=T_US_OPEN,
            expires_at=T_US_OPEN + 60_000_000_000,
            evidence=[],
            thesis=None,
            exp_ret_bps=None,
            est_risk_bps=None,
            confidence=None,
        ),
        CLS_CRITICAL,
        PT_TRADE_PROPOSAL,
        sequence=2012,
        correlation="corr-0043",
        emitted_at=T_US_OPEN,
        expires_at=T_US_OPEN + 300_000_000_000,
        reject_rule="tradeproposal.proposal_id",
    )

    add(
        "neg_checkpoint_market_missing",
        equity_checkpoint(
            checkpoint_id="ckpt-bad-1",
            level=CKPT_MARKET_CLOSE,
            as_of=T_CLOSE_INDIA,
            equity_minor=100100000,
            market=None,
        ),
        CLS_DURABLE,
        PT_EQUITY_CHECKPOINT,
        sequence=2013,
        reject_rule="equitycheckpoint.market_required",
    )

    add(
        "neg_correction_unspecified_treatment",
        correction(
            correction_id="corr-ev-0009",
            kind=CORR_FEE_MIS_BILL,
            currency=INR,
            minor=12000,
            treatment=None,
            finalized_at=T_GLOBAL,
        ),
        CLS_DURABLE,
        PT_CORRECTION,
        sequence=2014,
        reject_rule="correctionevent.reward_treatment",
    )

    add(
        "neg_intel_available_before_published",
        intelligence_exchange(
            exchange_id="intel-0009",
            from_agent="us-agent",
            to_agent="india-agent",
            kind=INTEL_FINDING,
            subject=None,
            payload_reference="artifact-0009",
            provenance=evidence_item(
                reference="news-item-9",
                source="news-ingest",
                published=T_OPEN,
                available=T_OPEN - 1,
            ),
        ),
        CLS_DURABLE,
        PT_INTELLIGENCE_EXCHANGE,
        sequence=2015,
        reject_rule="evidenceitem.time_order",
    )

    add(
        "neg_conversion_pair_mismatch",
        conversion_event(
            conversion_record(
                src_currency=INR,
                src_minor=10001000,
                dst_currency=INR,
                dst_minor=83133300,
                rate_src=USD,
                rate_dst=INR,
                num=665,
                den=8,
                rounding=ROUND_TIES_EVEN,
                rate_source="pinned-daily-usdinr",
                rate_ts=T_GLOBAL,
                available_from=T_GLOBAL,
            )
        ),
        CLS_DURABLE,
        PT_CURRENCY_CONVERSION,
        sequence=2016,
        reject_rule="conversionrecord.pair_mismatch",
    )

    add(
        "neg_reward_missing_checkpoint",
        reward_event(
            reward_id="reward-0009",
            checkpoint_id=None,
            config_hash="rewardconfig-v3-ff00aa",
            financial=10000000,
            checkpoint_present=False,
        ),
        CLS_DURABLE,
        PT_REWARD_EVENT,
        sequence=2017,
        reject_rule="rewardevent.checkpoint_id",
    )

    # --- negative fixtures that must fail to PARSE -------------------------
    truncated = envelope(
        "msg-trunc-tick", CLS_TELEMETRY, PT_MARKET_TICK, T_TICK, tick_usd, sequence=1
    )
    FIXTURES.append(
        ("neg_truncated_tick", truncated[:-3], CLS_TELEMETRY, PT_MARKET_TICK, False, False, "")
    )
    truncated_prop = envelope(
        "msg-trunc-prop", CLS_DURABLE, PT_TRADE_PROPOSAL, T_US_OPEN, proposal_buy, sequence=2018
    )
    FIXTURES.append(
        (
            "neg_truncated_proposal",
            truncated_prop[:-5],
            CLS_DURABLE,
            PT_TRADE_PROPOSAL,
            False,
            False,
            "",
        )
    )
    FIXTURES.append(
        (
            "neg_garbage_bytes",
            b"\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\x0a",
            CLS_DURABLE,
            PT_MARKET_DATA_EVENT,
            False,
            False,
            "",
        )
    )


def main() -> int:
    check_only = "--check" in sys.argv[1:]
    build_fixtures()
    GOLDENS_DIR.mkdir(parents=True, exist_ok=True)
    manifest_path = GOLDENS_DIR / "manifest.csv"

    lines = ["name,delivery_class,payload_type,expect_parse,expect_valid,reject_rule"]
    for name, _wire, cls, pt, parse_ok, valid, rule in FIXTURES:
        lines.append(f"{name},{cls},{pt},{1 if parse_ok else 0},{1 if valid else 0},{rule}")
    manifest = "\n".join(lines) + "\n"

    if check_only:
        failures = []
        for name, wire, _cls, _pt, _p, _v, _r in FIXTURES:
            path = GOLDENS_DIR / f"{name}.bin"
            if not path.exists() or path.read_bytes() != wire:
                failures.append(name)
        if not manifest_path.exists() or manifest_path.read_text() != manifest:
            failures.append("manifest.csv")
        if failures:
            print(f"GOLDEN DRIFT detected for: {', '.join(failures)}")
            return 1
        print(f"golden fixtures verified: {len(FIXTURES)} fixtures, deterministic")
        return 0

    for name, wire, _cls, _pt, _p, _v, _r in FIXTURES:
        (GOLDENS_DIR / f"{name}.bin").write_bytes(wire)
    manifest_path.write_text(manifest)
    print(f"wrote {len(FIXTURES)} golden fixtures to {GOLDENS_DIR}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
