# Risk Policy

> Risk invariants and limits. **All numeric limits below are DRAFT defaults for
> simulation only — none are owner-approved.** Live values require explicit owner
> approval recorded in [DECISIONS.md](DECISIONS.md). Revised for the global-equities
> pivot (P01, 2026-12-27).

## Invariants (non-negotiable, enforced by the C++ risk engine)

1. Every order passes the risk engine; there is no second path to execution.
2. The risk engine is deterministic, default-deny, and independent of AI components;
   agents cannot modify policies, limits or their own reward objective.
3. Fail closed: stale/missing market data, stale risk-FX marks, unknown order state,
   journal failure or uncertain portfolio state blocks new exposure. When one market's
   data is unavailable, the other market may continue **only if** authoritative
   consolidated portfolio state, FX valuations and shared risk dependencies remain
   sufficiently valid — otherwise new exposure is blocked globally. Risk-reducing
   exits remain available **where safely possible** and still pass independent exit
   validation: an exit must never create or increase exposure; when the required state
   is unavailable (unknown order states, uncertain quantities, stale prices, broker
   unreachable), the system reconciles or escalates instead of submitting blind orders.
4. Capital reservation is concurrency-safe; simultaneous proposals across both agents
   cannot overspend.
5. Order timeouts are never blind-retried: query → reconcile → decide. An
   unacknowledged order is UNKNOWN, not "not submitted" (A-35).
6. Stop-loss fills are never assumed guaranteed; risk models account for gaps
   (including overnight gap-through), illiquidity and execution failure.
7. Hard limits are independent of the reward function; attempted violations are
   rejected, recorded and penalized in points, but points can never buy exposure.
8. The kill switch (independent watchdog) blocks all new exposure persistently until
   explicitly cleared by the owner.
9. Overnight holding follows the **owner-approved overnight holding policy** (A-32,
   superseding unconditional intraday force-flat): per-position stop policy, portfolio
   drawdown halt, per-market entry cutoffs, and escalation when exits cannot fill.
   Unfilled exits are never reported as liquidation; duplicate exit attempts are
   prevented by idempotency.

## Instrument & strategy scope (DRAFT)

- Markets: India (NSE/BSE) and US (NYSE/NASDAQ) equities; **long-only, cash-funded** —
  no leverage, no derivatives, no short selling (A-31).
- Universe: owner-approved list to start (proposed 100–300 liquid names per market);
  point-in-time membership; delisted securities tracked for research.
- Intraday and multi-day holding are configurable capabilities per market in
  sim/paper (A-32); live eligibility is decided per market at S12 with verified costs
  and regulations.
- Single-instrument orders only (long-only cash equities; no multi-leg strategies).

## Exposure and funding (DRAFT — unapproved)

- Position size: ≤ 1–2% of allocated capital at planned max loss (per-trade risk).
- Consolidated exposure cap across both markets; per-market exposure caps.
- **Correlation/factor buckets:** cross-market positions in correlated buckets (e.g.,
  US semiconductors + Indian IT suppliers) count against shared bucket limits;
  bucket maps are owner-versioned configuration (the knowledge graph may propose,
  only the owner disposes).
- **Currency exposure caps** per currency; USD exposure additionally gated on fresh
  risk-FX marks (fail closed when stale, A-33).
- **Funding checks:** cash availability + US settled-cash rule (unsettled funds are
  not tradeable size; prevents good-faith-violation exposure) — replaces the
  options-era margin approximation entirely (A-31).
- Overnight positions carry a gap-risk haircut in exposure accounting (stop-loss
  orders do not cap overnight gaps).

## Capital deployment ladder (DRAFT — unapproved)

| Stage | Max deployed | Max open positions | Promotion requires |
|---|---|---|---|
| 0 sim/paper | 0 | — | S2–S11 complete, extended stable paper trading |
| 1 | 10% | 1 | clean paper record, no violations |
| 2 | 25% | 2 | demonstrated evidence at stage 1 |
| 3 | 40% | 3 | demonstrated evidence at stage 2 |
| cap | 60% | 4 | owner edits config manually |

**Promotion criteria (all required, none sufficient alone):** positive net expected
returns; sufficient statistical evidence; out-of-sample performance; drawdown and
tail-risk evaluation; market-regime coverage; execution quality; **explicit owner
approval**. Elapsed trading days alone never promote. All numeric thresholds remain
unapproved drafts. Demotion and halts are automatic on violation; agents can never
increase their own allocation.

## Loss limits (DRAFT — unapproved)

- Daily loss halt: 2–3% → block entries + halt for the day (exits stay available).
- Weekly loss halt: 5% → halt for the week.
- Portfolio drawdown halt: rolling peak-to-trough bound → entries blocked until
  owner review.
- Violations: automatic demotion + kill state; promotion only via the ladder with
  owner approval.

## Overnight holding policy (DRAFT — numerics unapproved)

- Per-position stop policy: broker-side stop orders where supported, engine-side
  validated exits otherwise; **stops are risk-reduction tools, never guarantees** —
  gap-through scenarios are modelled with haircuts and accepted worst cases.
- Entry cutoffs per market (config); no new entries after cutoff.
- Portfolio drawdown halt blocks entries; validated exits always remain available.
- Escalation when an exit cannot fill: repeated validated attempts → reconcile →
  escalate to owner; the position is never reported flat until reconciliation
  confirms it.
- Accounting corrections (corporate actions, broker corrections) freeze the affected
  instrument until verified (P10).

## Order-rate and compliance guards (DRAFT)

- Per-broker order-rate caps (regulatory alignment for India SEBI retail-algo rules at
  live stage; conservative defaults in sim/paper).
- Duplicate order prevention by idempotency keys; UNKNOWN order states always require
  reconciliation (A-35).
- Corporate-action-pending and settlement-pending positions are not tradeable.

## Authority

Only the owner edits risk configuration. Changes are config-versioned and hashed;
the engine records the config version with every decision.
