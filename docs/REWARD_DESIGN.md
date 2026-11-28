# Reward Design

> The agent's learning objective: maximize **cumulative risk-adjusted reward points**.
> Canonical implementation lives in C++ (`engine/reward`, M5.T3); Python recomputes
> offline from the journal for research (M5.T3.S4b) with golden-vector equivalence.

## Three categories (kept distinct)

1. **Financial reward** — canonical, from authoritative portfolio equity changes after
   costs. The only component active by default.
2. **Risk-efficiency score** — e.g. return vs planned max loss; reported, not part of
   the default objective.
3. **Task-quality scores** — entry/exit quality, prediction quality, news analysis
   quality. Weight = 0 until demonstrated to improve out-of-sample risk-adjusted
   returns (anti-Goodhart gate, decision A-09).

## Canonical financial reward (decision A-08; timing revised 2026-11-28)

Financial reward is **portfolio-scoped and checkpoint-based**. There is exactly one
source of financial reward: non-overlapping changes in authoritative marked-to-market
portfolio equity between deterministic checkpoints.

```
reward_t = scaling_factor * (E_t − E_{t−1} − deposits_t + withdrawals_t)
           / fixed_reference_capital
```

- **Checkpoints:** every deterministic decision interval (e.g. each bar close where the
  agent may act) plus a terminal session checkpoint. `E_t` is marked-to-market equity
  after all costs incurred up to `t`.
- **Every action participates through this accounting:** OPEN, HOLD_POSITION, CLOSE,
  REDUCE, ADJUST — and STAY_FLAT (a flat portfolio with no market-facing equity change
  yields zero financial reward by construction, not by special case).
- **Deposits/withdrawals** change equity without generating reward or penalty.
- **Costs** (brokerage, taxes, spread, slippage) are inside `E_t` — never subtracted
  again.
- **HOLD_POSITION keeps its true consequences:** an open position moves `E_t` between
  checkpoints, so holding earns or loses exactly what the portfolio earns or loses. An
  existing portfolio also moves after a proposal is *rejected* — that movement is real
  and is attributed to the checkpoint, never fabricated per-proposal.
- **Unexecuted hypothetical profits are never rewards.** Rejected proposals earn no
  financial P&L; a violation penalty may still apply (below).

### Numerical example (reconciliation)

Reference capital 100,000; `scaling_factor` 100 (points per unit of reference-capital
return). No deposits/withdrawals in the episode.

| Checkpoint | Event | Equity | Δ equity | Financial reward |
|---|---|---|---|---|
| 09:30 | episode start (flat) | 100,000 | — | — |
| 10:00 | OPEN filled 09:35; position gained | 100,500 | +500 | +0.50 |
| 10:05 | HOLD_POSITION; unrealized loss | 100,200 | −300 | −0.30 |
| 10:10 | CLOSE; realized, exit costs included | 100,450 | +250 | +0.25 |
| 15:30 | terminal checkpoint, flat | 100,450 | 0 | 0.00 |

Cumulative financial reward = 0.50 − 0.30 + 0.25 + 0.00 = **+0.45**.
Net episode equity change = 100,450 − 100,000 = 450 → 100 × 450 / 100,000 = **+0.45** ✓
reconciles exactly, by construction (non-overlapping deltas).

**Position lifecycle analytics are separate.** The position above has lifecycle P&L
+450 (entry→exit, all costs) for research and attribution. That figure is the *same*
equity movement already counted through checkpoints, viewed per position — it is
analytics only and is **never added again** to canonical financial rewards. Partial
fills and per-leg costs appear inside both views consistently, counted once.

## Penalties (separate terms, explicit timing)

- **Incremental drawdown penalty** — at the EOD checkpoint: only new peak-to-trough
  extensions of the equity curve, attributed to the day.
- **Excessive exposure penalty** — per checkpoint interval in which exposure exceeded
  the soft cap.
- **Hard-limit violation penalty** — at rejection time, for attempted violations only
  (the risk engine blocks regardless; points can never buy exposure).

## Normalization and position sizing (corrected 2026-11-28)

Fixed reference capital makes points **comparable across episodes**; it does **not** by
itself prevent reward-maximization through oversized positions. Position sizing,
leverage and exposure are controlled by **independent risk limits**
([RISK_POLICY.md](RISK_POLICY.md)), with additional reward penalties where validated.

**Cross-episode comparability caveat:** reward-point totals are only comparable across
episodes that share the same reward version, `fixed_reference_capital` semantics,
normalization and scaling configuration. Comparing totals across differing reward
configurations is meaningless; such comparisons must go through the offline
recomputation pipeline with a single pinned configuration.

## Guarantees

- Versioned reward events carry config hash + input event references (auditable).
- The agent cannot modify its objective; experimental reward functions write to
  separate research namespaces and never overwrite canonical records.
- Reward-engine failure can never block emergency risk management.
