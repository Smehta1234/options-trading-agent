# Data Contracts

> Message schemas shared between C++ and Python. Owned by **P03** (Protobuf
> contracts + codegen). This document fixes the delivery-class taxonomy, the
> equity/multi-currency event inventory and the delivery-semantics rules so schema
> work has a stable target; concrete `.proto` definitions land with P03.
> Revised for the global-equities pivot (P01, 2026-12-27).

## Delivery classes

| Class | Transport | Guarantees | Examples |
|---|---|---|---|
| Telemetry | ZeroMQ PUB/SUB (from P47; in-process events before then) | at-most-once, lossy, sequence gaps tolerated | `MarketTick`, `MarketSnapshot`, `BarClose`, `PortfolioSnapshot`, `EngineHeartbeat`, `IntelHeartbeat` |
| Critical | acked request/response channel | **at-least-once with idempotent processing**: correlation ID + sequence + expiry + durable deduplication. An unacknowledged message is UNKNOWN, not "not delivered" — resolution is correlation query → reconcile → decide | `TradeProposal`, `ProposalAck`, `RiskDecision`, `ControlCommand`, `ControlAck` |
| Durable | append-only event journal (durably written events) | durable append + deterministic replay; sequence numbers detect gaps; **authoritative for committed internal events only** | events below |

## Durable event inventory (equity/multi-currency)

`MarketDataEvent` (ticks/bars/snapshots, quality flags, dual timestamps) ·
`OrderIntent`, `OrderUpdate`, `FillEvent`, `PositionTransition` ·
`CorporateActionEvent`, `SettlementStateEvent` · `FXMarkEvent` (accounting and risk
planes tagged) · `EquityCheckpoint` (4-level taxonomy tagged: periodic / market-close
/ global-daily / episode-terminal) · `RewardEvent`, `RiskViolationEvent` ·
`DecisionExperienceRecord` (full decision context: conditions, evidence references,
alternatives considered, expected return, estimated risk, confidence, proposal,
verdict, outcome, reward references) · `IntelligenceExchangeEvent` (findings, signals,
hypotheses, analyses — provenance-stamped, versioned, expiring) · `ThesisRecordEvent`
(position thesis + validity state) · `SignalReceivedEvent` · `CorrectionEvent`
(broker corrections, corporate-action adjustments; non-reward flag where external) ·
`SessionEvent` (both markets), `ConfigVersionEvent`.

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
- Full field-level schemas, compatibility rules and golden round-trip tests arrive
  with P03 and are registered here.
