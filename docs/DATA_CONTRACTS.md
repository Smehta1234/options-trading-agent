# Data Contracts

> Message schemas shared between C++ and Python. Implemented by **P03** (Protobuf
> contracts + codegen); this document registers the canonical schemas, the
> delivery-class taxonomy, the equity/multi-currency event inventory, the
> delivery-semantics rules and the validation rules.
> Revised for the global-equities pivot (P01, 2026-12-27); schemas registered by P03 (2026-12-30).

## Schema source of truth and code generation

- Canonical schemas live in `contracts/proto/agota/contracts/v1/*.proto`
  (package `agota.contracts.v1`). Generated code is never committed.
- C++ bindings: generated per build tree into `build/<preset>/generated/contracts/cpp`.
- Python bindings: generated into the preset-independent path
  `build/generated-python` (`scripts/gen_contracts.sh`), with typed `.pyi`
  stubs so strict mypy checks every consumer.
- Pinned versions: `protoc`/C++ runtime **protobuf v37.1** (fetched from the
  official repository in `contracts/CMakeLists.txt`) and Python runtime
  **protobuf==7.37.1** (`pyproject.toml`). The two pins MUST stay on the same
  release line — generated code validates the runtime version at import time.

## Delivery classes

| Class | Transport | Guarantees | Examples |
|---|---|---|---|
| Telemetry | ZeroMQ PUB/SUB (from P47; in-process events before then) | at-most-once, lossy, sequence gaps tolerated | `MarketTick`, `MarketSnapshot`, `BarClose`, `PortfolioSnapshot`, `EngineHeartbeat`, `IntelHeartbeat` |
| Critical | acked request/response channel | **at-least-once with idempotent processing**: correlation ID + sequence + expiry + durable deduplication. An unacknowledged message is UNKNOWN, not "not delivered" — resolution is correlation query → reconcile → decide | `TradeProposal`, `ProposalAck`, `RiskDecision`, `ControlCommand`, `ControlAck` |
| Durable | append-only event journal (durably written events) | durable append + deterministic replay; sequence numbers detect gaps; **authoritative for committed internal events only** | events below |

## Envelope (`Envelope`, V1 wire contract)

Every message travels wrapped in an `Envelope`:

| Field | Type | Meaning |
|---|---|---|
| `schema_version` | `uint32` | Must be exactly `1`. Absent (=0) and any unknown value are rejected — versions never default forward. |
| `message_id` | `string` | Unique emission identity; validated identifier (non-empty, ≤ 64 printable ASCII). |
| `delivery_class` | `DeliveryClass` | Telemetry / Critical / Durable; must match the payload's class. |
| `payload_type` | `PayloadType` | Explicit type enum; must match the set oneof payload case. |
| `emitted_at` | `Timestamp` | Emission time; mandatory for every delivery class. |
| `sequence` | `optional int64` | Producer-ordered sequence; required for every class. Zero is legitimate (presence is what matters). |
| `correlation_id` | `CorrelationId` | Mandatory for critical, optional for durable (derived messages), forbidden for telemetry. |
| `expires_at` | `Timestamp` | Mandatory for critical (must be strictly after `emitted_at`), forbidden for telemetry and durable. |
| `payload` | `oneof` (30 cases) | Exactly one payload message; fields 16–45. |

Metadata matrix (enforced at the contract boundary in both languages):

| Class | sequence | correlation_id | expires_at |
|---|---|---|---|
| Telemetry | required | forbidden | forbidden |
| Critical | required | required | required (strictly after `emitted_at`) |
| Durable | required | optional | forbidden |

### Versioning and compatibility policy

- **V1 is the only accepted version.** Unknown/absent/zero `schema_version`
  values are rejected at the contract boundary; they are never parsed as V1.
- **Field numbers are never reused or renumbered.** New fields append the next
  free number; envelope metadata slots 9–15 are reserved for growth.
- **Removed fields** (when a V2 is ever designed) will reserve both their
  numbers and names in the schema; no fields have been removed in V1.
- **Forward/backward compatibility:** protobuf's unknown-field mechanism means
  an older reader skips fields it does not know — but *unknown enum values and
  unknown schema versions are NOT accepted as valid*: the contract boundary
  rejects them explicitly. Adding an optional field or a new enum value is
  backward-compatible for readers; removing or renumbering a field is not.
- **Parsing ≠ validation.** Successful `ParseFromString`/`ParseFromArray` only
  proves wire integrity. Semantic validation is a separate, explicit step
  (`agota::contracts::validate_envelope` in C++ /
  `agota_contracts.validation.validate_envelope` in Python), and both
  implementations must agree (cross-language tests enforce parity).
- Protobuf provides **no** delivery guarantees, durable storage or
  exactly-once execution; those properties belong to the transports and journal
  (P05, P47). At-least-once, deduplication and UNKNOWN-state semantics are
  layered above, never claimed by the codec.

## Shared primitive financial types (`financial_types.proto`)

Preserve the P02 numerical representations exactly; no floats or doubles
anywhere in financial accounting values.

| Type | Representation | Boundary rules (rule ids) |
|---|---|---|
| `CurrencyCode` | enum: UNSPECIFIED=0, INR=1, USD=2 | known non-UNSPECIFIED everywhere (`money.currency`, `price.rule`, `exchangerate.currency`) |
| `Market` / `Exchange` | enums; NSE/BSE → India, NYSE/NASDAQ → US | pairing enforced (`marketvenue.*`) |
| `Money` | signed int64 `minor_units` + currency | currency required; sign free |
| `Price` | signed int64 `units` at 10⁻⁶ + currency | currency required; units ≥ 0 |
| `Quantity` | signed int64 `units` at 10⁻⁶ | units ≥ 0 |
| `Timestamp` | message{ `epoch_nanoseconds` int64 } — UTC epoch ns | message wrapper gives presence (epoch 0 ≠ absent) |
| `InstrumentId`, `OrderId`, `DecisionId`, `EventId`, `ProposalId`, `CorrelationId`, `FillId` | wrapper messages over opaque strings | non-empty, ≤ 64 bytes, all bytes 0x21–0x7E |
| `ExchangeRate` | positive integer rational `numerator`/`denominator` = target units per source unit | distinct valid currencies; terms ∈ (0, 10¹⁵] (P02 `kMaxRateTerm` parity) |
| `CurrencyConversionRecord` | source/converted `Money`, `ExchangeRate`, `RoundingMode`, `rate_source`, quote + availability timestamps | amounts must match the rate's direction; `available_from ≥ rate_timestamp`; rounding mode required |

`RoundingMode`: UNSPECIFIED / TOWARD_ZERO / FLOOR / CEILING / NEAREST_TIES_EVEN
(P02 parity); required (non-UNSPECIFIED) wherever a precision-losing operation
is recorded.

## Message inventory

Reusable nested messages (`Money`, `Price`, `Quantity`, `Timestamp`, identifier
wrappers, `MarketVenue`, `ExchangeRate`, `EvidenceItem`, `HeartbeatInfo`,
`FeeLine`, `PositionLine`, `AlternativeConsidered`) are shared rather than
duplicated. All messages below are registered; every type appears in the
committed golden fixtures.

### Telemetry class

| Message | Key fields | Notes |
|---|---|---|
| `MarketTick` | instrument, venue, `Price`, optional `last_quantity`, `event_time` | exchange-side time; envelope `emitted_at` is receipt |
| `MarketSnapshot` | instrument, venue, optional bid/ask/last, `event_time` | prices independent |
| `BarClose` | instrument, venue, `BarPeriod`, OHLC, volume, open/close time | `close_time > open_time` enforced |
| `PortfolioSnapshot` | `as_of`, consolidated INR equity, cash lines, positions, `DataQuality` | informational; durable accounting record is `EquityCheckpoint` |
| `EngineHeartbeat` / `IntelHeartbeat` | shared `HeartbeatInfo{component, ServiceState, as_of, detail}` | epoch-zero timestamps legitimate |

### Critical class

| Message | Key fields | Notes |
|---|---|---|
| `TradeProposal` | proposal/decision ids, agent, venue, instrument, `OrderAction` (BUY/SELL/HOLD/REDUCE/STAY_FLAT), optional quantity+price, decision/expiry times, evidence + thesis refs, expected-return/risk (bps), confidence (micro) | **A proposal is not an authorized order.** BUY/SELL/REDUCE require quantity+price; HOLD/STAY_FLAT forbid them; expiry strictly after decision |
| `ProposalAck` | proposal id, `AckStatus`, received time, acked-by, detail, decision id | explicit rejection reasons; UNSPECIFIED never acceptance |
| `RiskDecision` | risk-decision id, proposal id, verdict, reason codes, time, config version/hash | **missing or unknown verdict never implies approval** — only APPROVED/REJECTED validate; version or hash required |
| `ControlCommand` | command id, `ControlAction`, issued/expiry, issued-by, rationale | expiry strictly after issued |
| `ControlAck` | command id, `ControlAckStatus` (ACCEPTED ≠ APPLIED), completed, acked-by | explicit rejection statuses |

### Durable class (event journal)

| Message | Key fields | Notes |
|---|---|---|
| `MarketDataEvent` | kind (tick/bar/snapshot), dual timestamps (`event_time` ≤ `received_time`), quality, oneof nested detail | nested messages reused, not duplicated |
| `OrderIntent` | intent/order ids, venue, instrument, side, type, quantity, optional limit price, TIF, created time, proposal link | LIMIT requires price, MARKET forbids it; pre-submission record (P13 idempotency) |
| `OrderUpdate` | order id, `ExecutionState`, update time, venue, instrument, optional intent/broker ids, cumulative/leaves quantities, reason | **UNKNOWN is a legitimate preserved state** (reconcile, never reinterpret); no state machine here (P12) |
| `FillEvent` | fill/order ids, venue, instrument, side, quantity > 0, price > 0, time, repeated `FeeLine` (kind + explicit-currency amount), intent link | fees positive = costs; FX conversions journaled separately |
| `PositionTransition` | instrument, venue, from/to quantities, cause, time, reference | cause: trade/corporate-action/settlement/correction/transfer |
| `CorporateActionEvent` | instrument, venue, kind, effective time, split ratio (num/den ≠ 1:1), optional cash amount, record date, notes | ratio only for split-like kinds; cash only for dividends |
| `SettlementStateEvent` | instrument, venue, cycle (T+1/T+2), settled/pending quantities, settlement date, optional cash | India T+1, US T+1, legacy T+2 |
| `FXMarkEvent` | `ExchangeRate`, plane (ACCOUNTING/RISK), mark + availability times, rate source | A-33 planes; `available_from ≥ mark_time` |
| `EquityCheckpoint` | checkpoint id, level (periodic/market-close/global-daily/episode-terminal — A-34), `as_of`, INR equity, deposits/withdrawals (≥ 0), signed corrections, optional market, previous equity, reward-config hash | PERIODIC/MARKET_CLOSE require market; GLOBAL_DAILY/EPISODE_TERMINAL forbid it; deposits/withdrawals/corrections carried so economic P&L is distinguishable from bookkeeping flows |
| `RewardEvent` | reward id, **required checkpoint reference**, **required reward-config hash**, `financial_points_micro`, three penalty components (≤ 0), optional diagnostic risk-efficiency, input event references, episode | points are **signed int64 micro-points at 10⁻⁶ points** (e.g. +10.00 points = +10_000_000) — exact fixed-point, no floats, no finalized coefficients (P18 computes; this is the record shape) |
| `RiskViolationEvent` | violation id, policy, severity, detection time, optional proposal + blocked action | attempted violations only; the risk engine blocks regardless |
| `DecisionExperienceRecord` | decision id, time, agent, optional proposal/risk-decision refs, `EvidenceItem` provenance (publication/availability/expiry/confidence), alternatives considered, optional verdict/outcome, reward refs, thesis ref, metrics | supports decision-time-only consumption, audit and deterministic replay |
| `IntelligenceExchangeEvent` | exchange id, from/to agents, kind, subject, payload reference, **required `EvidenceItem` provenance**, content version, optional correlation | provenance-stamped, versioned, expiring |
| `ThesisRecordEvent` | thesis id, optional instrument, type, statement (≤ 4096), created, `ThesisValidity` state, evidence refs, superseded-by | position thesis + validity lifecycle |
| `SignalReceivedEvent` | signal id, source, kind, payload reference, received + availability times, optional correlation | `available_from ≥ received_at` |
| `CorrectionEvent` | correction id, kind, signed amount, **required `RewardTreatment`**, finalized time, optional checkpoint ref, external flag | A-34: the explicit treatment flag keeps corrections in exactly one reward view |
| `SessionEvent` | market, state, session date, transition time, optional venue | both markets |
| `ConfigVersionEvent` | config kind, **required config hash**, optional version, activation time, activated-by, superseded hash | records activation only; the agent can never write config (P06) |
| `CurrencyConversionEvent` | required `CurrencyConversionRecord` | the only journaled conversion form — implicit conversion is forbidden |

## Validation rules at the contract boundary

Implemented in both languages with identical rule identifiers
(`contracts/cpp/src/validation.cpp`, `agota_contracts/validation.py`); parity is
enforced by cross-language tests over the committed negative fixtures:

- Envelope: schema version, message id, class/payload enums, class↔payload
  consistency, metadata matrix, expiry ordering, identifier shapes.
- Primitives: currency presence, price/quantity non-negativity, rate direction
  and terms, conversion pair + time order, identifier shape (0x21–0x7E, ≤ 64).
- Critical semantics: verdict required and explicit; proposal quantity/price
  consistency; expiry ordering; ack/control status explicitness.
- Durable invariants: UNKNOWN preserved, fill positivity, fee sign, checkpoint
  currency/scoping, reward references + penalty sign, correction treatment,
  evidence/provenance time orders.

Portfolio-dependent and runtime trading checks (position limits, exposure,
session logic) belong to later parts (P07/P09/P12/P14), never to the contract
boundary.

## Rules

- Contracts are primitive-only (no dependency on C++ domain types) — keeps the
  contract layer and domain layer decoupled.
- Every message carries a schema version; unknown versions are rejected.
- **Delivery semantics are layered and must not be conflated:** lossy telemetry
  (at-most-once) ≠ acknowledged internal messaging (at-least-once, idempotent
  processing, durable dedup — an unacked message is UNKNOWN, never assumed
  undelivered) ≠ durable journal persistence ≠ **external broker delivery (no
  guarantee exists or is claimed — timeouts resolve via query → reconcile → decide,
  never blind retry)**.
- **Dual authority:** the event journal is authoritative for committed *internal*
  events; the external broker remains authoritative for broker-side orders and fills.
  The two are reconciled; neither is treated as authoritative for the other's domain.
  Exactly-once external execution is never claimed anywhere.
- **Multi-currency rule:** monetary fields carry an explicit currency code; no
  implicit conversion; conversions appear only as explicit, journaled conversion
  records with their rate source and timestamp.
- News/intelligence events carry publication timestamp and availability timestamp
  (when the system could first act on them) — decision-time-only consumption.
- ZeroMQ is transport only; durability lives in the event journal.

## Golden fixtures and cross-language testing

- Fixtures: `contracts/testing/goldens/` (74 committed envelopes +
  `manifest.csv`), authored by `contracts/testing/gen_goldens.py`, which
  hand-encodes the protobuf wire format with **no protobuf dependency** — the
  expected bytes are independent of both language runtimes.
- Coverage: 41 valid fixtures (INR and USD, all 30 payload types across all
  three delivery classes, INT64 monetary extremes, zero-valued presence), 30
  semantic negatives (each asserting one rule id), 3 parse failures
  (truncated/garbage).
- Determinism is checked in CI-capable mode (`gen_goldens.py --check`).
- Cross-language round trips (Python → C++ tool → Python and C++-authored →
  Python) run in `tests/py/test_cross_language.py` and the `integration-smoke`
  CI job; both languages must parse, validate and re-serialize each fixture
  byte-identically and agree on every rejection rule.

