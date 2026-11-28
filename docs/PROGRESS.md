# Progress Log

> Dated narrative. Canonical subtask status: [TASK_BACKLOG.md](TASK_BACKLOG.md).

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

- **Milestone:** M1 — Engineering Foundation.
- **Subtask:** M1.T1.S1 — Project charter, repository foundation and governance docs —
  IN_PROGRESS (issue #4, branch `docs/m1-t1-s1-project-foundation`).
- Next pending: M1.T1.S2 (C++ build foundation), M1.T1.S3 (Python foundation),
  M1.T1.S4 (CI + security checks), then M1.T2 value types and contracts.

## 2026-11-28 — M1.T1 combined infrastructure (S2+S3+S4)

- Issue #4 closed after PR #5 merge + NP validation (governance CI green on `np` at
  `3b8bb0d`).
- **In progress:** combined M1.T1.S2+S3+S4 on `feat/m1-t1-engineering-foundation`
  (parent issue #6; owner-approved single-PR exception, A-24): C++20 CMake presets +
  GoogleTest v1.17.0 + sanitizer profiles; uv/Python 3.12 + pytest/ruff/mypy-strict;
  CI extension (build, sanitizers, quality, tests, actionlint, shellcheck, gitleaks).
- Public-PyPI pin added project-locally after discovering the machine-level uv config
  routes to employer artifactory (A-28; token rotation recommended to owner).
- Commit identity switched to repo-local GitHub noreply (A-26).

## Blockers (owner decisions — none block M1.T1)

Historical options data provider + budget; live data/broker verification (Groww
candidate); news provider; LLM provider + personal key/budget; fee schedule
verification; capital/ladder/loss-limit values; final reward coefficients; RL algorithm;
repo visibility trade-off; latency budgets. See [DECISIONS.md](DECISIONS.md) (unresolved).
