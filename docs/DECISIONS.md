# Decisions

> Every architectural, financial-safety and process decision, with status. One owner
> document per decision type: architecture → [ARCHITECTURE.md](ARCHITECTURE.md), risk →
> [RISK_POLICY.md](RISK_POLICY.md), reward → [REWARD_DESIGN.md](REWARD_DESIGN.md),
> failure → [FAILURE_HANDLING.md](FAILURE_HANDLING.md), contracts →
> [DATA_CONTRACTS.md](DATA_CONTRACTS.md). This file records the decisions themselves.

## Approved

| ID | Date | Decision | Rationale |
|---|---|---|---|
| A-01 | 2026-11-25 | Hybrid C++20 core + Python intelligence/research | determinism and money-safety in C++; iteration speed in Python |
| A-02 | 2026-11-25 | Intraday-only trading; configurable entry cutoff + force-flat escalation | bounded daily risk; no overnight exposure |
| A-03 | 2026-11-25 | Single-writer deterministic C++ event loop; async I/O workers via bounded queues | no races on capital; deterministic replay |
| A-04 | 2026-11-25 | Append-only event journal is the single durable authority; JSONL in M1 behind an abstraction | crash consistency, audit, replay; format can evolve |
| A-05 | 2026-11-25 | Protocol Buffers contracts + ZeroMQ transport (deferred to first multi-process milestone) | cross-language schemas; no premature IPC |
| A-06 | 2026-11-25 | Independent deterministic risk engine; default-deny; agent cannot modify limits | safety invariants must not depend on AI |
| A-07 | 2026-11-25 | Point-based reward: financial reward canonical in C++; three categories kept distinct | align learning with sustainable performance |
| A-08 | 2026-11-25 | Reward formula: `scaling_factor * net_equity_change / fixed_reference_capital − drawdown − exposure − violation penalties`; deposits/withdrawals excluded | portfolio-aligned; avoids denominator hacking of per-trade ratios |
| A-09 | 2026-11-25 | Task-quality terms start at weight 0; weight > 0 requires out-of-sample evidence | anti-Goodhart |
| A-10 | 2026-11-25 (rev. 2026-11-28) | STAY_FLAT with unchanged equity earns zero financial reward; HOLD_POSITION receives actual portfolio equity consequences at the next deterministic checkpoint; rejected proposals earn no fabricated financial P&L (violation penalty may still apply); hypothetical missed profits are never penalized | aligns learning with portfolio reality; no overtrading pressure |
| A-11 | 2026-11-25 | Greeks carry IV-source confidence tags; consumers degrade conservatively on stale/thin surfaces | noisy Greeks are worse than none |
| A-12 | 2026-11-25 | Offline reward recomputation in Python from journal events; golden test vectors prove C++/Python equivalence | research iteration without recompiles; tamper-evident |
| A-13 | 2026-11-25 | Experience store = rebuildable DuckDB/Parquet projection of the journal | one durable authority; deterministic rebuilds |
| A-14 | 2026-11-25 | Offline RL only; champion-challenger; learned policies must beat validated baselines to deploy | no online experimentation with capital |
| A-15 | 2026-11-25 | Staged capital deployment concept; automatic demotion/halt; promotion requires owner approval | never all capital at once |
| A-16 | 2026-11-25 | Modes BACKTEST / PAPER / LIVE; LIVE disabled in Phase 1; no automatic PAPER→LIVE | explicit, gated execution semantics |
| A-17 | 2026-11-25 | Deployment target: personal cloud VPS, Mumbai region; Oracle Always Free candidate, DigitalOcean BLR1 fallback; provider-neutral app; Docker Compose + systemd; ARM64/x86_64 aware | cheap, always-on, no lock-in |
| A-18 | 2026-11-28 | CD workflows are non-deploying validation stubs; no environment references, no deployment records; deployment stays disabled until VPS + authorization | review P1: stubs must not imply real deployments |
| A-19 | 2026-11-28 | Typed workflow confirmation inputs are accidental-operation guards, not authentication or approval | honest security semantics |
| A-20 | 2026-11-28 | Immutable artifact digests (commit SHA + CI + app/model/config versions) required for any future deploy/rollback | tags are mutable |
| A-21 | 2026-11-28 | Rollback cannot reverse broker state; five financial-state preconditions before resuming exposure | financial safety |
| A-22 | 2026-11-28 | Release promotion np→main uses merge commits; feature PRs use squash | preserve branch ancestry |
| A-23 | 2026-11-28 | Backlog amended from 76 to 78 work items (77 implementation PRs + 1 decision work item): M1.T4.S1, M2.T1.S2 and M5.T3.S4 split; M6.T1 combine; M7.T2.S2 descoped to report generator | review findings; honest PR sizing |
| A-24 | 2026-11-28 | One-time exception: M1.T1.S2+S3+S4 implemented in a single PR (foundational infrastructure); one-subtask-per-PR resumes at M1.T2.S1 | owner-approved; keeps foundational toolchain reviewable as a unit |
| A-25 | 2026-11-28 | C++ test framework: GoogleTest v1.17.0 via CMake FetchContent (pinned); CTest discovery; warnings policy target-scoped, never applied to third-party deps | ecosystem standard, native CMake integration, reproducible pinned acquisition |
| A-26 | 2026-11-28 | Repo-local commit identity: GitHub noreply address; no personal emails or machine-specific configuration in commits or docs | public-repo privacy (PR #5 review R3) |
| A-27 | 2026-11-28 | CI: jobs `governance`, `cpp-build-test`, `cpp-sanitizers`, `python-quality`, `python-tests`, `workflow-validation`, `security-scan` (gitleaks pinned tree scan; actionlint/shellcheck; binaries checksum-pinned); rollout: land non-required → verify green on np → owner adds names to rulesets | least privilege; required checks must exist before being required |
| A-28 | 2026-11-28 | Python dependencies resolve from public PyPI only, pinned project-locally in `pyproject.toml`; unrelated organizational infrastructure is never used for personal-project dependencies; isolation verified via `scripts/check_python_env.sh` | boundary rule; deterministic CI/local parity |

## Provisional (direction set, details pending verification)

| ID | Date | Decision | Open detail |
|---|---|---|---|
| P-01 | 2026-11-25 | Target instrument: NIFTY index options, weekly expiry | verify current NSE expiry calendar and contract specs before M2 |
| P-02 | 2026-11-28 | Phase-1 margin: conservative config-driven approximation | broker margin API integration deferred |
| P-03 | 2026-11-28 | RL training via Python fast-path simulator mirroring engine semantics | golden-vector equivalence must prove mirror == engine |

## Unresolved (owner decisions — not assumed by implementation)

| Topic | Gates | Notes |
|---|---|---|
| Historical options data provider + budget | M2.T4.S3, M3 research validity | scarce/expensive; escalate before research claims |
| Live data provider / broker API verification (Groww candidate) | M2.T4.S3, M7.T1 | official API capabilities, costs, F&O, SEBI algo process |
| Financial news provider + budget | M5.T1.S1 | licensing + provenance requirements |
| LLM provider + personal API key + budget | M5.T1.S3 | cost/rate controls required |
| Fee schedule verification (STT, exchange, GST, stamp, brokerage) | M3.T3.S3 | must be verified against official sources |
| Capital amounts, ladder percentages, loss limits | M4.T1.S4 | DRAFT values in RISK_POLICY are unapproved |
| Final reward coefficients | M5.T3 | configurable, research-determined |
| RL algorithm choice | M6.T2.S3 | evidence-based selection |
| Repository visibility (public vs private+paid) | environment protections | see CD_PROCESS.md trade-off |
| Latency budgets | M2.T2.S1 | engineering targets to be recorded |

## Deferred (explicitly out of scope for now)

| Topic | When |
|---|---|
| Real deployment authorization infrastructure (trusted actor, branch, digest, permissions) | M7.T3.S2 |
| Watchdog live broker authority (cancel-all/flatten) | pre-LIVE review |
| Rich trading dashboard (descoped to operational reports) | post-Phase-1 |
| Broker margin API integration | post-Phase-1 |
| SEBI retail algo registration path | pre-LIVE review |
| Live trading activation | separate owner review beyond Phase 1 |
