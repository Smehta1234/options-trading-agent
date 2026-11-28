# CD process — environments, promotion, rollback, secrets

Companion to [DEVELOPMENT.md](DEVELOPMENT.md), which covers branch workflow,
governance and review roles. This document describes the deployment-side
machinery introduced in M0.

## Environments

| Environment | GitHub environment | Deploys from | Purpose | Trading modes |
|---|---|---|---|---|
| NP | `np` | `np` | Non-production validation: CD pipeline, health checks, integration tests | BACKTEST, PAPER only — real-money execution prohibited |
| PROD | `prod` | `main` | Production runtime for validated, approved artifacts only | BACKTEST, PAPER during Phase 1; LIVE disabled until a separate owner decision |

Both are GitHub Environments with deployment branch policies (`np` deploys only
from the `np` branch, `prod` only from `main`). Configuration, credentials,
storage and runtime state are separate per environment — nothing is shared.

### Deployment reviewers

Required deployment reviewers are deliberately **not** configured. The project
has a single contributor identity today, and GitHub blocks approving your own
deployment, so a reviewer rule would deadlock every deployment. Authorization is
enforced by branch protection plus explicit `workflow_dispatch` confirmation
inputs instead. Revisit when a second identity (or bot account) exists.

Visibility note: environment protection rules (reviewers, deployment branch
policies) are free on **public** repositories; on a private repository they
require a paid plan or the protections stop applying. Factor this into any
future visibility change.

## Pipelines

- `deploy-np.yml` — auto-triggers on merge to `np` (plus manual dispatch).
  Flow: CI validation → build versioned immutable image → deploy to NP →
  health checks → integration tests → report.
- `deploy-prod.yml` — **manual only**. Flow: release PR `np` → `main` merged by
  the owner → select the previously validated immutable artifact → explicit
  authorization input → deploy → health checks → portfolio reconciliation where
  applicable → report.
- `rollback.yml` — manual only; restores a previously approved release to a
  chosen environment, restores compatible model/config versions, validates
  health, records rollback history.

All three are **stubs** until the personal VPS is provisioned and the owner
authorizes deployment wiring. No workflow contains deploy commands today.

## Release promotion

feature branch → PR → `np` (review + CI) → merge → NP deployment + soak →
release PR `np` → `main` (owner merges) → PROD deploy of the exact validated
artifact (manual, authorized). The PROD artifact is never rebuilt; it is the
same immutable artifact that ran on NP.

## Deployment authorization

- NP: automatic after CI on the protected `np` branch (stub for now).
- PROD: `workflow_dispatch` by the owner with the confirmation input
  `AUTHORIZE-PROD-DEPLOY`. Merging the release PR is necessary but not
  sufficient.
- Rollback: `workflow_dispatch` with `CONFIRM-ROLLBACK`.

## Rollback

Select environment + release tag → restore the prior immutable artifact →
restore the model/config versions compatible with that release → health
validation → append a rollback record to the audit history.

## Secret management (public repository posture)

- Treat the repository as PUBLIC: nothing sensitive in code, issues, PRs or logs.
- No secrets today; when needed, use environment-scoped secrets — NP and PROD
  never share them.
- Never commit broker credentials, personal API keys or SSH private keys.
- Never log secrets; mask them and scope to the smallest job that needs them.
- No `pull_request_target`: untrusted PR code must never run with secrets.
- Third-party actions are pinned to verified commit SHAs (the CI workflow does
  this; the CD stubs use no actions at all).
- Deployment workflows run only on protected branches or manual dispatch and can
  never bypass branch protection (rulesets are repository-level).
- Concurrency groups prevent conflicting simultaneous deployments/rollbacks.

## Deferred infrastructure (not provisioned)

Personal cloud VPS (Mumbai region, Oracle Always Free candidate), container
registry, per-environment SSH deploy keys, monitoring/alerting, an artifact
store for releases, and any broker integration. None of this exists yet; every
CD step that needs it is an explicit TODO.
