# Project Plan — Phase 1

> Milestone objectives, deliverables, dependencies and exit gates. The authoritative
> subtask tracker is [TASK_BACKLOG.md](TASK_BACKLOG.md); progress narrative in
> [PROGRESS.md](PROGRESS.md).

## Phase 1 objective

Build a validated **autonomous paper-trading system** on real-time market information:
real data in, honest quantitative analysis, independent risk enforcement, simulated
execution with recovery, reward-based evaluation, offline learning — with real-money
execution disabled throughout.

## Milestones

| Milestone | Objective | Key deliverables | Exit gate | Depends on | PRs |
|---|---|---|---|---|---|
| M1 — Engineering Foundation | deterministic, testable, crash-aware base | build systems, domain value types, protobuf contracts, clock/event loop, journal+replay, config/manifest hashing, risk skeleton, watchdog, E2E demo | all tests+CI pass; deterministic replay proven | — | 9 |
| M2 — Market Data | reliable pipeline: synthetic, historical, real-time | instrument master, provider abstractions, ingestion, validation/resequencing, streaming recovery, chain snapshots, bars/features, Parquet persistence, replay engine, approved real provider | synthetic + historical + approved real-time data with quality controls; escalate if options data is unavailable/unaffordable | M1; data decision | 10 |
| M3 — Quantitative Engine & Backtesting | mathematical correctness + honest baselines | pricing/Greeks/IV with quality tags, stat features, regime/liquidity, strategy interface + baselines, simulated fills, verified costs, portfolio accounting, event-driven backtester, metrics, research validation | reproducible backtests with realistic costs; negative results acceptable | M2; fee verification | 12 |
| M4 — Risk & Execution | independent safety + robust order management | risk framework, capital reservation, defined-risk exposure, loss limits + ladder, order state machine, idempotency, multi-leg, WAL journal, reconciliation, intraday sessions, watchdog/kill, failure injection | full simulated lifecycle with independent risk enforcement and validated recovery | M3 | 12 |
| M5 — Intelligence & Reward | real-world information + reward maximization | news providers, normalization, LLM extraction, prompt-injection resistance, decision agent, acked messaging, canonical reward engine, penalties/task scores, credit assignment, golden equivalence | agent consumes intelligence, produces constrained decisions, earns auditable reward points | M4; news + LLM decisions | 13 |
| M6 — Experience & Learning | controlled, reproducible improvement | experience projection/store, dataset validation, gym env, training pipeline, algorithm selection, anti-Goodhart testing, OOS/stress eval, model registry, champion-challenger, safe policy integration | approval-gated model promotion; baseline retained if learning loses | M5 | 9 |
| M7 — Autonomous Paper Trading | integrated platform on live data, no real capital | paper broker adapter, session orchestration, learning feedback loop, metrics/alerting, operational reports, runbooks, containerization, authorized VPS+CD, stress tests, extended paper evaluation | extended paper trading with complete financial+engineering reports; no unresolved P0/P1 | M6; VPS provisioning | 10 |

Dependency chain: M1 → M2 → M3 → M4 → M5 → M6 → M7, with owner-decision gates
(data, fees, news, LLM, VPS) documented in [DECISIONS.md](DECISIONS.md).

> **PR counts are current estimates.** M1 shows 9 PRs after the owner-approved
> one-time combination of M1.T1.S2+S3+S4 (decision A-24); M2 shows 10 implementation
> PRs (the M2.T1.S2a data-feasibility item is a decision work item, not a PR). The
> historical amendment that produced 78 work items is recorded in DECISIONS.md
> (A-23). Totals exclude governance, release and bug-fix PRs. Canonical mapping:
> [TASK_BACKLOG.md](TASK_BACKLOG.md).

## Deferred real-money deployment requirements

Recorded in [PROJECT_SPEC.md](PROJECT_SPEC.md) §12 and [RISK_POLICY.md](RISK_POLICY.md):
data validation, out-of-sample evidence after full costs, stress-tested controls,
reconciliation and recovery drills, broker + SEBI verification, owner-defined capital
and loss limits, manual model approval, and explicit owner authorization. LIVE stays
disabled throughout Phase 1; no automatic transition exists.
