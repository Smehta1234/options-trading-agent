# Project Plan — Phase 1 (Global Stock Trading Agent)

> Milestone (stage) objectives, deliverables, dependencies and exit gates. The
> authoritative part tracker is [TASK_BACKLOG.md](TASK_BACKLOG.md); progress narrative
> in [PROGRESS.md](PROGRESS.md). Revised for the global-equities pivot (P01,
> 2026-12-27); decision A-36.

## Phase 1 objective

Build a validated **autonomous global-equities paper-trading system** — India (NSE/BSE)
and US (NYSE/NASDAQ), long-only cash-funded, two autonomous agents with shared
intelligence — on real-time market information: real data in, honest quantitative
analysis, independent risk enforcement, simulated execution with recovery, reward-based
evaluation, offline learning — with real-money execution disabled throughout.

## Stages

| Stage | Objective | Key deliverables | Exit gate | Depends on | Parts |
|---|---|---|---|---|---|
| S1 — Architecture revision | pivot all authoritative docs; investigate data/provider feasibility | revised spec/architecture/risk/reward/contracts/failure/decisions/backlog; provider annex; dependency validator (P01b) | docs approved by ChatGPT + owner; graph validated; no code | — | 2 |
| S2 — Engineering foundation (completion) | deterministic, testable, crash-aware base | multi-currency domain types, contracts, clock/event loop, journal+replay, config hashing, gateway/risk skeleton, watchdog + E2E demo | foundation tests + CI green; deterministic replay proven | S1 | 7 |
| S3 — Financial accounting & safety core | correct multi-currency accounting + independent safety | accounting core, corporate actions + settlement, FX two planes, order state machine, idempotency, risk framework, funding checks, overnight policy + ladder, kill-state, canonical reward engine + golden vectors, minimal experience store | accounting replay bit-exact; risk default-deny proven; reward reconciliation passes | S2 | 12 |
| S4 — Market data | reliable two-market pipeline: synthetic, historical, real-time | instrument master + PIT universes + calendars, provider interfaces + synthetic, ingestion, validation, streaming recovery, snapshots, bars, persistence (adjusted + raw), replay engine, real provider (gated) | synthetic + historical + approved real-time data with quality controls | S2; data decision (P21) | 11 |
| S5 — Simulation & historical backtesting | honest simulation of fills, costs, recovery | simulated fills/paper broker, verified costs + FX cost, reconciliation + restart recovery, strategy interface, backtester, metrics, validation harness (sealed OOS) | reproducible realistic backtests; negative results acceptable | S3, S4 | 7 |
| S6 — Quantitative strategy baselines | explainable baselines measured honestly | stat features, liquidity/regime analysis, feature-driven baselines vs simple baseline | baselines validated walk-forward; simpler alternative wins if learning loses | S5 | 3 |
| S7 — News & shared intelligence | real-world information, safely processed | news providers (EDGAR/filings), normalization, LLM extraction (gated), safety/calibration, KG v1, cross-market fusion, exchange contracts | intelligence evaluated with injection resistance + calibration evidence | S4; news + LLM decisions | 7 |
| S8 — Autonomous agents | genuine India + US agents, zero financial authority | acked messaging, agent framework, research tools, both agents, thesis monitoring, optional bull/bear | end-to-end decision traces reproducible from logs | S7 | 7 |
| S9 — Global portfolio & collaboration | centralized coordination without bypass | global portfolio manager, collaboration workflows, correlation buckets, optional shadow portfolio + dynamic selection | N concurrent proposals → one consistent submission order; no bypass provable | S8 | 5 |
| S10 — Experience, rewards & learning | controlled, reproducible improvement | learning experience features, dataset validation, gym env, training pipeline, algorithm ladder, diagnostics/anti-Goodhart, OOS/stress, registry, promotion + rollback | approval-gated promotion; baseline retained if learning loses | S9 | 9 |
| S11 — Paper trading & operational reliability | integrated platform on live data, no real capital | both paper adapters (gated), session orchestration, feedback loop, metrics/alerting, reports, runbooks, containerization, authorized VPS+CD, stress + failure injection, extended paper + exit review | PROJECT_SPEC §11 exit criteria; no unresolved P0/P1 | S10; broker + VPS decisions | 12 |
| S12 — Future live trading `[LIVE]` | separately authorized real-money phase | authorization package, India + US live brokers + compliance, execution safety (sandboxed unless separately authorized), limited-capital activation | explicit owner authorization per part — outside Phase 1 | S11 + owner | 5 |

Dependency chain: S1 → S2 → S3 → S4 → S5 → S6 → S7 → S8 → S9 → S10 → S11, with S12
separate and owner-gated; owner-decision gates (data, news, LLM, brokers, fees, VPS)
documented in [DECISIONS.md](DECISIONS.md). Within stages, parts follow
[TASK_BACKLOG.md](TASK_BACKLOG.md) ordering; only one part is active at a time.

> **Part counts:** 87 parts total — 73 mandatory, 6 decision-gated, 3 optional
> research, 5 future live. Phase 1 = 82 parts. The dependency graph is
> validator-checked (topological order, strict ordering, no mandatory→optional
> dependencies; see TASK_BACKLOG "Dependency validation").

## Deferred real-money deployment requirements

Recorded in [PROJECT_SPEC.md](PROJECT_SPEC.md) §12, [RISK_POLICY.md](RISK_POLICY.md)
and Stage S12: the P80 authorization package, verified fees and FX costs, SEBI
compliance, US compliance, sandboxed execution-safety validation (P83), owner-defined
capital and loss limits, manual model approval, and explicit per-part owner
authorization. LIVE stays disabled throughout Phase 1; no automatic transition exists.
