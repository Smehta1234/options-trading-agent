# Task Backlog — Phase 1

> **Canonical subtask tracker.** This table is the source of truth for subtask status;
> GitHub issues are the discussion surface for each subtask. Update the row in the
> subtask's own PR and after post-merge NP validation. A merged PR is not COMPLETED —
> see the status legend. Narrative history lives in [PROGRESS.md](PROGRESS.md).

## Conventions

- Hierarchy: Phase → Milestone → Task → Subtask → PR. One independently reviewable PR
  per subtask. Feature branches from `np`, squash-merged; release PRs `np`→`main` with
  merge commits. PR size 500–1,500 meaningful lines (smaller is fine when complete).
- **Status legend:** `PLANNED · BLOCKED · READY · IN_PROGRESS · PR_OPEN · CI_FAILED ·
  IN_REVIEW · CHANGES_REQUESTED · APPROVED · MERGED · NP_VALIDATION_FAILED · COMPLETED`.
- Est. lines are planning estimates for meaningful changed lines (code + tests + docs),
  not targets to pad toward.

## Amendments to the proposed 76-PR backlog (owner-approved planning review)

Split for honest PR size: **M1.T4.S1** → S1a config/manifest + S1b gateway/risk
skeleton; **M2.T1.S2** → S2a data-feasibility decision (decision issue, not code) +
S2b provider interfaces/synthetic; **M5.T3.S4** → S4a canonical C++ reward engine +
S4b Python recomputation/golden equivalence. Combined: **M6.T1.S1+S2** → one
projection/store PR. Descoped: **M7.T2.S2** dashboard → operational report generator.
Named requirement added: margin approximation in M4.T1. **Total: 78 work items (77 implementation PRs + 1 decision work item).**

## Counting, ID stability and progress updates

- **78 work items map to 75 planned implementation PRs + 1 decision work item.** This
  is a mapping, not additive arithmetic: the 78 items comprise 77
  implementation-oriented subtasks plus 1 decision work item (M2.T1.S2a, a
  data-feasibility assessment — a decision issue + doc update, never an
  implementation PR). The owner-approved combination of M1.T1.S2+S3+S4 into one PR
  (decision A-24) maps those 3 subtasks to 1 PR, taking implementation PRs from 77
  to 75. Governance, release and bug-fix PRs are excluded from all counts.
- **Subtask IDs are stable.** Mapping from the original proposed backlog:
  M1.T4.S1 → S1a + S1b; M2.T1.S2 → S2a + S2b; M5.T3.S4 → S4a + S4b; original
  M6.T1.S1+S2 combined into M6.T1.S1; original M6.T1.S3 → M6.T1.S2; original
  M6.T2.S2 (training pipeline) and M6.T2.S3 (algorithm selection) swapped so the
  pipeline precedes selection.
- **Post-merge progress updates:** GitHub CI validates `np` automatically on every
  merge — no direct pushes to protected branches, ever. Tracker status transitions
  to `MERGED` / `COMPLETED` are recorded inside the next subtask's PR (each PR
  updates the rows it affects), so the canonical table only ever advances through
  reviewed PRs.

---

## M1 — Engineering Foundation

**Task scope & acceptance (applies to all M1 subtasks):** deterministic behaviour under
controlled inputs; single-writer financial state; journal replay reproduces state;
corruption/partial-write handling; config hashing reproducible; expired/duplicate
proposals rejected; LIVE impossible; no network/broker/LLM anywhere.

**Note:** S2, S3 and S4 are implemented in ONE combined PR (owner-approved one-time
exception, decision A-24). From M1.T2.S1 the one-subtask-per-PR convention resumes.

| ID | Subtask | Depends on | Est. lines | Status |
|---|---|---|---|---|
| M1.T1.S1 | Project charter, architecture, backlog, governance docs | — | 500–1,200 | COMPLETED |
| M1.T1.S2 | C++ build & testing foundation (CMake, CTest, sanitizers, sample targets) | T1.S1 | 400–600 | PR_OPEN |
| M1.T1.S3 | Python build & testing foundation (uv, pytest, ruff, mypy strict, locking) | T1.S1 | 300–450 | PR_OPEN |
| M1.T1.S4 | Application CI + security checks (C++/Python jobs, actionlint, shellcheck, secret scanning, sanitizers, caching) + report new required checks for rulesets | T1.S2, T1.S3 | 250–400 | PR_OPEN |
| M1.T2.S1 | Core domain value types (Money, Price, Quantity, Timestamp, IDs; fixed-point arithmetic, overflow/rounding) | T1.S2 | 700–1,000 | PLANNED |
| M1.T2.S2 | Shared Protobuf contracts (13 message classes) + C++/Python codegen + compatibility rules | T1.S2, T1.S3 | 500–800 | PLANNED |
| M1.T3.S1 | Clock + event engine (injectable clocks, canonical ordering, single-writer loop, bounded queues) | T2.S1 | 700–1,000 | PLANNED |
| M1.T3.S2 | Event journal + replay (JSONL, sequence numbers, checksums, partial-write/corruption, checkpoints) | T3.S1 | 800–1,200 | PLANNED |
| M1.T4.S1a | Typed configuration, owner-approved manifest, version hashing, reward config schema | T2.S1 | 600–800 | PLANNED |
| M1.T4.S1b | Gateway interfaces, proposal expiry/duplicate checks, default-deny risk skeleton, simulation-only mode | T4.S1a, T2.S2 | 600–800 | PLANNED |
| M1.T4.S2 | Watchdog skeleton, heartbeats, kill state, synthetic event generator, mock strategy, E2E replay demo | T4.S1b, T3.S2 | 700–1,000 | PLANNED |

**Exit gate:** foundation tests + CI green; deterministic replay demonstrated end-to-end.

## M2 — Real-Time Market Data Infrastructure

**Task scope & acceptance:** provider isolation; explicit timestamps; stale/duplicate/
out-of-order handling with quality flags; point-in-time correctness; reproducible
persistence + replay; real provider integrated only after approval; escalate if
suitable options data is unavailable or unaffordable.

| ID | Subtask | Depends on | Est. lines | Status |
|---|---|---|---|---|
| M2.T1.S1 | Instrument master + trading-session calendar (metadata versioning, expiry/lot/tick) | M1 | 600–900 | PLANNED |
| M2.T1.S2a | Data feasibility assessment → decision doc (availability, quality, licensing, budget) | T1.S1 | 100–200 | PLANNED |
| M2.T1.S2b | Provider-neutral interfaces + synthetic provider | T1.S2a | 400–700 | PLANNED |
| M2.T2.S1 | Market event ingestion (async input, normalization, dual timestamps, bounded queues, metrics; record latency budgets in DECISIONS) | T1.S2b | 500–800 | PLANNED |
| M2.T2.S2 | Validation & resequencing (invalid, duplicate, out-of-order, gaps, staleness, quality flags) | T2.S1 | 500–800 | PLANNED |
| M2.T2.S3 | Streaming connectivity & recovery (WebSocket abstraction, heartbeat, backoff, backpressure) | T2.S2 | 600–900 | PLANNED |
| M2.T3.S1 | Market snapshots + options chain aggregation (consistent, deterministic, explicit missing fields) | T2.S2 | 700–1,000 | PLANNED |
| M2.T3.S2 | OHLCV bars + basic features (configurable intervals, warm-up, no leakage) | T3.S1 | 500–800 | PLANNED |
| M2.T4.S1 | Market data persistence (Parquet, DuckDB queries, partitioning, versions, quality reports) | T3.S2 | 500–800 | PLANNED |
| M2.T4.S2 | Historical replay engine (virtual clock, deterministic scheduling, session boundaries) | T4.S1 | 600–900 | PLANNED |
| M2.T4.S3 | Approved real provider integration + feed validation/load/recovery testing | T4.S2 + provider decision | 400–700 | PLANNED |

**Exit gate:** synthetic + historical + approved real-time data with reproducible replay.

## M3 — Quantitative Engine and Backtesting

**Task scope & acceptance:** numerical results match independent references; invalid
inputs rejected; IV/Greeks quality-tagged with conservative fallbacks; costs verified
against official schedules and never double-counted; accounting invariants pass;
backtests reuse production components; chronological evaluation; negative results kept.

| ID | Subtask | Depends on | Est. lines | Status |
|---|---|---|---|---|
| M3.T1.S1 | Options pricing + payoff models (BS where applicable, boundaries, assumptions doc) | M2 | 600–900 | PLANNED |
| M3.T1.S2 | Greeks (delta/gamma/theta/vega/rho, units, numerical verification) | T1.S1 | 500–800 | PLANNED |
| M3.T1.S3 | Implied volatility solver + input quality (convergence, residuals, fallbacks) | T1.S2 | 600–900 | PLANNED |
| M3.T2.S1 | Statistical features + volatility (point-in-time correct, warm-up) | T1.S3 | 500–800 | PLANNED |
| M3.T2.S2 | Liquidity + regime analysis (spreads, depth, regimes, uncertainty) | T2.S1 | 500–800 | PLANNED |
| M3.T3.S1 | Strategy interface + baseline policies (HOLD/STAY_FLAT, explainable, config) | T2.S2 | 600–900 | PLANNED |
| M3.T3.S2 | Simulated orders + fills (deterministic, partial fills, latency, no guaranteed fills) | T3.S1 | 600–900 | PLANNED |
| M3.T3.S3 | Transaction costs + slippage (versioned, verified fee schedules, single-count) | T3.S2 + fee verification | 500–800 | PLANNED |
| M3.T3.S4 | Simulated portfolio accounting (positions, cash, reservation, P&L, MTM, expiry/settlement) | T3.S3 | 700–1,000 | PLANNED |
| M3.T4.S1 | Event-driven backtester (reuses production execution/accounting, experiment config) | T3.S4, M2.T4.S2 | 700–1,000 | PLANNED |
| M3.T4.S2 | Financial performance metrics (independently verified references, small-sample caveats) | T4.S1 | 500–800 | PLANNED |
| M3.T4.S3 | Research validation + baseline benchmark (splits, walk-forward, leakage checks, failed-experiment reporting) | T4.S2 | 500–800 | PLANNED |

**Exit gate:** reproducible realistic backtesting; honest research possible.

## M4 — Risk Management and Execution

**Task scope & acceptance:** every proposal passes risk; policies not agent-modifiable;
concurrent reservation cannot overspend; conservative exposure with legging risk; hard
limits independent of rewards; no blind retry; new exposure blocked until
reconciliation; unfilled exits never reported as liquidation; LIVE unavailable.

| ID | Subtask | Depends on | Est. lines | Status |
|---|---|---|---|---|
| M4.T1.S1 | Risk policy & validation framework (typed policies, allowlists, reason codes, default-deny) | M3 | 500–800 | PLANNED |
| M4.T1.S2 | Capital reservation & position sizing (concurrency-safe, outstanding exposure, **conservative margin approximation**) | T1.S1 | 700–1,000 | PLANNED |
| M4.T1.S3 | Defined-risk & portfolio exposure (max loss, multi-leg, portfolio Greeks, concentration, uncertain-data fallbacks) | T1.S2 | 800–1,200 | PLANNED |
| M4.T1.S4 | Loss limits & capital deployment ladder (daily/weekly, drawdown, halts, demotion, manual promotion) | T1.S3 | 500–800 | PLANNED |
| M4.T2.S1 | Order state machine (lifecycle, invalid transitions, abnormal cases) | T1.S2 | 600–900 | PLANNED |
| M4.T2.S2 | Idempotency & execution coordination (intents, duplicate protection, timeouts, rate limits, unknown states) | T2.S1 | 500–800 | PLANNED |
| M4.T2.S3 | Multi-leg execution & position management (leg coordination, partial strategy fills, conservative exposure) | T2.S2 | 800–1,200 | PLANNED |
| M4.T3.S1 | Write-ahead financial journal (durable intents, reservations, fills, checkpoints, crash consistency) | T2.S3 | 700–1,000 | PLANNED |
| M4.T3.S2 | Reconciliation & restart recovery (sim broker reconcile, portfolio reconstruction, startup gates) | T3.S1 | 700–1,000 | PLANNED |
| M4.T3.S3 | Intraday session management (entry cutoffs, force-flat escalation, unresolved-position escalation, EOD reconciliation) | T3.S2 | 600–900 | PLANNED |
| M4.T4.S1 | Watchdog, kill switch & dependency health (entries blocked by failed deps, exits allowed, deterministic kill) | T3.S3 | 500–800 | PLANNED |
| M4.T4.S2 | Failure injection & financial safety validation (crashes, disconnects, journal failure, duplicates, concurrency, stale data, extremes) | T4.S1 | 600–900 | PLANNED |

**Exit gate:** complete simulated lifecycle under independent risk with validated recovery.

## M5 — Real-Time Intelligence and Point-Based Reward System

**Task scope & acceptance:** provenance-preserving news; prompt-injection resistance;
LLM never orders/never sees credentials; decision-time-only information; acked
messaging with expiry/dedup; canonical reward per DECISIONS A-07..A-12; no
double-counting; agent cannot modify its objective; reward failure cannot block
emergency risk management.

| ID | Subtask | Depends on | Est. lines | Status |
|---|---|---|---|---|
| M5.T1.S1 | Financial news provider infrastructure (abstraction, provenance, persistence) | M4 + news decision | 400–700 | PLANNED |
| M5.T1.S2 | News processing & event normalization (dedup, classification, relevance, expiry, calendar) | T1.S1 | 500–800 | PLANNED |
| M5.T1.S3 | LLM provider + structured extraction (schema outputs, error handling, cost/rate controls) | T1.S2 + LLM decision | 600–900 | PLANNED |
| M5.T1.S4 | News safety & intelligence evaluation (injection resistance, hallucination eval, calibration) | T1.S3 | 400–700 | PLANNED |
| M5.T2.S1 | Market intelligence & feature fusion (decision-time-only inputs, validity handling) | T1.S4 | 500–800 | PLANNED |
| M5.T2.S2 | Trading decision agent (constrained action space incl. STAY_FLAT/HOLD_POSITION, proposal construction, logging) | T2.S1 | 600–900 | PLANNED |
| M5.T2.S3 | Agent messaging & dependency handling (ZeroMQ acked channel, correlation/sequence/expiry, failure behaviour) | T2.S2 | 700–1,000 | PLANNED |
| M5.T3.S1 | Financial reward model (canonical C++, A-08 formula, single-count, testable) | T2.S3 | 600–900 | PLANNED |
| M5.T3.S2 | Risk penalties & task-quality scoring (separate until validated, anti-Goodhart) | T3.S1 | 500–800 | PLANNED |
| M5.T3.S3 | Reward timing & credit assignment (checkpoint-based portfolio-scoped reward, STAY_FLAT/HOLD_POSITION semantics, lifecycle analytics separation, partial fills, terminal session checkpoints) | T3.S2 | 600–900 | PLANNED |
| M5.T3.S4a | Reward persistence + canonical engine wiring (versioned events, config hashes, input references) | T3.S3 | 600–900 | PLANNED |
| M5.T3.S4b | Python offline recomputation + golden test vectors (experimental separation) | T3.S4a | 500–800 | PLANNED |
| M5.T4.S1 | End-to-end intelligence evaluation (baseline vs news-enhanced, decision-to-outcome tracing) | T3.S4b | 500–800 | PLANNED |

**Exit gate:** agent consumes intelligence, decides within constraints, earns auditable reward points.

## M6 — Experience Memory and Controlled Learning

**Task scope & acceptance:** experiences derived from authoritative events (incl.
rejected/HOLD); deterministic rebuilds; no future information in training; simpler
approaches evaluated first; reproducible experiments; negative results retained;
promotion requires validation + owner approval; unapproved models cannot activate.

| ID | Subtask | Depends on | Est. lines | Status |
|---|---|---|---|---|
| M6.T1.S1 | Experience projection, store & dataset versioning (DuckDB/Parquet, lineage, rebuildable) | M5 | 700–1,000 | PLANNED |
| M6.T1.S2 | Training dataset validation (chronological splits, leakage detection, episode construction, quality reports) | T1.S1 | 400–700 | PLANNED |
| M6.T2.S1 | Gymnasium-compatible trading environment (reuses authoritative calculations; seed-reproducible) | T1.S2 | 700–1,000 | PLANNED |
| M6.T2.S2 | Offline training pipeline (configs, seeds, checkpoints, metrics, resource controls) | T2.S1 | 500–800 | PLANNED |
| M6.T2.S3 | Baseline learning & algorithm selection (statistical → supervised → bandit → RL, evidence-based) | T2.S2 | 500–800 | PLANNED |
| M6.T3.S1 | Reward research & anti-Goodhart testing (sensitivity, exposure hacking, overtrading, proxy evaluation) | T2.S3 | 400–700 | PLANNED |
| M6.T3.S2 | Out-of-sample & stress evaluation (walk-forward, regime coverage, tail risk, degradation) | T3.S1 | 500–800 | PLANNED |
| M6.T4.S1 | Model registry & champion-challenger (versioning, lineage, approval state) | T3.S2 | 500–800 | PLANNED |
| M6.T4.S2 | Approved policy integration & rollback (safe inference, input validation, restore, shadow eval) | T4.S1 | 600–900 | PLANNED |

**Exit gate:** controlled experience-based improvement with approval-gated promotion;
baseline retained if learning loses.

## M7 — Autonomous Paper Trading and Operational Validation

**Task scope & acceptance:** real-time inputs, simulated fills, no real orders;
autonomous sessions without unintended state; complete traceability; observability
without credential/financial-detail exposure; controls cannot bypass risk; deployment
uses exact validated artifacts; LIVE stays disabled; dashboards descoped to reports.

| ID | Subtask | Depends on | Est. lines | Status |
|---|---|---|---|---|
| M7.T1.S1 | Paper trading broker adapter (live data, simulated fills on real observations, reconciliation) | M6 + live data decision | 600–900 | PLANNED |
| M7.T1.S2 | Autonomous trading session orchestration (startup checks, lifecycle, intraday shutdown) | T1.S1 | 700–1,000 | PLANNED |
| M7.T1.S3 | Complete learning feedback integration (decision→reward→projection→candidate training, promotion controls) | T1.S2 | 500–800 | PLANNED |
| M7.T2.S1 | Application metrics & alerting (Prometheus, structured logs, no sensitive exposure) | T1.S2 | 500–800 | PLANNED |
| M7.T2.S2 | Operational report generator (equity, P&L, drawdown, positions, points, model version, health; CLI/HTML) | T2.S1 | 200–400 | PLANNED |
| M7.T2.S3 | Operational controls & runbooks (halt/resume, emergency stop, restart recovery, escalation) | T2.S2 | 400–700 | PLANNED |
| M7.T3.S1 | Containerization & deployment packaging (reproducible builds, digest artifacts, health checks, no embedded secrets) | T2.S3 | 500–800 | PLANNED |
| M7.T3.S2 | Authorized VPS + CD integration (after owner provisioning; NP/PROD isolation, CI-gated NP, approval-gated PROD, digest rollback) | T3.S1 + VPS decision | 500–800 | PLANNED |
| M7.T4.S1 | Performance, stress & recovery testing (bursts, saturation, soak, resources, kill drills) | T3.S2 | 500–800 | PLANNED |
| M7.T4.S2 | Extended paper trading + Phase 1 exit review (evidence gathering; below-normal line count expected) | T4.S1 | 200–400 | PLANNED |

**Exit gate:** validated autonomous paper trading with complete reports; explicit
profitability uncertainty documented; no automatic transition to LIVE.
