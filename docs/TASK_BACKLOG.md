# Task Backlog — Phase 1 (Global Stock Trading Agent)

> **Canonical part tracker.** This table is the source of truth for part status;
> GitHub issues are the discussion surface for each part. Update the row in the
> part's own PR and after post-merge NP validation. A merged PR is not COMPLETED —
> see the status legend. Narrative history lives in [PROGRESS.md](PROGRESS.md).
> Revised for the global-equities pivot (P01, 2026-12-27); the options-era 78-item
> backlog (decision A-23) is historical.

## Conventions

- Hierarchy: Phase → Stage (S1–S12) → Part (P01…P84 + P01b, P19b, P46b). One
  independently reviewable PR per part. Feature branches from `np`, squash-merged;
  release PRs `np`→`main` with merge commits. PR size 500–1,500 meaningful lines
  (P01 exceeds this by owner authorization; smaller is fine when complete).
- **One part active at a time.** Every part depends exclusively on previously
  completed parts. Lifecycle per part: confirm prerequisites → branch from latest
  `np` → implement approved scope only → unit/integration/failure tests → local
  validation → one PR to `np` → ChatGPT + owner review → resolve all blocking
  findings → all required CI green → owner merges → verify on `np` → mark complete →
  wait for authorization. Production promotion is a separate controlled release
  operation.
- **Status legend:** `PLANNED · BLOCKED · READY · IN_PROGRESS · PR_OPEN · CI_FAILED ·
  IN_REVIEW · CHANGES_REQUESTED · APPROVED · MERGED · NP_VALIDATION_FAILED ·
  COMPLETED · SKIPPED (decision ref)`.
- **Optional parts (A-37):** `[OPT-R]` parts may be skipped only by an explicit owner
  decision recorded in [DECISIONS.md](DECISIONS.md); their status becomes `SKIPPED`,
  never `COMPLETED` without a merged PR. No mandatory part depends on an optional
  part (validator-enforced).
- **Gated parts `[GATE]`:** blocked on an owner go/no-go decision listed in
  [DECISIONS.md](DECISIONS.md) (unresolved). A verification *prerequisite* (e.g. fee
  schedules for P32) is a blocking input listed on the part row — it does not change
  the tag. DRAFT numeric defaults never block sim/paper work — only live phases
  require approved values.
- Est. lines are planning estimates for meaningful changed lines (code + tests +
  docs), not targets to pad toward.
- Tags: `[P1]` mandatory Phase 1 · `[GATE]` owner-decision-gated · `[OPT-R]` optional
  research (value must be demonstrated against simpler alternatives) · `[LIVE]`
  future real-money phase, outside Phase 1.

## Dependency validation

The full dependency graph was validated programmatically on 2026-12-27 (topological
order, strict ordering, no cycles, no mandatory→optional dependencies):

```text
total parts: 87
tags: P1=73, GATE=6, OPT=3, LIVE=5
dependency errors: NONE; topological order valid
Phase-1 critical path (22 parts): P01 → P01b → P02 → P20 → P22 → P41 → P42 → P43
  → P44 → P46 → P46b → P50 → P55 → P59 → P60 → P61 → P62 → P63 → P65 → P66 → P67 → P71
All-incl-live critical path (25 parts): P01 → P01b → P02 → P20 → P22 → P41 → P42 → P43
  → P44 → P46 → P46b → P50 → P54 → P70 → P72 → P74 → P75 → P76 → P77 → P78 → P79 → P80
  → P81 → P83 → P84
```

Validation runs in CI (inside the required `governance` job) via
`python3 scripts/backlog_validator.py docs/TASK_BACKLOG.md`, which parses this
document and validates it against the canonical approved manifest
(`APPROVED_GRAPH` in the validator: every part ID, governance tag, stage and
prerequisite edge, bound by a deterministic sha256 fingerprint) and cross-checks
the mandatory block above (counts; declared path lengths vs declared chains vs
computed chains). Positive and negative unit tests live in
`tests/py/test_backlog_validator.py`. Progress-status and prose edits never move
the fingerprint; any roadmap change requires an explicitly reviewed amendment PR
updating this document and the manifest together. When several chains share the
maximum length (a genuine tie exists after the P01b insertion), the canonical
chain is the validator's deterministic choice: first maximal-depth predecessor in
each part's dependency-list order.

## Phase 1 exit criteria (P79)

Phase 1 exits only when **every mandatory `[P1]` Phase 1 part — including P01b,
P71 (learning feedback integration) and P73 (operational reports) — is COMPLETED.**
A mandatory requirement may be replaced only by a **documented, owner-approved
replacement or formal scope amendment recorded in [DECISIONS.md](DECISIONS.md)** —
mandatory functionality and safety requirements are never silently waived or skipped.
Decision-gated `[GATE]` parts must be COMPLETED or resolved by an explicit recorded
owner decision; the gates that paper trading depends on (P30 real data, P32's
fee-verification prerequisite, P68/P69 adapters) must resolve affirmatively, since
real-data autonomous paper trading is the Phase 1 deliverable. Every `[OPT-R]` part
must be COMPLETED or SKIPPED by recorded decision. Exit implies nothing about
profitability.

## Supersession map (options-era → pivot backlog)

| Old ID | New ID / disposition |
|---|---|
| M1.T1.S1–S4 | **Implemented & merged** (PRs #5, #7; NP-validated green on `1c19a6f`) — COMPLETED |
| M1.T2.S1 → P02 (multi-currency) · M1.T2.S2 → P03 (equity-shaped) · M1.T3.S1 → P04 · M1.T3.S2 → P05 (absorbs M4.T3.S1 WAL intent) · M1.T4.S1a → P06 · M1.T4.S1b → P07 · M1.T4.S2 → P08 | carried |
| M2.T1.S1 → P20 (two markets, PIT universes) · M2.T1.S2a → P21 (repositioned decision gate) · M2.T1.S2b → P22 · M2.T2.S1 → P23 · M2.T2.S2 → P24 · M2.T2.S3 → P25 · M2.T3.S1 → P26 (chain → equity depth) · M2.T3.S2 → P27 · M2.T4.S1 → P28 (adjusted + raw prices) · M2.T4.S2 → P29 · M2.T4.S3 → P30 | carried/revised |
| M3.T1.S1–S3 (options pricing/Greeks/IV) | **REMOVED — obsolete (A-29)** |
| M3.T2.S1 → P38 · M3.T2.S2 → P39 (selection → P58) · M3.T3.S1 → P34 · M3.T3.S2 → P31 · M3.T3.S3 → P32 (+FX cost) · M3.T3.S4 → P09 (+P10, P11 absorb settlement/FX) · M3.T4.S1 → P35 · M3.T4.S2 → P36 · M3.T4.S3 → P37 | carried/revised |
| M4.T1.S1 → P14 · M4.T1.S2 → P15 (margin → cash/settled-cash funding) · M4.T1.S3 (multi-leg/Greeks) → **REMOVED** · M4.T1.S4 → P16 · M4.T2.S1 → P12 · M4.T2.S2 → P13 · M4.T2.S3 (multi-leg execution) → **REMOVED** · M4.T3.S1 → merged into P05/P13/P33 · M4.T3.S2 → P33 · M4.T3.S3 → P16 (force-flat → overnight policy, A-32) · M4.T4.S1 → P17 · M4.T4.S2 → P78 | carried/revised |
| M5.T1.S1 → P41 · M5.T1.S2 → P42 · M5.T1.S3 → P43 · M5.T1.S4 → P44 · M5.T2.S1 → P46 · M5.T2.S2 → P48 + P50 + P51 (framework + two agents, A-30) · M5.T2.S3 → P47 · M5.T3.S1+S4a → P18 · M5.T3.S2 → P64 (penalty half → P18) · M5.T3.S3 → P18 · M5.T3.S4b → P19 · M5.T4.S1 → P64 | carried/split |
| M6.T1.S1 → P59 + P19b (store split: minimal early, learning features later, R2) · M6.T1.S2 → P60 · M6.T2.S1 → P61 · M6.T2.S2 → P62 · M6.T2.S3 → P63 · M6.T3.S1 → P64 · M6.T3.S2 → P65 · M6.T4.S1 → P66 · M6.T4.S2 → P67 | carried/revised |
| M7.T1.S1 → P68 · M7.T1.S2 → P70 · M7.T1.S3 → P71 · M7.T2.S1 → P72 · M7.T2.S2 → P73 · M7.T2.S3 → P74 · M7.T3.S1 → P75 · M7.T3.S2 → P76 · M7.T4.S1 → P77 · M7.T4.S2 → P79 | carried |
| *(new, no old ID)* | P01b, P10, P11, P19b, P45, P46b, P49, P52, P53, P54, P55, P56, P57, P58, P69, P80–P84 |

---

## S1 — Architecture revision

*Stage standard: documentation only; no application code; all contradictions with the
options-era design resolved or marked historical.*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P01 | Docs-only architecture revision (all authoritative docs; provider/data feasibility annex → `docs/PROVIDER_ANNEX.md`; checkpoint taxonomy + worked INR/USD reconciliation; research-integrity standards; delivery-semantics corrections; this backlog) | — | 1,500–3,500 | COMPLETED |
| P01b | **Single final pre-implementation PR (review R8):** repository backlog-dependency-validator script + CI integration (topological order, strict ordering, no mandatory→optional deps, critical paths — inside the required `governance` job) + remaining essential engineering-governance preparation (required-checks confirmation list for the NP/PROD rulesets; governance residue). No further standalone planning PRs before P02 | P01 | 150–350 | COMPLETED |

## S2 — Engineering foundation (completion)

*Stage standard: deterministic under controlled inputs; replay reproduces state; LIVE
impossible; no network/broker/LLM anywhere; sanitizers clean.*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P02 | Multi-currency domain value types: per-currency fixed-point Money (scale-integer, no floats), Price, Quantity, Timestamp, IDs, CurrencyCode, explicit Conversion record; overflow/rounding policy. Out: conversion sources (P11). Reuse: supersedes M1.T2.S1. Tests: property tests (rounding/overflow), mixed-currency arithmetic rejected. Safety: money cannot silently mix currencies. Accept: golden arithmetic vectors; sanitizers clean. **Sequencing: must not begin before P01b is merged and verified on `np` (review R6)** | P01b | 700–1,000 | COMPLETED |
| P03 | Protobuf contracts (equity/multi-currency shaped, ~16+ classes incl. CorporateAction, SettlementState, FXMark, DecisionExperienceRecord, IntelligenceExchange, ThesisRecord, Correction, RewardEvent, RiskViolation); versioning; unknown versions rejected; C++/Python codegen; golden round-trip | P02 | 500–900 | PR_OPEN |
| P04 | Clock + event engine: injectable real/sim clocks, canonical ordering, single-writer loop, bounded queues; wall-clock reads banned outside clock module (CI-enforced). Reuse: M1.T3.S1 | P02 | 700–1,000 | PLANNED |
| P05 | Event journal + replay: JSONL behind abstraction, sequence numbers, checksums, partial-write/corruption detection, durable-write boundaries, checkpoint semantics, deterministic replay; tail-event limitation documented (absorbs M4.T3.S1 WAL intent) | P04 | 800–1,200 | PLANNED |
| P06 | Typed config + manifest hashing: risk, reward, sessions (×2 markets), currencies, universe configs; version hashing recorded with every decision; agent cannot write config | P02 | 600–900 | PLANNED |
| P07 | Gateway + default-deny risk skeleton: proposal intake (expiry, duplicate rejection), typed risk-verdict interface, default-deny, simulation-only mode. Reuse: M1.T4.S1b | P03, P06 | 600–800 | PLANNED |
| P08 | Watchdog skeleton + E2E replay demo: standalone binary, heartbeat supervision, persistent kill state, owner alerting; synthetic event generator; mock strategy; E2E demo from clean checkout. Reuse: M1.T4.S2 | P05, P07 | 700–1,000 | PLANNED |

## S3 — Financial accounting and independent safety core

*Stage standard: every money path fixed-point; fail-closed on missing/stale state; no
double-counting; limits config-owned (DRAFT values until owner approval).*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P09 | Portfolio accounting core: multi-currency positions, cash ledgers, equity computation, conservative marking, journal checkpoint events (4-level taxonomy, A-34) defined + emitted. Reuse: absorbs accounting intent of M3.T3.S4. Tests: golden scenarios; REWARD_DESIGN worked example as unit test. Safety: unpriceable position → conservative mark or fail-closed. Accept: replay reproduces equity bit-exactly | P02, P04, P05 | 800–1,200 | PLANNED |
| P10 | Corporate actions + settlement ledger: splits, dividends (+receivables), T+1 settlement both markets, settlement-pending and corp-action-pending states. Safety: unverified corporate action freezes the instrument. Accept: deterministic adjustment from calendar events | P09 | 600–900 | PLANNED |
| P11 | FX valuation two planes (A-33): accounting FX from pinned daily reference (availability timestamp); risk FX freshest validated + staleness bound + fail-closed; FX P&L attribution separate; no double-count with equity delta | P09 | 500–800 | PLANNED |
| P12 | Order state machine: lifecycle incl. abnormal (partial, UNKNOWN, rejected, expired); invalid transitions impossible. Reuse: M4.T2.S1. Semantics (A-35): UNKNOWN state blocks the instrument; recovery = reconcile with broker; no exact-recovery claims | P03, P09 | 600–900 | PLANNED |
| P13 | Idempotency + execution coordination: intents journaled pre-submission, durable dedup, timeout → UNKNOWN → query-reconcile-decide (never blind retry), rate-limit hooks. Reuse: M4.T2.S2 | P12 | 500–800 | PLANNED |
| P14 | Risk policy framework: typed policies (allowlists, position/exposure caps, loss halts, session/freshness checks), reason codes, default-deny, hooks for correlation buckets (P56) + currency caps (P11). Reuse: M4.T1.S1 + equity/overnight semantics | P07, P09 | 500–800 | PLANNED |
| P15 | Capital reservation + funding checks: concurrency-safe reservation, per-market + consolidated exposure, cash + US settled-cash funding checks (no leverage; margin modelling removed, A-31). Reuse: M4.T1.S2 concurrency design | P10, P14 | 700–1,000 | PLANNED |
| P16 | Loss limits + overnight holding policy + ladder (A-32): per-trade/daily/weekly halts; per-position stop policy (broker-side where supported; never guaranteed); portfolio drawdown halt; per-market entry cutoffs; escalation when exits cannot fill; staged ladder with demotion/halt. Reuse: M4.T1.S4 + M4.T3.S3 revised. Safety: halts block entries, never validated exits | P15 | 600–900 | PLANNED |
| P17 | Kill-state + dependency health: watchdog kill wired into risk (persistent until owner clears); feed/broker/journal health gates entries. Reuse: M4.T4.S1. Safety: availability never outranks safety | P08, P14 | 500–800 | PLANNED |
| P18 | Canonical reward engine (A-34): checkpoint-based portfolio-scoped reward, INR-consolidated, deposits/withdrawals excluded, drawdown/exposure/violation penalties, versioned persistence (config hash + input refs); weekend/holiday/correction behaviour; reward failure never blocks emergency risk management. Reuse: M5.T3.S1+S4a + penalty half of S2 | P06, P09, P11, P14 | 700–1,000 | PLANNED |
| P19 | Reward golden vectors + Python recomputation: offline recomputation from journal; C++↔Python golden equivalence. Reuse: M5.T3.S4b | P18 | 500–800 | PLANNED |
| P19b | Experience contract + minimal rebuildable store (review R2): DecisionExperienceRecord schema; minimal DuckDB projection + read API over existing journal events; rebuild determinism; read API consumed by agents | P05, P18 | 400–700 | PLANNED |

## S4 — Market data infrastructure

*Stage standard: point-in-time correctness; dual timestamps; quality flags; no
leakage; provider-neutral until the owner approves a real provider.*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P20 | Instrument master + calendars: two-market metadata (tick/lot/sector/factor seeds), NSE+US session calendars (holidays, half-days, DST), corporate-action calendar hooks; **PIT universe membership, delisted securities retained, survivorship-bias prevention** (review R7). Safety: unknown instrument → default-deny. Accept: 2025–2027 calendars validated against published exchange lists | P02 | 600–900 | PLANNED |
| P21 | **Provider decision gate** `[GATE]`: owner decision on paid providers (market data, news, FX reference) informed by `docs/PROVIDER_ANNEX.md`; gates P30 + optional paid enrichments only | P01 | 100–250 | PLANNED |
| P22 | Provider-neutral interfaces + synthetic provider (deterministic scenarios); **not blocked by paid-provider decisions** (A-39). Reuse: M2.T1.S2b | P20 | 400–700 | PLANNED |
| P23 | Ingestion + normalization: async input, dual timestamps (exchange + receive), bounded queues, latency metrics; latency budgets recorded in DECISIONS. Reuse: M2.T2.S1 | P22 | 500–800 | PLANNED |
| P24 | Validation + resequencing: invalid/duplicate/out-of-order/gap/staleness with quality flags; stale flags propagate to risk. Reuse: M2.T2.S2 | P23 | 500–800 | PLANNED |
| P25 | Streaming connectivity + recovery: WebSocket abstraction, heartbeat, backoff, backpressure, reconnect without silent loss. Reuse: M2.T2.S3 | P24 | 600–900 | PLANNED |
| P26 | Snapshots + depth: consistent equity quote/depth snapshots, explicit missing fields. Reuse: M2.T3.S1 revised (options chain → equity depth) | P24 | 600–900 | PLANNED |
| P27 | Bars + features: OHLCV at configurable intervals, warm-up, no leakage. Reuse: M2.T3.S2 | P26 | 500–800 | PLANNED |
| P28 | Persistence: Parquet + DuckDB, partitioning, dataset versioning, quality reports; **corporate-action-adjusted AND original unadjusted prices; publication/availability timestamps** (R7) | P27 | 500–800 | PLANNED |
| P29 | Historical replay engine: virtual clock, deterministic scheduling, both markets' session boundaries; replay = production code path. Reuse: M2.T4.S2 | P28 | 600–900 | PLANNED |
| P30 | Real provider integration `[GATE]`: approved provider(s), feed validation/load/recovery chaos drills; 1-week soak with quality report | P21, P25, P29 | 400–700 | PLANNED |

## S5 — Simulation and historical backtesting

*Stage standard: fills never guaranteed; costs counted exactly once; backtests reuse
production components (no second execution path).*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P31 | Simulated fills + paper-broker simulator: deterministic partial fills, latency, liquidity-aware rejection. Reuse: M3.T3.S2; becomes reconciliation counterparty + P68/P69 basis. Safety: same contracts as a real adapter | P12, P13, P26 | 600–900 | PLANNED |
| P32 | Costs + slippage `[P1]` — prerequisite: owner-verified fee schedules (DECISIONS unresolved, K-14): versioned models from **verified official schedules** (brokerage, STT, exchange, SEBI, stamp, GST, SEC/TAF; FX conversion cost); single-count guarantee. Safety: unknown fee → conservative default + flag. A verification *prerequisite* is a blocking input on the part row, not a GATE tag — GATE marks owner go/no-go decisions (review R6) | P31 | 500–800 | PLANNED |
| P33 | Reconciliation + restart recovery: broker-as-truth reconcile of orders/positions/fills; journal authoritative for internal events only (A-35); startup gates block exposure until reconciled. Reuse: M4.T3.S2 | P31, P05 | 700–1,000 | PLANNED |
| P34 | Strategy interface + simple baselines: strategy interface, dependency registry, HOLD/STAY_FLAT + one explainable baseline. Reuse: M3.T3.S1 (moved before backtester) | P03, P27 | 600–900 | PLANNED |
| P35 | Event-driven backtester: reuses production execution/accounting/reward; experiment config; chronological evaluation. Reuse: M3.T4.S1 | P29, P31, P32, P34 | 700–1,000 | PLANNED |
| P36 | Performance metrics: return/drawdown/risk-adjusted/turnover/cost-share; independently verified references; small-sample caveats. Reuse: M3.T4.S2 | P35 | 500–800 | PLANNED |
| P37 | Research validation harness: chronological splits, walk-forward, leakage detection, failed-experiment reporting; **transaction-cost-aware benchmarks; sealed touched-once OOS set** (R7). Reuse: M3.T4.S3 | P36 | 500–800 | PLANNED |

## S6 — Quantitative strategy baselines

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P38 | Statistical features + volatility: point-in-time features, warm-up correctness. Reuse: M3.T2.S1 revised to equities | P27, P28 | 500–800 | PLANNED |
| P39 | Liquidity + regime analysis: spread/depth/turnover metrics; simple regime classification (trend/vol baselines first). Reuse: M3.T2.S2 (selection deferred to P58) | P38 | 500–800 | PLANNED |
| P40 | Feature-driven baseline strategies: 2–3 explainable equity baselines validated through the P35–P37 harness vs P34 baselines. Accept: honest results — if none beat the simple baseline, it stays (A-14) | P34, P37, P38, P39 | 600–900 | PLANNED |

## S7 — News and shared intelligence

*Stage standard: provenance + publication/availability timestamps; untrusted input
(injection-resistant); decision-time-only; LLM never sees credentials or orders.*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P41 | News provider infrastructure: provider abstraction, provenance persistence; initial sources SEC EDGAR + NSE/BSE announcements (free/official; paid APIs = separate optional decision, A-39). Reuse: M5.T1.S1 | P22 | 400–700 | PLANNED |
| P42 | News processing + normalization: dedup, classification, entity relevance, validity windows, calendar mapping, rumour-vs-confirmed; publication + availability timestamps. Reuse: M5.T1.S2 | P41 | 500–800 | PLANNED |
| P43 | LLM provider + structured extraction `[GATE]`: provider abstraction, schema-constrained outputs, error handling, per-cycle cost/rate budgets, tiered models (cheap triage → strong shortlist). Reuse: M5.T1.S3 | P42 | 600–900 | PLANNED |
| P44 | News safety + calibration: prompt-injection suite, hallucination evaluation, confidence calibration. Reuse: M5.T1.S4. Accept: adversarial fixtures cannot propagate instructions | P43 | 400–700 | PLANNED |
| P45 | Knowledge graph v1 + FX/macro reference ingestion: entity/relation tables (DuckDB), entity resolution v1, pinned FX-reference ingestion; KG advises, owner-versioned config decides. Optional depth (multi-hop) only if v1 shows retrieval value. Accept: US event → Indian entity mapping on 20 goldens | P20, P42 | 500–900 | PLANNED |
| P46 | Cross-market signal fusion: decision-time-only views, validity handling, second-order propagation (US↔India). Reuse: M5.T2.S1 revised | P44, P45 | 500–800 | PLANNED |
| P46b | Inter-agent intelligence exchange contracts + shared store (review R3): exchange event schema (findings, signals, hypotheses, analyses), provenance-stamped publish/read protocol, versioning, expiry; structured events only — never chat | P46 | 400–700 | PLANNED |

## S8 — Autonomous India and US agents

*Stage standard (A-30): genuine autonomous researchers — multi-step planning,
approved tools, hypotheses, mandatory single-pass structured self-challenge,
experience-informed reasoning, position/thesis monitoring; zero financial authority;
per-agent cost/rate budgets enforced; every prompt + tool I/O logged.*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P47 | Acked agent↔engine messaging (A-35): ZeroMQ critical channel; correlation IDs, sequence, expiry, duplicate rejection; **at-least-once with idempotent processing + durable dedup; unacked = UNKNOWN → correlation query → reconcile; never "not submitted"**. Reuse: M5.T2.S3 | P03, P07 | 700–1,000 | PLANNED |
| P48 | Agent framework: agentic loop (plan → tools → evidence → hypothesis → self-challenge → sized proposal BUY/SELL/HOLD/REDUCE/STAY_FLAT); allowlisted tool registry (no getattr/eval on model output); experience read access; budget enforcement; structured-output validation; full audit logging; LLM outputs recorded as artifacts for deterministic replay (no regeneration claim). Expands M5.T2.S2 per A-30 | P43, P44, P47, P19b | 800–1,200 | PLANNED |
| P49 | Approved research tools: screening, event/filing lookup, fundamentals, backtest/experience queries, KG queries — allowlisted, rate-limited, logged; read-only; no order-placement tool exists. Accept: unlisted tools provably uninvokable | P48, P19b | 500–800 | PLANNED |
| P50 | India agent: NSE/BSE context, universe handling, INR sizing proposals, session behaviour, US→India signal consumption. Accept: end-to-end decision trace on a replayed day | P46, P46b, P48, P49 | 600–1,000 | PLANNED |
| P51 | US agent: US context, USD side, US-calendar behaviour, India→US signal consumption | P46, P46b, P48, P49 | 600–1,000 | PLANNED |
| P52 | Thesis monitoring + position surveillance: per-position hypothesis records (thesis, horizon, invalidation conditions), validity checks, re-evaluation triggers → proposals. Safety: monitoring proposes, never executes | P48, P09, P19b | 500–800 | PLANNED |
| P53 | Bull/bear debate `[OPT-R]`: structured multi-role analysis for high-impact proposals; diagnostic-only. Accept: kept only if it measurably beats P48's single-pass self-challenge | P48 | 400–700 | PLANNED |

## S9 — Global portfolio management and collaboration

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P54 | Global portfolio manager: consolidated view, per-market risk budgets, proposal prioritization, single submission path into risk. Safety: agents cannot allocate overlapping risk; no bypass path (structural, tested) | P50, P51, P14, P15 | 700–1,000 | PLANNED |
| P55 | Inter-agent collaboration workflows: consume P46b exchange events in real decisions; collaboration-quality event emission for P64; provenance enforced in consumption | P46b, P50, P51 | 400–700 | PLANNED |
| P56 | Correlation/factor exposure policies: owner-versioned bucket config (KG proposes, owner disposes); cross-market concentration enforcement. Accept: correlated-pair over-concentration provably blocked | P14, P45 | 400–700 | PLANNED |
| P57 | Shadow portfolio `[OPT-R]`: simulated portfolios for alternative strategies + rejected opportunities on production sim components; simulated P&L tagged, never canonical | P35, P54 | 500–900 | PLANNED |
| P58 | Regime-aware dynamic strategy selection `[OPT-R]`: evidence-gated allocation across validated strategies. Accept: must beat best single strategy OOS or stay off | P39, P40, P54 | 500–800 | PLANNED |

## S10 — Experience, rewards and learning

*Stage standard: experiences from authoritative events (incl. rejected/HOLD); no
future information in training; simpler methods first (A-14); negative results
retained; promotion requires evidence + owner approval.*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P59 | Learning experience features: episode construction, cross-market features, inter-agent consumption features on the P19b store; dataset versioning support | P19b, P55 | 500–800 | PLANNED |
| P60 | Training dataset validation: chronological splits, leakage detection, quality reports | P59 | 400–700 | PLANNED |
| P61 | Trading environment (Gymnasium-compatible): reuses authoritative calculations; seed-reproducible. Reuse: M6.T2.S1 | P60, P35 | 700–1,000 | PLANNED |
| P62 | Offline training pipeline: configs, seeds, checkpoints, metrics, resource controls. Reuse: M6.T2.S2 | P61 | 500–800 | PLANNED |
| P63 | Algorithm ladder + selection: statistical → supervised → bandit → RL, evidence-based (A-14). Accept: "no learning beats baselines" is an acceptable outcome | P62 | 500–800 | PLANNED |
| P64 | Diagnostic scoring + anti-Goodhart + intelligence evaluation: task-quality, calibration, collaboration-quality scores (weight 0, A-09); reward-sensitivity/hacking tests; baseline-vs-news-enhanced evaluation. Reuse: M5.T3.S2 + M6.T3.S1 + M5.T4.S1 | P59, P55 | 500–900 | PLANNED |
| P65 | OOS + stress evaluation: walk-forward, regime coverage, tail risk, degradation; promotion-dossier format. Reuse: M6.T3.S2 | P63 | 500–800 | PLANNED |
| P66 | Model registry + champion-challenger: versioning, lineage, approval states; **diagnostic evaluation (P64) required evidence** (review correction 3). Reuse: M6.T4.S1. Safety: unapproved models cannot activate | P64, P65 | 500–800 | PLANNED |
| P67 | Policy integration + challenger shadow-eval + rollback: safe inference, input validation, restore; **minimal challenger shadow-eval infrastructure mandatory** (run challenger vs champion on replayed/paper streams; no activation without owner approval) — advanced shadow research remains optional (P57; review R1). Reuse: M6.T4.S2 | P66 | 600–900 | PLANNED |

## S11 — Paper trading and operational reliability

*Stage standard: real-time inputs, simulated fills, no real orders; complete
traceability; controls cannot bypass risk; deployment uses exact validated
artifacts; LIVE stays disabled.*

| ID | Part | Deps | Est. lines | Status |
|---|---|---|---|---|
| P68 | India paper adapter `[GATE]`: live data + simulated fills (or broker paper API if the gate provides one); reconciliation. Reuse: M7.T1.S1. Safety: mode-checked — real orders impossible | P10, P31, P32, P33, P30 | 600–900 | PLANNED |
| P69 | US paper adapter `[GATE]`: as P68 for US (Alpaca paper candidate; India onboarding verified in the gate). | P10, P31, P32, P33, P30 | 500–900 | PLANNED |
| P70 | Multi-market session orchestration: sequential IST sessions, startup gates, overnight carry, shutdown; thesis monitoring in the loop; **kill-state integration (P17) and cost modelling (P32) prerequisites** (review correction 3). Reuse: M7.T1.S2 revised | P16, P17, P52, P54, P56, P68, P69 | 700–1,000 | PLANNED |
| P71 | Learning feedback integration: decision → reward → projection → candidate training → promotion controls, live in paper. Reuse: M7.T1.S3 | P67, P70 | 500–800 | PLANNED |
| P72 | Metrics + alerting: Prometheus + structured logs, no sensitive exposure; alerting covers the 19:00–02:30 IST window. Reuse: M7.T2.S1 | P70 | 500–800 | PLANNED |
| P73 | Operational reports: equity, P&L, drawdown, positions, points, model version, health; CLI/HTML; reconciles with journal. Reuse: M7.T2.S2 | P72 | 200–400 | PLANNED |
| P74 | Controls + runbooks: halt/resume, emergency stop, restart recovery, escalation (every alert has a runbook). Reuse: M7.T2.S3 | P72 | 400–700 | PLANNED |
| P75 | Containerization: reproducible builds, digest artifacts, health checks, no embedded secrets. Reuse: M7.T3.S1 | P74 | 500–800 | PLANNED |
| P76 | Authorized VPS + CD `[GATE]`: NP/PROD isolation, CI-gated NP, approval-gated PROD, digest rollback. Reuse: M7.T3.S2 + A-17/A-18/A-20. Safety: deployment never activates live trading | P75 | 500–800 | PLANNED |
| P77 | Performance, stress + recovery testing: bursts, saturation, soak, kill drills. Reuse: M7.T4.S1 | P76 | 500–800 | PLANNED |
| P78 | End-to-end failure injection: the FAILURE_HANDLING matrix as executable scenarios (crashes, journal failure, duplicates, stale data, disconnects, FX staleness, corp-action freezes) with open overnight positions. Reuse: M4.T4.S2 moved here | P77 | 600–900 | PLANNED |
| P79 | Extended paper trading + Phase 1 exit review: both markets, evidence gathering, honest exit report per PROJECT_SPEC §11 (exit requires all mandatory parts COMPLETED — incl. P01b, P71, P73 — and gated parts resolved by recorded decision; no silent waivers). Reuse: M7.T4.S2 | P78 | 200–400 | PLANNED |

## S12 — Future controlled live trading `[LIVE]` — outside Phase 1

*Stage standard (A-38): each part separately reviewable and owner-authorized; no
implementation, merge or deployment activates real-money trading automatically;
execution-safety testing stays simulated/sandboxed unless a separate explicit
narrowly scoped owner authorization states otherwise.*

| ID | Part | Deps | Status |
|---|---|---|---|
| P80 | Live-trading authorization package `[GATE]`: SEBI retail-algo path, US broker eligibility, tax/CA review, LRS/TCS funding, verified costs (FX drag, fees), capital limits | P79 | PLANNED |
| P81 | India live broker integration + SEBI compliance `[GATE]`: order tagging, exchange registration, static IP, rate limits, settlement/corp-action live semantics | P80 | PLANNED |
| P82 | US live broker integration + US compliance `[GATE]`: PDT/settled-cash live enforcement, verified fee schedule | P80 | PLANNED |
| P83 | Execution safety testing `[GATE]`: kill and reconciliation drills; **simulated/sandboxed only — no real-money smoke test without a separate explicit narrowly scoped owner authorization** | P81, P82 | PLANNED |
| P84 | Explicit owner authorization + limited-capital activation under the ladder `[GATE]` | P83 | PLANNED |

---

## Counting

**87 parts:** 73 mandatory `[P1]` + 6 decision-gated `[GATE]` (P21, P30, P43, P68,
P69, P76) + 3 optional `[OPT-R]` (P53, P57, P58) + 5 future live `[LIVE]` (P80–P84).
Phase 1 = 82 parts (P01–P79 + P01b, P19b, P46b). P32 is mandatory with a blocking
verification prerequisite (owner-verified fee schedules), not a GATE part — tags,
dependency declarations and gates are kept consistent and validator-checked (review
R6). Supersedes the options-era 78-item backlog (A-23, historical). Aggregate size ≈
46,000–72,000 meaningful lines (planning estimate; P01 exempt from the size
guideline).
