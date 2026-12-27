# Reward Design

> The agent's learning objective: maximize **cumulative risk-adjusted reward points**.
> Canonical implementation lives in C++ (`engine/reward`, P18); Python recomputes
> offline from the journal for research (P19) with golden-vector equivalence.
> Revised for the global-equities pivot (P01, 2026-12-27): multi-currency
> consolidation, checkpoint taxonomy (A-34), corrected worked example.

## Three categories (kept distinct)

1. **Financial reward** — canonical, from authoritative consolidated INR portfolio
   equity changes after all costs (including FX conversion costs). The only component
   active by default.
2. **Risk-efficiency score** — e.g. return vs planned max loss; reported, not part of
   the default objective.
3. **Task-quality scores** — decision quality, prediction calibration, news analysis
   quality, inter-agent collaboration quality. Weight = 0 until demonstrated to
   improve out-of-sample risk-adjusted returns (anti-Goodhart gate, A-09).

## Canonical financial reward (A-08; timing per A-34)

Financial reward is **portfolio-scoped and checkpoint-based**. There is exactly one
source of financial reward: non-overlapping changes in consolidated marked-to-market
INR portfolio equity between deterministic checkpoints.

```
reward_t = scaling_factor * (E_t − E_{t−1} − deposits_t + withdrawals_t)
           / fixed_reference_capital
```

### Checkpoint taxonomy (A-34)

1. **Periodic accounting checkpoints** — each deterministic decision interval (e.g.
   bar close where the agent may act), per market session.
2. **Per-market close checkpoints** — India close (15:30 IST); US close
   (01:30/02:30 IST, DST-aware).
3. **Global daily checkpoint** — after US close: consolidated INR equity, FX
   attribution, drawdown extension vs rolling peak, penalties.
4. **Terminal learning-episode checkpoints** — owner-configured episode bounds
   (calendar span or event count). **Daily checkpoints never terminate learning
   episodes and never force liquidation.**

`E_t` is consolidated marked-to-market INR equity after all costs incurred up to `t`.
USD positions and cash convert at the **accounting FX rate** — one pinned daily
reference with a documented availability timestamp (A-33); the risk plane uses
fresher marks and fails closed independently.

### Behaviours across calendars and corrections

- **Weekends/holidays/closures:** no periodic checkpoints; positions carry at last
  validated marks; the next global checkpoint's non-overlapping delta spans the gap;
  its drawdown extension is attributed there.
- **Stale valuations:** marked conservatively and flagged; stale risk-FX blocks new
  currency exposure but never blocks validated exits.
- **Accounting corrections** (broker corrections, corporate-action adjustments):
  journaled `CorrectionEvent`s, flagged non-reward where external; a correction that
  alters a past checkpoint's equity adjusts the **current** interval's delta — history
  is never rewritten and deltas stay non-overlapping.
- **Deposits/withdrawals** change equity without generating reward or penalty.
- **Every action participates through this accounting:** BUY, SELL, HOLD, REDUCE —
  and STAY_FLAT (a flat portfolio with no market-facing equity change yields zero by
  construction). Rejected proposals earn no fabricated P&L; a violation penalty may
  still apply. Hypothetical missed profits are never penalized.
- Position lifecycle P&L is analytics only and **never added again** to canonical
  rewards (A-10).

## Worked example — two currencies, one consolidated ledger (supersedes the INR-only example)

**Illustrative configuration (final coefficients remain an owner decision):**
reference capital ₹10,00,000; `scaling_factor` 10,000 → **1 point per ₹100 of INR
equity change**. Accounting FX: pinned daily reference 70.00 INR/USD (T, T+1), 70.50
(T+2). Portfolio at episode start: ₹6,50,000 INR cash + $5,000 USD (₹3,50,000) =
₹10,00,000.

| # | Checkpoint | Event | Equity (INR) | Δ since previous checkpoint | **Checkpoint reward** | **Cumulative reward** |
|---|---|---|---:|---:|---:|---:|
| 0 | episode start | flat | 10,00,000 | — | — | — |
| 1 | T India close (15:30) | India intraday trade +₹1,000 | 10,01,000 | +1,000 | **+10.00** | +10.00 |
| 2 | T global daily (US close) | US position +$20 → +₹1,400 @70.00 | 10,02,400 | +1,400 | **+14.00** | +24.00 |
| 3 | T+1 global daily | US position −$30 → −₹2,100 @70.00 | 10,00,300 | −2,100 | **−21.00** | +3.00 |
| 4 | T+2 global daily | USD marked at pinned ref 70.50 (was 70.00): FX effect +₹2,495 | 10,02,795 | +2,495 | **+24.95** | +27.95 |
| 5 | T+2 after deposit | owner deposits ₹50,000 | 10,52,795 | **excluded** | 0 | +27.95 |

Reconciliation: cumulative reward **+27.95** = net equity change ₹2,795
(+2,400 − 2,100 + 2,495) ÷ 100 ✓ — exact by construction (non-overlapping deltas).
Checkpoint rewards are per-interval; the cumulative column is their running sum — the
two are never conflated, and no checkpoint's delta is ever counted twice (the global
daily checkpoint covers the US session; it does not re-count the India-close delta).

FX attribution (diagnostic, not a separate reward): checkpoint 4's +24.95 is fully
FX-attributed; checkpoints 1–3 carry zero FX attribution. Attribution explains reward,
never alters it.

## Penalties (separate terms, explicit timing)

- **Incremental drawdown penalty** — at global daily checkpoints: only new
  peak-to-trough extensions of the consolidated equity curve, attributed to the
  checkpoint that spans them (including weekend gaps).
- **Excessive exposure penalty** — per checkpoint interval in which exposure exceeded
  the soft cap.
- **Hard-limit violation penalty** — at rejection time, for attempted violations only
  (the risk engine blocks regardless; points can never buy exposure).

## Normalization and position sizing

Fixed reference capital makes points **comparable across episodes**; it does **not**
prevent reward-maximization through oversized positions. Position sizing, exposure and
overnight limits are controlled by **independent risk limits**
([RISK_POLICY.md](RISK_POLICY.md)), with additional reward penalties where validated.

**Cross-episode comparability caveat:** reward-point totals are only comparable across
episodes sharing the same reward version, reference-capital semantics, FX configuration
and scaling. Such comparisons must go through the offline recomputation pipeline with a
single pinned configuration.

## Reward-hacking scenarios and mitigations

| Attack | Mitigation |
|---|---|
| Deposit laundering (fund mid-episode, claim as profit) | deposits/withdrawals excluded (A-08); flows reconciled against broker records |
| FX cherry-picking (favourable marks) | single pinned daily reference with availability timestamp; risk plane separate; attribution explicit |
| Checkpoint straddling (shift P&L across checkpoints) | one global ordered journal; checkpoints are marks, not decision boundaries; deltas non-overlapping by construction |
| Unrealized-mark gaming (thin/illiquid quotes inflate equity) | conservative-side marking when spread/staleness flags rise; stale marks flagged |
| Churn to farm diagnostic scores | A-09: research/collaboration scores weight 0 until OOS evidence |
| Shadow-portfolio profits leaking into reward | shadow fills simulated + tagged; never canonical |
| Position-lifecycle double counting | checkpoint-scoped reward only; per-position P&L is analytics |
| Cross-market wash (realize loss in one market to feed a narrative) | consolidated non-overlapping deltas make net accounting immune |
| Correction laundering (book external corrections as trading profit) | corrections journaled as `CorrectionEvent`s, flagged non-reward where external; audited |

## Guarantees

- Versioned reward events carry config hash + input event references (auditable).
- Agents cannot modify their objective; experimental reward functions write to
  separate research namespaces and never overwrite canonical records.
- Reward-engine failure can never block emergency risk management.
