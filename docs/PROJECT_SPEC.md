# Project Specification — Autonomous Global Stock Trading Agent

> Authoritative statement of what this system is and must do. Decisions and their
> rationale live in [DECISIONS.md](DECISIONS.md); architecture in
> [ARCHITECTURE.md](ARCHITECTURE.md). The 2026-11-24 options-era charter and the
> options-era revision of this document are historical records; this revision
> (P01, 2026-12-27) supersedes them.

## 1. Problem statement

Financial markets are noisy, non-stationary systems. Our working hypothesis —
**unproven, and the reason this system exists** — is that disciplined, mathematically
consistent processing of many information sources can outperform manual attention;
nothing here assumes that it does. We are
building a **production-oriented, autonomous global stock trading agent** that consumes
real-time market data and real-world financial information across **Indian (NSE/BSE)
and US (NYSE/NASDAQ) equity markets**, identifies statistically defensible opportunities
under an independent risk regime, executes approved trades, evaluates itself with
explicit reward points, and improves through controlled offline learning.

**Initial scope is long-only, cash-funded equities** — no leverage, no derivatives, no
short selling. Options trading is outside the initial scope. Two collaborative market
agents (India, US) share one intelligence layer and one financial core.

Phase 1 ends with a validated **autonomous paper-trading system on real-time market
information**. Real-money execution stays disabled throughout Phase 1. Profitability is
never assumed; the system exists to determine, honestly, whether edge exists.

## 2. Objectives

- **Financial:** maximize sustainable risk-adjusted net returns subject to hard risk
  constraints; protect capital; control drawdown; survive costs, slippage and currency
  conversion friction.
- **Intelligence:** understand market state, corporate events, macro developments and
  cross-market relationships; quantify uncertainty; learn from experience; detect when
  strategies stop working.
- **Engineering:** deterministic, crash-aware, observable infrastructure with accurate
  multi-currency accounting, complete auditability and clean module boundaries.

## 3. Approach

HFT-inspired **engineering discipline** — event-driven design, deterministic replay,
idempotency, explicit state machines, single-writer financial state — adopted at retail
latency budgets. The realistic edge thesis is **slow intelligence**: second-order
cross-market effects, event-driven multi-day reasoning, thesis monitoring and
disciplined execution — not speed. **Intraday and multi-day holding are configurable
capabilities for both markets** in simulation and paper trading; live eligibility is
gated separately on verified costs, regulations and demonstrated performance (decision
A-32). C++20 where determinism and money-safety matter; Python where iteration matters
(research, LLM intelligence, ML). Every component is measurable against boring
baselines: no AI component survives unless it beats them out of sample.

## 4. Real-time market intelligence

Tick/quote-level ingestion for both markets with validation, deduplication,
resequencing and freshness tracking; OHLCV bars and features at configurable intervals;
instrument master with tick/lot metadata, sector/factor-bucket seeds, point-in-time
universe membership (delisted securities retained), corporate-action calendar and
per-market session calendars (holidays, half-days, DST). Market data processing is
never blocked by LLM inference or training. Approved timing architecture:

| Concern | Frequency |
|---|---|
| Market observation | every received tick/quote (per market session) |
| Strategy evaluation | configurable bars (intraday and daily horizons) |
| Risk monitoring | event-driven |
| Emergency exits | event-driven |
| News intelligence | asynchronous |
| Reward accounting | checkpoint taxonomy (see §7) |
| Model training | offline |

Sessions are sequential in IST (NSE 09:15–15:30; US 19:00–01:30 or 20:00–02:30 with
DST), so one single-writer loop serves both markets. See
[DATA_CONTRACTS.md](DATA_CONTRACTS.md) for event schemas.

## 5. Real-world news intelligence

Asynchronous ingestion of authorized, timestamped sources — financial news, official
company announcements, exchange filings (SEC EDGAR; NSE/BSE announcements), earnings
releases, government/economic data, central-bank announcements — processed into
structured signals: event classification, entity relevance (knowledge graph v1),
sentiment, validity periods, rumour-vs-confirmed tagging, cross-market propagation.
Provenance and **publication + availability timestamps** are preserved so no future
information can leak into research. News content is **untrusted input** — the pipeline
resists prompt injection and no LLM ever places orders or touches credentials. LLM
confidence is not treated as a calibrated probability without validation.

## 6. Trading decisions and the risk engine

Two **genuine autonomous agents** (India, US): multi-step planning and reasoning,
approved allowlisted tools, investment-hypothesis generation, news and market analysis,
structured self-challenge of their own assumptions, learning from recorded experience,
and monitoring of open positions and theses (decision A-30). They hold **independent
intelligence but no independent financial authority**. Collaboration is structured:
versioned, provenance-stamped intelligence events in a shared store — never free-form
chat, and never a channel of financial authority.

The decision layer produces structured proposals — BUY, SELL, HOLD, REDUCE, STAY_FLAT
— carrying decision ID, timestamp, instrument, action, quantity, planned max loss,
model version, supporting signals and a validity expiry. The **Global Portfolio
Manager** consolidates proposals from both agents under per-market risk budgets and
prioritizes submission. The **independent C++ risk engine has final authority over
every proposal**: typed policies (instrument/strategy allowlists, position and
consolidated exposure limits, correlation/factor buckets, per-currency caps, US
settled-cash funding checks, daily/weekly loss halts, overnight holding policy, staged
capital ladder, spread/freshness/session checks), default-deny behaviour,
concurrency-safe capital reservation, and a persistent kill state enforced by an
independent watchdog. Nothing reaches execution except through risk. The agent cannot
modify risk limits — ever.

## 7. Reward points

The agent's internal learning objective is to maximize **cumulative risk-adjusted
reward points**. Three categories are kept distinct: financial reward (canonical,
C++-implemented, INR-consolidated), risk-efficiency scoring, and task-quality scoring
(weight zero until validated out of sample — anti-Goodhart gate). Canonical formula
(A-08, unchanged):

```
reward_points = scaling_factor * net_equity_change / fixed_reference_capital
                - incremental_drawdown_penalty
                - excessive_exposure_penalty
                - hard_limit_violation_penalty
```

Financial rewards are computed from **non-overlapping changes in consolidated marked-
to-market INR portfolio equity** between deterministic checkpoints, after all costs
(including FX conversion costs), excluding deposits/withdrawals and signed non-reward
bookkeeping corrections (an explicit `− corrections_t` formula term — see
[REWARD_DESIGN.md](REWARD_DESIGN.md)). Checkpoint taxonomy (decision A-34):

1. **Periodic accounting checkpoints** — each deterministic decision interval per
   market session.
2. **Per-market close checkpoints** — India close (15:30 IST), US close
   (01:30/02:30 IST).
3. **Global daily checkpoint** — after US close: consolidated equity, FX attribution,
   drawdown extension, penalties.
4. **Terminal learning-episode checkpoints** — owner-configured episode bounds.
   **Daily checkpoints never terminate episodes and never force liquidation.**

STAY_FLAT with unchanged equity earns zero; HOLD_POSITION inherits actual equity
consequences; an existing portfolio keeps gaining or losing value even when the latest
proposal was rejected. Position-level P&L is analytics only, never added again.
Accounting FX uses one pinned daily reference rate; risk checks use the freshest
validated mark and fail closed when stale (decision A-33). Full design with worked
INR+USD reconciliation: [REWARD_DESIGN.md](REWARD_DESIGN.md).

## 8. Experience-based learning

Every material decision (executed, rejected, HOLD) persists full context, verdict,
outcome, costs, reward components and next state through a versioned **experience
contract**; an **experience store** (DuckDB + Parquet) is a rebuildable projection of
the append-only event journal. Recorded LLM outputs support deterministic decision
**replay**; no claim is made that rerunning an LLM reproduces identical reasoning.
Learning is offline only: chronological splits, walk-forward evaluation,
champion-challenger comparison against baselines, and owner approval before any model
promotion. No online learning on real capital, ever.

## 9. Holdings and capital constraints

- **Overnight holding is supported** under an explicit owner-approved policy
  (decision A-32, superseding A-02 and unconditional force-flat): per-position stop
  policy (never represented as guaranteed), portfolio drawdown halt, per-market entry
  cutoffs, and escalation when exits cannot fill.
- **Staged capital deployment:** exposure grows only through an owner-approved ladder
  with statistical promotion criteria; automatic demotion/halt on violations; the agent
  can never raise its own allocation.

## 10. Execution modes

`BACKTEST` (replay recorded/synthetic events), `PAPER` (live data, simulated fills),
`LIVE` (real broker — disabled throughout Phase 1; requires separate owner-created
configuration, per-part authorization and, for any real-money execution-safety smoke
test, a separate explicit narrowly scoped owner authorization; never auto-enabled by
CD or by any workflow).

## 11. Phase 1 completion criteria

Reliable live market data for both markets; reproducible historical replay; validated
multi-currency accounting; realistic backtesting with verified costs; independent risk
enforcement incl. overnight policy; simulated execution with recovery; operational news
intelligence; two autonomous agents proposing through the global portfolio manager;
correct reward accounting; reproducible experience memory; offline training and
validation; autonomous paper trading on real market data; operational monitoring and
emergency controls; no unresolved critical safety defects; all limitations documented.
**Completion additionally requires every mandatory Phase 1 part (including P01b, P71
and P73) to be COMPLETED — replacement only via a documented, owner-approved scope
amendment recorded in DECISIONS.md, never silent waiver — and every decision-gated
part to be COMPLETED or resolved by a recorded owner decision.** Completion implies
**nothing** about profitability.

## 12. Real-money restrictions

Real-money trading is a separately authorized future phase (Stage S12, parts P80–P84).
It requires: the P80 authorization package (regulatory/tax/broker/capital), verified
fee schedules and FX costs, out-of-sample evidence after full costs, stress-tested risk
controls, tested reconciliation and recovery, SEBI retail-algo compliance for India,
US-specific compliance, execution-safety validation (P83 — **simulated or sandboxed
only** unless a separate, explicit, narrowly scoped owner authorization states
otherwise), owner-defined capital and loss limits, manual model approval, and **explicit
owner authorization per part** — no implementation, merge or deployment activates real-
money trading automatically. See [RISK_POLICY.md](RISK_POLICY.md).
