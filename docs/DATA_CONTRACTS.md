# Data Contracts

> Message schemas shared between C++ and Python. Owned by **M1.T2.S2** (Protobuf
> contracts + codegen). This stub fixes the delivery-class taxonomy so schema work has
> a stable target; concrete `.proto` definitions land with that subtask.

## Delivery classes

| Class | Transport | Guarantees | Examples |
|---|---|---|---|
| Telemetry | ZeroMQ PUB/SUB (from M5; in-process events before then) | at-most-once, lossy, sequence gaps tolerated | `MarketTick`, `MarketSnapshot`, `BarClose`, `PortfolioSnapshot`, `EngineHeartbeat`, `IntelHeartbeat` |
| Critical | acked request/response channel | at-least-once + correlation ID + sequence + expiry + duplicate rejection | `TradeProposal`, `ProposalAck`, `RiskDecision`, `ControlCommand`, `ControlAck` |
| Durable | append-only event journal (durably written events) | durable append + deterministic replay; sequence numbers detect gaps | `OrderIntent`, `OrderUpdate`, `FillEvent`, `PositionTransition`, `EquityCheckpoint`, `RewardEvent`, `RiskViolationEvent`, `SignalReceivedEvent`, `SessionEvent`, `ConfigVersionEvent` |

## Rules

- Contracts are primitive-only (no dependency on C++ domain types) — keeps the
  contract layer and domain layer decoupled.
- Every message carries a schema version; unknown versions are rejected.
- Delivery semantics are layered and must not be conflated: lossy telemetry
  (at-most-once) ≠ acknowledged messaging (at-least-once with idempotent processing) ≠
  durable journal persistence ≠ external broker execution (no exactly-once guarantee —
  timeouts resolve via query → reconcile → decide).
- ZeroMQ is transport only; durability lives in the event journal.
- Full field-level schemas, compatibility rules and golden round-trip tests arrive
  with M1.T2.S2 and are registered here.
