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
| A-02 | 2026-11-25 | ~~Intraday-only trading; configurable entry cutoff + force-flat escalation~~ **SUPERSEDED by A-32 (2026-12-27)** | bounded daily risk; no overnight exposure (options-era) |
| A-03 | 2026-11-25 | Single-writer deterministic C++ event loop; async I/O workers via bounded queues | no races on capital; deterministic replay |
| A-04 | 2026-11-25 | Append-only event journal is the single durable authority for internal events; JSONL in M1 behind an abstraction | crash consistency, audit, replay; broker stays authority for broker-side state |
| A-05 | 2026-11-25 | Protocol Buffers contracts + ZeroMQ transport (acked channel from P47) | cross-language schemas; no premature IPC |
| A-06 | 2026-11-25 | Independent deterministic risk engine; default-deny; agent cannot modify limits | safety invariants must not depend on AI |
| A-07 | 2026-11-25 | Point-based reward: financial reward canonical in C++; three categories kept distinct | align learning with sustainable performance |
| A-08 | 2026-11-25 | Reward formula: `scaling_factor * net_equity_change / fixed_reference_capital − drawdown − exposure − violation penalties`; deposits/withdrawals excluded (amended 2026-12-27, A-34: signed non-reward bookkeeping corrections excluded via an explicit formula term) | portfolio-aligned; avoids denominator hacking of per-trade ratios |
| A-09 | 2026-11-25 | Task-quality terms start at weight 0; weight > 0 requires out-of-sample evidence | anti-Goodhart |
| A-10 | 2026-11-25 (rev. 2026-11-28) | STAY_FLAT with unchanged equity earns zero; HOLD_POSITION receives actual portfolio equity consequences at the next deterministic checkpoint; rejected proposals earn no fabricated financial P&L; hypothetical missed profits are never penalized | aligns learning with portfolio reality; no overtrading pressure |
| A-12 | 2026-11-25 | Offline reward recomputation in Python from journal events; golden test vectors prove C++/Python equivalence | research iteration without recompiles; tamper-evident |
| A-13 | 2026-11-25 | Experience store = rebuildable DuckDB/Parquet projection of the journal | one durable authority; deterministic rebuilds |
| A-14 | 2026-11-25 | Offline RL only; champion-challenger; learned policies must beat validated baselines to deploy; RL not assumed superior (statistical → supervised → bandit → RL ladder) | no online experimentation with capital |
| A-15 | 2026-11-25 | Staged capital deployment concept; automatic demotion/halt; promotion requires owner approval | never all capital at once |
| A-16 | 2026-11-25 | Modes BACKTEST / PAPER / LIVE; LIVE disabled in Phase 1; no automatic PAPER→LIVE | explicit, gated execution semantics |
| A-17 | 2026-11-25 | Deployment target: personal cloud VPS, Mumbai region; Oracle Always Free candidate, DigitalOcean BLR1 fallback; provider-neutral app; Docker Compose + systemd; ARM64/x86_64 aware | cheap, always-on, no lock-in |
| A-18 | 2026-11-28 | CD workflows are non-deploying validation stubs; deployment stays disabled until VPS + authorization | review P1: stubs must not imply real deployments |
| A-19 | 2026-11-28 | Typed workflow confirmation inputs are accidental-operation guards, not authentication or approval | honest security semantics |
| A-20 | 2026-11-28 | Immutable artifact digests (commit SHA + CI + app/model/config versions) required for any future deploy/rollback | tags are mutable |
| A-21 | 2026-11-28 | Rollback cannot reverse broker state; five financial-state preconditions before resuming exposure | financial safety |
| A-22 | 2026-11-28 | Release promotion np→main uses merge commits; feature PRs use squash | preserve branch ancestry |
| A-23 | 2026-11-28 | Backlog amended from 76 to 78 work items (options-era). **Historical — superseded by the pivot re-plan (A-36)** | honest PR sizing at the time |
| A-24 | 2026-11-28 | One-time exception: M1.T1.S2+S3+S4 implemented in a single PR; one-part-per-PR mandatory thereafter | owner-approved; foundational toolchain reviewable as a unit |
| A-25 | 2026-11-28 | C++ test framework: GoogleTest v1.17.0 via CMake FetchContent (pinned); warnings policy target-scoped | ecosystem standard; reproducible pinned acquisition |
| A-26 | 2026-11-28 | Repo-local commit identity: GitHub noreply address; no personal contact details in commits or docs | public-repo privacy (PR #5 review R3) |
| A-27 | 2026-11-28 | CI: jobs `governance`, `cpp-build-test`, `cpp-sanitizers`, `python-quality`, `python-tests`, `integration-smoke`, `workflow-validation`, `security-scan`; rollout: land non-required → verify green on np → owner adds names to rulesets | least privilege; required checks must exist before being required |
| A-28 | 2026-11-28 | Python dependencies resolve from public PyPI only; isolation verified via `scripts/check_python_env.sh` + canonical wrapper | boundary rule; deterministic CI/local parity |
| A-29 | 2026-12-27 | **Pivot approved:** options trading out of initial scope; build an Autonomous Global Stock Trading Agent — India (NSE/BSE) + US (NYSE/NASDAQ) equities, two collaborative agents + shared intelligence, centralized global portfolio management, independent C++ risk core | owner + principal architect approval; complexity/risk reduction vs options |
| A-30 | 2026-12-27 | **Genuine autonomous agents:** multi-step planning, approved tools, hypotheses, structured self-challenge, learning, thesis monitoring; independent intelligence but **no independent financial authority**; all proposals via global portfolio manager + risk engine; collaboration via structured provenance-stamped events, never chat | agent quality without sacrificing auditability or authority |
| A-31 | 2026-12-27 | **Initial scope long-only, cash-funded:** no leverage, no derivatives, no short selling | capital protection first; removes margin modelling |
| A-32 | 2026-12-27 | **Intraday + multi-day holding configurable for both markets** in sim/paper; supersedes A-02 and unconditional force-flat; replaced by owner-approved overnight holding policy (per-position stops, portfolio drawdown halt, entry cutoffs, escalation on unfilled exits); live eligibility gated separately on verified costs/regulations/performance | survival-oriented risk regime; US-intraday capability retained, not removed on unverified assumptions |
| A-33 | 2026-12-27 | **FX two planes:** accounting FX = one pinned daily reference rate (consistency, reward, attribution); risk FX = freshest validated mark with staleness bound, fail-closed for new currency exposure | consistent accounting + current risk control |
| A-34 | 2026-12-27 | **Checkpoint taxonomy:** periodic, per-market close, global daily, terminal learning-episode; daily checkpoints never terminate episodes or force liquidation; non-overlapping deltas preserved; **signed non-reward bookkeeping corrections enter the canonical formula as an explicit exclusion term (`− corrections_t`)** alongside deposits/withdrawals; finalized canonical history is never rewritten (restated view optional in research recomputation); illustrative scale 1 point per ₹100 (e.g. reference ₹10,00,000, scaling_factor 10,000 — final coefficients remain an owner decision) | multi-day reward semantics; prevents checkpoint double-counting |
| A-35 | 2026-12-27 | **Delivery/execution semantics:** internal messaging at-least-once with idempotent processing + durable dedup (unacked = UNKNOWN, resolved by correlation query → reconcile → decide); external broker delivery not guaranteed; dual authority (journal = internal events; broker = broker-side orders/fills); exactly-once external execution never claimed | review R5: honest uncertain-delivery semantics |
| A-36 | 2026-12-27 | **12-stage roadmap, 87-part backlog** (73 mandatory + 6 decision-gated + 3 optional + 5 future live); supersedes A-23 counts; one part = one PR = one review cycle; only one part active at a time | dependency-ordered reviewability |
| A-37 | 2026-12-27 | **Optional-part skip process:** `[OPT-R]` parts skipped only by explicit owner decision recorded here; status `SKIPPED (decision ref)`, never COMPLETED without a merged PR; no mandatory part may depend on an optional part (validator-enforced from P01b) | optional parts genuinely removable |
| A-38 | 2026-12-27 | **Live trading (S12):** separate reviewable parts per broker/compliance/testing/authorization; any real-money execution-safety smoke (P83) requires a separate explicit narrowly scoped owner authorization; until then simulated/sandboxed only; no implementation, merge or deployment activates real-money trading automatically | capital protection; no accidental live activation |
| A-39 | 2026-12-27 | **Data/provider feasibility investigated early** (P01 annex); provider-neutral engineering proceeds on deterministic synthetic data; paid providers only after an owner decision (P21 gate) | review R4; no premature spending or blocking |

## Provisional (direction set, details pending verification)

| ID | Date | Decision | Open detail |
|---|---|---|---|
| P-03 | 2026-11-28 | RL training via Python fast-path simulator mirroring engine semantics | golden-vector equivalence must prove mirror == engine |

## Superseded (historical record)

| ID | Was | Superseded by |
|---|---|---|
| P-01 | NIFTY weekly index options target instrument | A-29 (global equities) |
| P-02 | Phase-1 SPAN-style margin approximation | A-31 (cash-funded; margin modelling removed) |
| A-11 | Greeks carry IV-source confidence tags | removed with options scope (A-29); equity equivalents carry input-quality tags (ARCHITECTURE §6) |

## Unresolved (owner decisions — not assumed by implementation)

| Topic | Gates | Notes |
|---|---|---|
| Market data strategy + budget (India + US, historical + real-time) | P21 → P22/P30 | investigated in P01 annex; paid providers need owner decision |
| News provider + budget (EDGAR/filings free; paid APIs optional) | P41 + optional enrichment | licensing + provenance requirements |
| FX reference rate source | P11/P18 config | single pinned daily source; availability timestamp required |
| LLM provider + personal API key + spend caps + model tiers | P43 | cost/rate controls required |
| US broker + paper API (Alpaca candidate; India onboarding unverified) | P69 | also gates live eligibility (P82) |
| India broker API verification (Groww candidate) + SEBI retail-algo status | P68, S12 | official API capabilities, costs, algo terms |
| Fee schedule verification (both markets: STT, exchange, GST, stamp, brokerage, SEC/TAF) | P32 | must be verified against official sources |
| FX conversion cost verification (funding channel) | P32, P80 | dominant US-side cost; verify |
| Universe policy (size, liquidity/coverage criteria, PIT membership) | P20/P06 config | 100–300 liquid names/market proposed |
| Capital amounts, ladder percentages, loss limits, overnight-policy numerics | P06/P16 config | DRAFT values in RISK_POLICY are unapproved |
| Final reward coefficients + reference capital + scaling | P18 config | configurable; illustrative 1 pt per ₹100 |
| Pitfalls: PIT news archives for research | research validity | scarce/expensive; news-alpha claims stay hypothesis-grade |
| RL algorithm choice | P63 | evidence-based selection |
| Repository visibility (public vs private+paid) | environment protections | see CD_PROCESS.md trade-off |
| Latency budgets | P23 | engineering targets to be recorded |
| VPS provisioning timing | P76 | unchanged plan (A-17) |
| Tax/regulatory review (CA) incl. LRS/TCS funding, US dividend withholding | P80 | pre-live gate, outside Phase 1 |

## Deferred (explicitly out of scope for now)

| Topic | When |
|---|---|
| Real deployment authorization infrastructure | P76 onward |
| Watchdog live broker authority (cancel-all/flatten) | pre-LIVE review |
| Rich trading dashboard (descoped to operational reports) | post-Phase-1 |
| Paid news/market-data subscriptions beyond the P21 decision | owner decision |
| SEBI retail algo registration path | P80/P81 |
| Real-money trading activation | P84 — separate owner review beyond Phase 1 |
