# Risk Policy

> Risk invariants and limits. **All numeric limits below are DRAFT defaults for
> simulation only — none are owner-approved.** Live values require explicit owner
> approval recorded in [DECISIONS.md](DECISIONS.md).

## Invariants (non-negotiable, enforced by the C++ risk engine)

1. Every order passes the risk engine; there is no second path to execution.
2. The risk engine is deterministic, default-deny, and independent of AI components;
   the agent cannot modify policies, limits or its own reward objective.
3. Fail closed: stale/missing market data, unknown order state, journal failure or
   uncertain portfolio state blocks new exposure. Risk-reducing exits remain available
   **where safely possible** and still pass independent exit validation: an exit must
   never create or increase exposure; when the required state is unavailable (unknown
   order states, uncertain quantities, stale prices, broker unreachable), the system
   reconciles or escalates instead of submitting blind orders.
4. Capital reservation is concurrency-safe; simultaneous proposals cannot overspend.
5. Order timeouts are never blind-retried: query → reconcile → decide.
6. Stop-loss fills are never assumed guaranteed; risk models account for gaps,
   illiquidity and execution failure.
7. Hard limits are independent of the reward function; attempted violations are
   rejected, recorded and penalized in points, but points can never buy exposure.
8. The kill switch (independent watchdog) blocks all new exposure persistently until
   explicitly cleared by the owner.
9. Intraday force-flat is unconditional in design; success is confirmed only by
   reconciliation — unfilled exits are never reported as liquidation, and duplicate
   exit attempts are prevented by idempotency.

## Instrument & strategy scope (DRAFT)

- Underlying: NIFTY index options (weekly expiry) — provisional, verify calendar.
- Strategy allowlist: defined-risk spreads only (initially one baseline strategy).
- No naked short options. No overnight positions. No expiry-day strategies in Phase 1.

## Capital deployment ladder (DRAFT — unapproved)

| Stage | Max deployed | Max open positions | Promotion requires |
|---|---|---|---|
| 0 sim/paper | 0 | — | M1–M7 complete, extended stable paper trading |
| 1 | 10% | 1 | clean paper record, no violations |
| 2 | 25% | 2 | demonstrated evidence at stage 1 |
| 3 | 40% | 3 | demonstrated evidence at stage 2 |
| cap | 60% | 4 | owner edits config manually |

**Promotion criteria (all required, none sufficient alone):** positive net expected
returns; sufficient statistical evidence; out-of-sample performance; drawdown and
tail-risk evaluation; market-regime coverage; execution quality; **explicit owner
approval**. Elapsed trading days alone never promote. All numeric thresholds (stage
sizes, day counts, drawdown bounds) remain unapproved drafts. Demotion and halts are
automatic on violation; the agent can never increase its own allocation.

## Loss limits (DRAFT — unapproved)

- Per trade: risk ≤ 1–2% of allocated capital (exact for defined-risk spreads).
- Daily loss halt: 2–3% → flatten + halt for the day. Weekly: 5% → halt for week.
- Violations: automatic demotion + kill state; promotion only via the ladder with
  owner approval.

## Margin (Phase 1: simulation-only approximation)

Phase 1 uses a **conservative, config-driven margin approximation** (SPAN-style
worst-case per position, plus a safety buffer). Its properties and limits:

- **Assumptions:** simplified worst-case margin per position/leg, static buffer,
  configured per instrument — not a SPAN reimplementation.
- **Conservative rejection behaviour:** when margin cannot be computed with available
  data, the risk engine declines the entry (fail closed) rather than guessing.
- **Limitations:** the approximation may over- or under-estimate actual broker
  margin. Over-estimation only shrinks simulated size; under-estimation is a
  simulation-accuracy risk only — **it cannot reach real money because LIVE is
  disabled in Phase 1.**
- **Validation:** calibrate against published SPAN/exchange examples and observed
  broker margins when available; treat divergence as a known-issue.
- **LIVE requires verified broker/exchange margin semantics** (broker margin API or
  official SPAN parameters) — a pre-LIVE gate, not a Phase 1 item. Broker margin API
  integration is deferred (see DECISIONS.md).

## Authority

Only the owner edits risk configuration. Changes are config-versioned and hashed;
the engine records the config version with every decision.
