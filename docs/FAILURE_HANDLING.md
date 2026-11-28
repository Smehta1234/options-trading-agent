# Failure Handling

> Behaviour under failure. Complements [ARCHITECTURE.md](ARCHITECTURE.md) §10. Safety
> is deterministic: AI outputs are advisory. Risk-reducing exits remain available where
> safely possible but always pass exit validation (below) — "validated exits" in the
> matrix means exactly that.

## Failure matrix

| Failure | Detection | New entries | Exits | Recovery |
|---|---|---|---|---|
| Stale market data | freshness check per instrument | blocked (affected instrument) | validated exits, conservative pricing | resume on fresh data |
| Python/intel crash | heartbeat gap | intel-dependent entries blocked; standalone C++ baselines continue only if explicitly configured + healthy | validated exits | resume on heartbeat |
| LLM failure / invalid output | schema/freshness validation | dependent strategies blocked | validated exits | retry/backoff; log failure |
| C++ engine crash | watchdog heartbeat loss | kill state trips — no orders possible | watchdog alerts; flatten is a manual runbook step in Phase 1 | restart → reconcile → resume |
| Broker disconnect | stream/socket health | blocked | validated exits attempted where the broker accepts; else reconcile/escalate | reconcile before exposure |
| Unknown order state | timeout without ack | affected instrument blocked | **no blind exit orders** — reconcile first | query broker, reconcile, log |
| Event journal failure | write/fsync error, sequence gaps | **blocked globally** (unauditable = untradeable) | validated exits; events not yet durably written may be lost | gap detection + broker reconciliation of intents/fills; block exposure until authoritative state is restored |
| Uncertain portfolio state | reconciliation mismatch | blocked globally | validated exits only where quantities are known; else reconcile/escalate | broker is source of truth |
| Exchange outage | session/heartbeat | blocked | attempted → escalation | per-outage runbook |

## Risk-reducing exit validation

Exits are risk-reducing actions, not an exemption from validation:

- An exit order must never create or increase exposure — checked against the best
  known position state before submission.
- Duplicate exit attempts are prevented by idempotency keys.
- Multi-leg exits are validated per leg; a partially-filled or partially-closed
  strategy is represented as what it actually is (residual exposure), never as flat.
- Exits price conservatively off last-known-good state; prices stale beyond limits
  block automatic exit pricing → reconcile or escalate.
- When position quantities or order states are unknown, or the broker is unreachable,
  the system reconciles or escalates instead of submitting blind orders.

## Journal durability boundary

The in-memory event buffer is **volatile** — it must never be assumed to survive a
crash. Events count as recorded only once durably written (fsync policy is
configuration). On journal failure or crash:

1. Sequence numbers expose missing events (gap detection).
2. Unresolved order intents are reconciled with the broker before anything else.
3. New exposure stays blocked until authoritative state (journal + broker) is
   re-established.
4. Events lost before their durable write are gone; the system re-derives what it can
   from the broker and records the incident. No claim is made that every buffered
   event is recoverable.

## Force-flat escalation (intraday, unconditional)

Entry cutoff → force-flat window: repeated exit attempts (limit → wider limit →
market order) with per-leg handling for multi-leg positions; duplicate attempts
prevented; success confirmed **only by reconciliation**; unresolved legs escalate to
the owner. Session timings come from config (exchange calendar), never hardcoded.

## Restart recovery

1. Load last durable checkpoint + replay journal (with gap detection).
2. Reconcile orders and positions with the broker (broker is source of truth).
3. Startup safety gates: new exposure stays blocked until reconciliation completes.
4. Kill state persists across restarts until explicitly cleared by the owner.

## Delivery and execution semantics

- Telemetry: lossy, at-most-once.
- Critical internal messaging: at-least-once with idempotency keys — duplicate
  application is safe.
- Journal: durable append + deterministic replay (bounded by the durability boundary
  above).
- External broker execution: **no exactly-once guarantee exists or is claimed** —
  timeouts are resolved by query → reconcile → decide, never blind retry.
