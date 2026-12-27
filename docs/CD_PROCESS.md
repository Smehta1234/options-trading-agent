# CD process — environments, promotion, rollback, secrets

Companion to [DEVELOPMENT.md](DEVELOPMENT.md), which covers branch workflow,
governance and review roles. This document describes the deployment-side
machinery introduced in M0.

**M0 status: everything in this document is design + non-deploying validation
stubs. No deployment infrastructure exists, no deployments happen, and no
deployment records are created. Real deployment activation is deferred until
VPS provisioning and explicit owner authorization.**

## Environments

| Environment | GitHub environment | Deploys from | Purpose | Trading modes |
|---|---|---|---|---|
| NP | `np` | `np` | Non-production validation: CD pipeline, health checks, integration tests | BACKTEST, PAPER only — real-money execution prohibited |
| PROD | `prod` | `main` | Production runtime for validated, approved artifacts only | BACKTEST, PAPER during Phase 1; LIVE disabled until a separate owner decision |

Both are GitHub Environments with deployment branch policies (`np` deploys only
from the `np` branch, `prod` only from `main`). Configuration, credentials,
storage and runtime state are separate per environment — nothing is shared.

The environments are **configuration only for now**: the M0 workflows do not
reference them (so no deployment records exist), and they will only gate real
deployments after the authorized deployment wiring (P75/P76) exists.

### Deployment reviewers

Independent deployment approvals are intentionally **deferred** because the
project currently has a single owner identity; reviewer rules would add process
overhead without producing independent review. Self-review prevention on GitHub
is configurable rather than universal, so reviewer settings must be re-assessed
deliberately when a second identity (or bot account) exists. Until then,
protection comes from branch rulesets plus the guards described below.

Visibility note: environment protection rules (reviewers, deployment branch
policies) are free on **public** repositories; on a private repository they
require a paid plan or the protections stop applying. Factor this into any
future visibility change.

## Pipelines

All three workflows (`deploy-np.yml`, `deploy-prod.yml`, `rollback.yml`) are
**non-deploying validation stubs** in M0: they reference no GitHub environment,
create no deployment records, contain no deploy commands, and exist to keep the
pipeline shape, reviewability and YAML validity under continuous verification.

- `deploy-np.yml` — future: auto after merge to `np` **gated on successful CI
  for the exact source commit and artifact being deployed**. The CI gate is not
  implemented yet, so real NP deployment remains disabled; the stub only
  validates that the pipeline wiring runs.
- `deploy-prod.yml` — future: **manual only**. Flow: release PR `np` → `main`
  merged by the owner → select the previously validated immutable artifact →
  authorization checks → deploy → health checks → portfolio reconciliation
  where applicable → report.
- `rollback.yml` — future: manual only; restores a previously approved release
  to a chosen environment with full financial-state safety checks (below).

## Release promotion

feature branch → PR → `np` (review + CI) → merge → NP deployment + soak →
release PR `np` → `main` (owner merges) → PROD deploy of the exact validated
artifact (manual, authorized). The PROD artifact is never rebuilt; it is the
same immutable artifact that ran on NP.

## Immutable artifacts

Docker image **tags are not immutable** — they can be re-pointed. Future
deployment and rollback must reference **immutable artifact digests**, each
recorded with its lineage:

- source commit SHA,
- CI validation results,
- application version,
- model version,
- configuration version.

An artifact whose lineage is incomplete is not deployable. No artifact registry
is provisioned in M0; this requirement is recorded so the build pipeline
and the authorized deployment wiring (P75/P76) implement it from the start.

## Deployment authorization

The typed confirmation inputs in the M0 stubs (`CONFIRM-DISPATCH`) are
**accidental-operation safeguards only**. They are not authentication and not
independent owner approval — anyone with repository write access can pass them.

Future real deployment authorization must verify, before executing:

1. the **trusted actor** that triggered the deployment,
2. the **permitted source branch** (`main` for PROD, `np` for NP),
3. the **approved immutable artifact digest** (with full lineage, above),
4. the relevant **environment permissions**.

This is deliberately **not implemented in M0** (no speculative authorization
infrastructure). Deploying PROD also never activates live trading: LIVE mode
stays disabled throughout Phase 1 and requires separate, explicit per-part owner
authorization (Stage S12, parts P80–P84). No real-money execution-safety smoke test
(P83) may run without a separate, explicit, narrowly scoped owner authorization;
until then, execution-safety testing stays simulated or sandboxed.

## Rollback and financial state

An application rollback **cannot reverse broker orders, financial transactions
or open positions**. Before the system resumes new exposure after any future
rollback, it must:

1. validate journal and schema compatibility,
2. reconcile actual orders and positions with the broker,
3. verify model and configuration compatibility with the restored release,
4. restore risk monitoring,
5. obtain appropriate authorization.

Until all five exist, a rollback restores only the application artifact and
leaves trading state untouched (which in Phase 1 means: simulation only).

## Secret management (public repository posture)

- Treat the repository as PUBLIC: nothing sensitive in code, issues, PRs or
  logs. Never include company code, internal URLs, company credentials,
  personal broker credentials or sensitive financial data in any file, commit,
  issue, PR or workflow log.
- No secrets today; when needed, use environment-scoped secrets — NP and PROD
  never share them.
- Never commit broker credentials, personal API keys or SSH private keys.
- Never log secrets; mask them and scope to the smallest job that needs them.
- No `pull_request_target`: untrusted PR code must never run with secrets.
- Third-party actions are pinned to verified commit SHAs (the CI workflow does
  this; the CD stubs use no actions at all).
- Deployment workflows run only on protected branches or manual dispatch and can
  never bypass branch protection (rulesets are repository-level).
- Concurrency groups (`cd-stub-*` today) prevent conflicting simultaneous
  pipeline runs; real deployment groups will replace them when the authorized
  deployment wiring (P75/P76) lands.

## M1 CI follow-ups (recorded requirements)

- **Secret scanning**: enable push protection and add a secret scanner to CI.
- **Workflow validation**: run actionlint (plus shellcheck for `run:` blocks)
  in CI so workflow errors are caught before merge.
- Expand required status checks on the `np`/`main` rulesets as new CI jobs
  appear (C++ build/test, Python lint/type/test).

## Deferred infrastructure (not provisioned)

Personal cloud VPS (Mumbai region, Oracle Always Free candidate), container
registry (with digest-pinned immutable artifacts), per-environment SSH deploy
keys, monitoring/alerting, an artifact store for releases, and any broker
integration. None of this exists yet; every CD step that needs it is an
explicit TODO.
