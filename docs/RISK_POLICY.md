# Risk Policy

> Risk invariants and limits. **All numeric limits below are DRAFT defaults for
> simulation only — none are owner-approved.** Live values require explicit owner
> approval recorded in [DECISIONS.md](DECISIONS.md).

## Invariants (non-negotiable, enforced by the C++ risk engine)

1. Every order passes the risk engine; there is no second path to execution.
2. The risk engine is deterministic, default-deny, and independent of AI components;
   the agent cannot modify policies, limits or its own reward objective.
3. Fail closed: stale/missing market data, unknown order state, journal failure or
   uncertain portfolio state blocks new exposure. Risk-reducing exits always remain
   permitted.
4. Capital reservation is concurrency-safe; simultaneous proposals cannot overspend.
5. Order timeouts are never blind-retried: query → reconcile → decide.
6. Stop-loss fills are never assumed guaranteed; risk models account for gaps,
   illiquidity and execution failure.
7. Hard limits are independent of the reward function; attempted violations are
   rejected, recorded and penalized in points, but points can never buy exposure.
8. The kill switch (independent watchdog) blocks all new exposure persistently until
   explicitly cleared by the owner.
9. Intraday force-flat is unconditional in design; success is confirmed only by
   reconciliation — unfilled exits are never reported as liquidation.

## Instrument & strategy scope (DRAFT)

- Underlying: NIFTY index options (weekly expiry) — provisional, verify calendar.
- Strategy allowlist: defined-risk spreads only (initially one baseline strategy).
- No naked short options. No overnight positions. No expiry-day strategies in Phase 1.

## Capital deployment ladder (DRAFT — unapproved)

| Stage | Max deployed | Max open positions | Promotion requires |
|---|---|---|---|
| 0 sim/paper | 0 | — | M1–M7 complete, extended stable paper trading |
| 1 | 10% | 1 | 20 clean paper days, max DD < 3%, zero violations |
| 2 | 25% | 2 | 20 more clean days at stage 1 |
| 3 | 40% | 3 | 20 more clean days at stage 2 |
| cap | 60% | 4 | owner edits config manually |

## Loss limits (DRAFT — unapproved)

- Per trade: risk ≤ 1–2% of allocated capital (exact for defined-risk spreads).
- Daily loss halt: 2–3% → flatten + halt for the day. Weekly: 5% → halt for week.
- Violations: automatic demotion + kill state; promotion only via the ladder with
  owner approval.

## Margin (provisional approach)

Phase 1 uses a conservative, config-driven margin approximation (SPAN-style worst-case
per position) — deliberately pessimistic; short-leg margin is never under-estimated.
Broker margin API integration is deferred (see DECISIONS.md).

## Authority

Only the owner edits risk configuration. Changes are config-versioned and hashed;
the engine records the config version with every decision.
