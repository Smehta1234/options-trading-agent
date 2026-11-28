# Project Specification — Autonomous Options Trading System

> Authoritative statement of what this system is and must do. Decisions and their
> rationale live in [DECISIONS.md](DECISIONS.md); architecture in
> [ARCHITECTURE.md](ARCHITECTURE.md). The original charter prompt is preserved as a
> local record (superseded by this document).

## 1. Problem statement

Financial markets are noisy, non-stationary systems where disciplined, fast,
mathematically consistent processing of many information sources outperforms manual
attention. We are building a **production-oriented, HFT-inspired, autonomous options
trading system** that consumes real-time market data and financial news, identifies
statistically defensible opportunities under an independent risk regime, executes them,
evaluates itself with explicit reward points, and improves through controlled offline
learning.

Phase 1 ends with a validated **autonomous paper-trading system on real-time market
information**. Real-money execution stays disabled throughout Phase 1. Profitability is
never assumed; the system exists to determine, honestly, whether edge exists.

## 2. Objectives

- **Financial:** maximize sustainable risk-adjusted net returns subject to hard risk
  constraints; preserve capital; control drawdown; survive costs and slippage.
- **Intelligence:** understand market state, options chains, volatility and news;
  quantify uncertainty; learn from experience; detect when strategies stop working.
- **Engineering:** deterministic, crash-aware, observable infrastructure with accurate
  financial accounting, complete auditability and clean module boundaries.

## 3. Approach

HFT-inspired **engineering discipline** — event-driven design, deterministic replay,
idempotency, explicit state machines, single-writer financial state — adopted at retail
latency budgets. **Phase 1 execution is intraday-only**; historical research may study
multi-day windows, but no strategy holds positions overnight. C++20 where speed and
determinism matter; Python where iteration matters (research, LLM intelligence, ML).
Every component is measurable against boring baselines: no AI component survives unless
it beats them out of sample.

## 4. Real-time market intelligence

Tick-level ingestion with validation, deduplication, resequencing and freshness
tracking; options chain state (bids, asks, volume, open interest, depth where
available); OHLCV bars and features at configurable intervals; instrument master with
expiry/lot/tick metadata and a configurable trading-session calendar. Market data
processing is never blocked by LLM inference or training. Approved timing architecture:

| Concern | Frequency |
|---|---|
| Market observation | every received tick (tick-level) |
| Strategy evaluation | 1-minute bars initially, configurable |
| Risk monitoring | event-driven |
| Emergency exits | event-driven |
| News intelligence | asynchronous |
| Reward accounting | deterministic portfolio checkpoints + terminal session checkpoint |
| Model training | offline |

See [DATA_CONTRACTS.md](DATA_CONTRACTS.md) for event schemas.

## 5. Financial news intelligence

Asynchronous news/economic-event ingestion (provider neutral, provenance and timestamps
preserved) processed by an LLM into structured signals: event classification, entity
relevance, sentiment, validity periods. News content is **untrusted input** — the
pipeline must resist prompt injection and must never let an LLM place orders or touch
credentials. LLM confidence is not treated as a calibrated probability without
validation.

## 6. Trading decisions and the risk engine

The decision layer operates in a constrained action space (STAY_FLAT, HOLD_POSITION,
OPEN, CLOSE, REDUCE, ADJUST) and produces structured trade proposals carrying decision
ID, timestamp, instrument, action, quantity, planned max loss, model version, supporting
signals and a validity expiry.

The **independent C++ risk engine has final authority over every proposal**: typed
policies (instrument/strategy allowlists, position and exposure limits, daily/weekly
loss halts, staged capital deployment ladder, spread/freshness/session checks, margin
conservatism), default-deny behaviour, concurrency-safe capital reservation, and a
persistent kill state enforced by an independent watchdog. Nothing reaches execution
except through risk. The agent cannot modify risk limits — ever.

## 7. Reward points

The agent's internal learning objective is to maximize **cumulative risk-adjusted
reward points**. Three categories are kept distinct: financial reward (canonical,
C++-implemented), risk-efficiency scoring, and task-quality scoring (weight zero until
validated out of sample — anti-Goodhart gate). Canonical formula:

```
reward_points = scaling_factor * net_equity_change / fixed_reference_capital
                - incremental_drawdown_penalty
                - excessive_exposure_penalty
                - hard_limit_violation_penalty
```

Financial rewards are computed from **non-overlapping portfolio equity changes between
deterministic decision checkpoints** (plus a terminal session checkpoint), after costs,
excluding deposits/withdrawals; they never double-count and never reward unexecuted
hypothetical profits. STAY_FLAT with unchanged equity earns zero; HOLD_POSITION
inherits the position's actual equity consequences; an existing portfolio keeps gaining
or losing value even when the latest proposal was rejected. Position-level P&L is
analytics only, never added again to canonical rewards. Safety is risk's job, not
reward's. The reward function is versioned, owner-approved, and cannot be modified by
the agent. Full design:
[REWARD_DESIGN.md](REWARD_DESIGN.md).

## 8. Experience-based learning

Every decision (executed, rejected, HOLD) persists full context, verdict, outcome,
costs, reward components and next state. An **experience store** (DuckDB + Parquet) is a
rebuildable projection of the append-only event journal. Learning is offline only:
chronological splits, walk-forward evaluation, champion-challenger comparison against
baselines, and owner approval before any model promotion. No online learning on real
capital, ever.

## 9. Intraday and capital constraints

- **Intraday only:** entries stop at a configurable cutoff; force-flat runs as repeated
  escalated attempts before session end and is only "flat" after reconciliation.
- **Staged capital deployment:** exposure grows only through an owner-approved ladder
  with statistical promotion criteria; automatic demotion/halt on violations; the agent
  can never raise its own allocation.

## 10. Execution modes

`BACKTEST` (replay recorded/synthetic events), `PAPER` (live data, simulated fills),
`LIVE` (real broker — disabled throughout Phase 1; requires separate owner-created
configuration and authorization; never auto-enabled by CD or by any workflow).

## 11. Phase 1 completion criteria

Reliable live market data; reproducible historical replay; validated quantitative
mathematics; realistic backtesting; independent risk enforcement; simulated execution
with recovery; operational news intelligence; constrained agent decisions; correct
reward accounting; reproducible experience memory; offline training and validation;
autonomous paper trading on real market data; operational monitoring and emergency
controls; no unresolved critical safety defects; all limitations documented. Completion
implies **nothing** about profitability.

## 12. Real-money restrictions

Real-money trading requires: validated data, out-of-sample evidence after full costs,
stress-tested risk controls, tested reconciliation and recovery, verified broker and
SEBI requirements, owner-defined capital and loss limits, manual model approval, and
**explicit owner authorization** — a separate review beyond Phase 1. See
[RISK_POLICY.md](RISK_POLICY.md).
