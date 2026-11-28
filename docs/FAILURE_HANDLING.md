# Failure Handling

> Behaviour under failure. Complements [ARCHITECTURE.md](ARCHITECTURE.md) §10. Safety
> is deterministic: AI outputs are advisory; exits always remain permitted.

## Failure matrix

| Failure | Detection | New entries | Exits | Recovery |
|---|---|---|---|---|
| Stale market data | freshness check per instrument | blocked (affected instrument) | allowed | resume on fresh data |
| Python/intel crash | heartbeat gap | intel-dependent entries blocked; standalone C++ baselines continue only if explicitly configured + healthy | allowed | resume on heartbeat |
| LLM failure / invalid output | schema/freshness validation | dependent strategies blocked | allowed | retry/backoff; log failure |
| C++ engine crash | watchdog heartbeat loss | kill state trips — no orders possible | watchdog alerts; flatten is a manual runbook step in Phase 1 | restart → reconcile → resume |
| Broker disconnect | stream/socket health | blocked | attempted; on failure → escalation | reconcile before exposure |
| Unknown order state | timeout without ack | affected instrument blocked | conservative: assume open | query broker, reconcile, log |
| Event journal failure | write/fsync error | **blocked globally** (unauditable = untradeable) | allowed; buffered and flushed on restore | rebuild pending buffer |
| Uncertain portfolio state | reconciliation mismatch | blocked globally | allowed | broker is source of truth |
| Exchange outage | session/heartbeat | blocked | attempted → escalation | per-outage runbook |

## Force-flat escalation (intraday, unconditional)

Entry cutoff → force-flat window: repeated exit attempts (limit → wider limit →
market order) with per-leg handling for multi-leg positions; success confirmed **only
by reconciliation**; unresolved legs escalate to the owner. Session timings come from
config (exchange calendar), never hardcoded.

## Restart recovery

1. Load last durable checkpoint + replay journal.
2. Reconcile orders and positions with the broker (broker is source of truth).
3. Startup safety gates: new exposure stays blocked until reconciliation completes.
4. Kill state persists across restarts until explicitly cleared by the owner.

## Guarantees

- Critical order intents are journaled before external submission (future adapters).
- No exactly-once external execution is claimed; at-least-once with idempotency keys
  end-to-end.
- Safety-critical components never depend on probabilistic AI outputs for correctness.
