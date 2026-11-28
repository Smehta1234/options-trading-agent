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

## Canonical financial reward (decision A-08)

```
reward_points = scaling_factor * net_equity_change / fixed_reference_capital
                - incremental_drawdown_penalty
                - excessive_exposure_penalty
                - hard_limit_violation_penalty
```

- `net_equity_change` from authoritative marked-to-market portfolio equity after all
  costs; deposits/withdrawals excluded; no double-counting across decisions.
- `fixed_reference_capital` fixed within a training episode → scale-free points; the
  agent cannot score by oversized positions.
- Coefficients are configurable and **unapproved** — owner approval recorded in
  DECISIONS.md before any training uses them.

## Timing and credit assignment (decision A-10)

| Decision type | Timing | Rule |
|---|---|---|
| OPEN / CLOSE / REDUCE / ADJUST | at position close (lifecycle net P&L, all legs, all costs) | position-scoped credit; management actions logged with before/after state |
| Partial fills | at position close | costs counted once, inside net P&L |
| HOLD_POSITION | decision-interval portfolio consequences | receives its actual equity consequences — unrealized losses cannot be hidden |
| STAY_FLAT | immediate | **0 points**; never penalized for imaginary missed profit |
| Rejected proposal | at rejection | 0 financial points; violation penalty only for attempted hard-limit breaches |
| Drawdown | EOD checkpoint | new peak-to-trough extension only, attributed to the day |
| Session end | terminal checkpoint | reconciliation of accrued components |

Unexecuted hypothetical profits are never rewards. Overlapping decisions never
duplicate financial rewards.

## Guarantees

- Versioned reward events carry config hash + input event references (auditable).
- The agent cannot modify its objective; experimental reward functions write to
  separate research namespaces and never overwrite canonical records.
- Reward-engine failure can never block emergency risk management.
