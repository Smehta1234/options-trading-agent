# Progress Log

> Dated narrative. Canonical part status: [TASK_BACKLOG.md](TASK_BACKLOG.md).
> Entries before 2026-12-27 use options-era milestone identifiers (historical record;
> see the supersession map in TASK_BACKLOG).

## 2026-12-30 — P02 merged; P03 PR_OPEN

- **P02 merged and NP-validated:** PR #10 merged into `np` by the owner at
  `a92df3b` (2026-12-29T14:27Z); both CI and the NP CD stub green on the merge
  SHA. Tracker row updated to COMPLETED (this PR).
- **P03 PR_OPEN** (branch `feat/p03-protobuf-contracts`, one PR to `np`):
  versioned C++/Python protobuf contracts — `contracts/proto/` (6 schemas,
  30 payload types across the three delivery classes), envelope V1 wire
  contract, contract-boundary validation in both languages with identical rule
  ids, 74 dependency-free golden fixtures (hand-encoded wire format),
  byte-exact cross-language round trips via `agota_contracts_xlang` in the
  integration-smoke job. Pinned protobuf v37.1 (C++/protoc via FetchContent,
  official source) + Python protobuf==7.37.1 (same release line).
- `RewardEvent` points representation documented: signed int64 micro-points at
  10⁻⁶ points; no coefficients finalized (P18 owns computation).

## 2026-12-29 — P01b merged; P02 in review

- **P01b COMPLETED:** merged to `np` (PR #9, merge commit `8134871`); NP validation
  green (CI + NP CD stub `success` on `8134871`). Review rounds R1–R5 plus two final
  issues resolved in-PR: mandatory declared validation block, `APPROVED_GRAPH`
  manifest + sha256 fingerprint binding, clean CLI failure paths, stage-strict table
  shape validation (S1–S11 five columns, S12 four).
- **Rulesets updated by explicit owner authorization:** NP Protection (28288369) and
  PROD Protection (28288565) now require all eight CI checks; API read-back verified
  (K-01 resolved).
- **P02 PR_OPEN** (branch `feat/p02-domain-types`, PR #10): multi-currency domain
  value types in C++20 — CurrencyCode (central scale table), fixed-point Money
  (int64 minor units, no floats), non-negative Price/Quantity (10^-6), checked
  notional on a 128-bit wide intermediate, shared RoundingMode policy, checked
  arithmetic, Timestamp, seven tag-typed validated IDs, explicit CurrencyConversion
  record. Golden vectors computed with an independent exact reference; boundary,
  failure and deterministic property tests included.

## 2026-12-27 — P01 merged; P01b pre-implementation setup

- **P01 COMPLETED:** docs-only architecture revision merged to `np` (PR #8, merge
  commit `ffd90ab`); NP validation green (CI + NP CD stub `success` on `ffd90ab`).
  All three review rounds resolved in-PR; `docs/PROVIDER_ANNEX.md` added with
  retrieved authoritative evidence (SEC EDGAR, FINRA settled-funds/T+1, RBI daily
  reference rate) and provisional labels elsewhere.
- **P01b IN_PROGRESS** (branch `chore/p01b-pre-implementation`): backlog dependency
  validator (`scripts/backlog_validator.py`) with positive/negative pytest coverage,
  integrated into the required `governance` CI job (no new required-check name);
  validator caught and fixed a real tie in the all-inclusive critical path (P01b
  insertion made the P54 route equal-length to the P68 route — canonical chain
  updated deterministically); governance residue: pyproject description de-optioned,
  stale references swept, required-checks configuration list prepared for the owner.

## 2026-12-27 — Project pivot; P01 architecture revision

- **Pivot approved** (owner + principal architect; decision A-29): options trading out
  of initial scope → Autonomous Global Stock Trading Agent (India NSE/BSE + US
  NYSE/NASDAQ equities), long-only cash-funded, two autonomous agents + shared
  intelligence, multi-day holding allowed (A-32 supersedes A-02/force-flat).
- Architecture discussed and reviewed across three rounds (2026-12-26 discussion
  report; 2026-12-27 review response + resolution report). Backlog re-planned:
  **87 parts** (73 mandatory, 6 decision-gated, 3 optional, 5 future live; A-36),
  dependency-graph validated programmatically (no errors; Phase-1 critical path 21
  parts).
- **P01** (docs-only architecture revision, branch `docs/p01-architecture-revision`):
  all authoritative docs revised; provider/data feasibility annex included
  (investigation only); reward worked example corrected (1 pt per ₹100; INR+USD
  reconciliation); delivery-semantics corrections (A-35); supersession of options-era
  decisions recorded.

## 2026-11-28 — M0 complete; M1 started

- PR #1 `chore(M0): establish repository governance and bootstrap CI` — squash-merged
  to `np` (merge commit `68d5240`): PR/issue templates, `.gitignore`,
  `docs/DEVELOPMENT.md`, `ci.yml` governance checks.
- PR #2 `feat(ci): M0 CD pipeline stubs (np/prod/rollback) + CD process docs` — reviewed
  (P1×2, P2×4 findings), fixes applied at `e059683`, governance CI green, merged to
  `np` (merge commit `c531597`): three **non-deploying** CD stubs,
  `docs/CD_PROCESS.md`, GitHub environments `np`/`prod` with branch policies.
- Release PR #3 `release(M0): engineering infrastructure and development governance` —
  merge-commit promotion `np`→`main`, merge commit `ade4a0e`.
- Branch protection: NP/PROD rulesets active (PRs required, force-push/deletion
  blocked, conversation resolution, `governance` check required, 0 approvals — single
  identity, no bypass actors).
- Local project records (original charter prompt, architecture reviews) preserved;
  sanitized review record committed under `docs/reviews/`.

## Current

- **Stage:** S2 — Engineering foundation. **Part:** P03 — PR_OPEN (branch
  `feat/p03-protobuf-contracts`).
- P01/P01b/P02 all merged and NP-validated (`ffd90ab`, `8134871`, `a92df3b`).
- Next pending: P03 review (ChatGPT independent testing) → all eight required
  CI checks green → owner merges → NP validation → then P04 authorization.

## 2026-11-28 — M1.T1 combined infrastructure (S2+S3+S4)

- Issue #4 closed after PR #5 merge + NP validation (governance CI green on `np` at
  `3b8bb0d`).
- **Merged and NP-validated:** combined M1.T1.S2+S3+S4 via **PR #7** (branch
  `feat/m1-t1-engineering-foundation`, squash head `759750b`, merge commit `1c19a6f`
  on `np`; parent issue #6; owner-approved single-PR exception, A-24): C++20 CMake
  presets + GoogleTest v1.17.0 + sanitizer profiles; uv/Python 3.12 +
  pytest/ruff/mypy-strict; CI extension to 8 jobs (build, sanitizers, quality, tests,
  integration smoke, workflow validation, secret scanning, governance). CI green on
  `np` at `1c19a6f` (verified 2026-12-27).
- Dependency index isolation enforced project-locally (A-28); verification via
  `scripts/check_python_env.sh`.
- Commit identity switched to repo-local GitHub noreply (A-26).

## Blockers (owner decisions — none block M1.T1)

Historical options data provider + budget; live data/broker verification (Groww
candidate); news provider; LLM provider + personal key/budget; fee schedule
verification; capital/ladder/loss-limit values; final reward coefficients; RL algorithm;
repo visibility trade-off; latency budgets. See [DECISIONS.md](DECISIONS.md) (unresolved).
