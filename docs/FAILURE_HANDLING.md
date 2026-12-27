# Failure Handling

> Behaviour under failure. Complements [ARCHITECTURE.md](ARCHITECTURE.md) §10. Safety
> is deterministic: AI outputs are advisory. Risk-reducing exits remain available where
> safely possible but always pass exit validation (below) — "validated exits" in the
> matrix means exactly that. Revised for the global-equities pivot (P01, 2026-12-27).

## Delivery and execution semantics (read first)

- Telemetry: lossy, at-most-once.
- Critical internal messaging: **at-least-once** with idempotent processing and
  durable deduplication — duplicate application is safe; an unacknowledged message is
  **UNKNOWN**, never "not delivered"; resolution is correlation query → reconcile →
  decide.
- Journal: durable append + deterministic replay (bounded by the durability boundary
  below); authoritative for committed internal events.
- External broker delivery: **no guarantee exists or is claimed**. The broker is the
  authority for broker-side orders and fills; unknown order states always require
  reconciliation before further conflicting action; timeouts are never blind-retried.

## Failure matrix

| Failure | Detection | New entries | Exits | Recovery |
|---|---|---|---|---|
| Stale market data (either market) | freshness check per instrument | affected instrument blocked; **the other market continues only if authoritative consolidated portfolio state, valid FX valuations and shared risk dependencies (journal, capital reservation, risk-engine inputs) remain sufficiently valid — otherwise new exposure is blocked globally** (same condition as the market-outage row) | validated risk-reducing exits, conservative pricing | resume on fresh data |
| Stale risk-FX reference | staleness bound vs pinned source | **new USD exposure blocked** | validated exits; marks conservative + flagged | resume on fresh mark |
| Accounting-FX reference unavailable | missing pinned daily rate | conservative marks + flag; new currency exposure blocked | validated exits | resume when published; availability timestamp recorded |
| One market's feed outage | stream/socket health | that market's entries blocked; **the other market continues only if authoritative consolidated portfolio state, valid FX valuations and shared risk dependencies (journal, capital reservation, risk-engine inputs) remain sufficiently valid — otherwise new exposure is blocked globally**; cross-market signals depending on the stale side suspended | validated risk-reducing exits preserved where safely possible | per-outage runbook |
| Python/intel crash | heartbeat gap | intel-dependent entries blocked; standalone C++ baselines continue only if explicitly configured + healthy | validated exits | resume on heartbeat |
| LLM failure / invalid output | schema/freshness validation | dependent strategies blocked | validated exits | retry/backoff; log failure |
| C++ engine crash | watchdog heartbeat loss | kill state trips — no orders possible | watchdog alerts; flatten is a manual runbook step in Phase 1 | restart → reconcile → resume |
| Broker disconnect | stream/socket health | blocked | validated exits attempted where the broker accepts; else reconcile/escalate; broker-side resting stops are outside our control and documented as such | reconcile before exposure |
| Unknown order state | timeout without ack (UNKNOWN, not "not submitted") | affected instrument blocked | **no blind exit orders** — reconcile first | query broker by correlation ID, reconcile, log |
| Event journal failure | write/fsync error, sequence gaps | **blocked globally** (unauditable = untradeable) | validated exits; events not yet durably written may be lost | gap detection + broker reconciliation of intents/fills; block exposure until authoritative state is restored |
| Uncertain portfolio state | reconciliation mismatch | blocked globally | validated exits only where quantities are known; else reconcile/escalate | broker is source of truth for broker-side state |
| Corporate-action pending / unverified | calendar + verification state | affected instrument frozen | validated exits only with verified quantities | resume after verified adjustment (P10) |
| Stop gap-through (opens beyond stop) | fill/reconciliation review | position-level review; sizing already carries gap haircuts | escalate per overnight policy | record realized loss honestly; never report a stop as guaranteed |
| Exchange outage / holiday | session calendar + heartbeat | blocked | attempted → escalation | per-outage runbook |

## Risk-reducing exit validation

Exits are risk-reducing actions, not an exemption from validation:

- An exit order must never create or increase exposure — checked against the best
  known position state before submission.
- Duplicate exit attempts are prevented by idempotency keys.
- Exits price conservatively off last-known-good state; prices stale beyond limits
  block automatic exit pricing → reconcile or escalate.
- When position quantities or order states are unknown, or the broker is unreachable,
  the system reconciles or escalates instead of submitting blind orders.
- A position is reported flat **only after reconciliation confirms it** — unfilled or
  partial exits are residual exposure, never "flat".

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

## Overnight escalation (supersedes unconditional force-flat; A-32)

Entry cutoff per market → positions may carry overnight under the owner-approved
policy. When an exit is required (stop breach, drawdown halt, thesis invalidation) and
cannot fill: repeated validated attempts (limit → wider limit → market order) with
idempotency keys; success confirmed **only by reconciliation**; unresolved exits
escalate to the owner. The system never reports a position flat without
reconciliation. Session timings come from config (exchange calendars, both markets,
DST-aware), never hardcoded.

## Restart recovery

1. Load last durable checkpoint + replay journal (with gap detection).
2. Reconcile orders and positions with the broker (broker is source of truth for
   broker-side state).
3. Startup safety gates: new exposure stays blocked until reconciliation completes.
4. Kill state persists across restarts until explicitly cleared by the owner.
5. Overnight positions are re-marked with validated data before any new entry.
