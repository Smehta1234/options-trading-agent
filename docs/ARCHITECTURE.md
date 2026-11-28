# Architecture

> How the system is built. Component scope lives here; decision rationale in
> [DECISIONS.md](DECISIONS.md); event schemas in [DATA_CONTRACTS.md](DATA_CONTRACTS.md);
> failure behaviour in [FAILURE_HANDLING.md](FAILURE_HANDLING.md).

## 1. Topology

```mermaid
flowchart LR
    FEED["market feed (sim now, real later)"] --> MD["marketdata (C++)"]
    subgraph ENG["C++ trading engine - one process, single writer"]
        MD --> LOOP["deterministic event loop"]
        LOOP --> QUANT["quantitative engine"]
        QUANT --> STRAT["strategy modules"]
        QUANT --> RISK["risk engine"]
        STRAT --> PROP["proposals"]
        PROP --> RISK["risk engine"]
        RISK --> OMS["OMS + execution"]
        OMS --> PF["portfolio accounting"]
        PF --> RWD["reward engine"]
        LOOP --> JRN[("event journal (append-only)")]
        PF --> JRN
        RWD --> JRN
    end
    LOOP -->|"PUB: snapshots, bars"| INTEL
    INTEL["Python intel: news + LLM (advisory only)"] -->|"acked proposals"| RISK
    WD["watchdog (separate process)"] -.->|"heartbeat + kill"| ENG
    JRN --> PROJ["experience projection (Python, offline)"]
    PROJ --> STORE[("DuckDB + Parquet")]
    STORE --> LEARN["offline training + champion-challenger"]
```

One C++ engine owns money and orders. Python thinks around it. Nothing Python says
becomes an order without passing the C++ risk engine.

## 2. C++ engine (single-writer core)

| Module | Responsibility |
|---|---|
| `core` | event loop, injectable clocks (real/sim), config, append-only journal |
| `marketdata` | feed parse, validation, dedup, resequencing, bars — ticks never blocked |
| `strategy` | strategy interface, dependency registry, baseline strategies |
| `quant` | pricing, Greeks, IV, volatility/regime statistics, cost models — with input-quality tagging |
| `risk` | typed policies, capital reservation, fail-closed verdicts, kill-state hook |
| `oms`/`execution` | order state machine, idempotency, broker adapters (sim → real) |
| `portfolio` | positions (multi-leg), cash, P&L, margin conservatism, equity |
| `reward` | canonical versioned reward calculation from portfolio transitions |
| `gateway` | message endpoints: lossy telemetry PUB, acked critical channel |

**Concurrency model:** one single-threaded deterministic event loop owns all financial
state; async I/O workers (feed socket, journal writer, messaging) only pass messages
through bounded queues. No shared mutable state across threads. Wall-clock reads are
banned outside the clock module (CI-enforced).

**Hard dependency rules:** `risk/` imports nothing from intelligence or learning;
nothing reaches `execution/` except through `risk/`; `reward/` reads only portfolio
transitions and owner-approved config; research reuses production components (no
separate backtest code path for pricing or fills).

## 3. Python side

| Package | Responsibility |
|---|---|
| `intel/` | news ingestion, LLM structured extraction, feature fusion, proposal building — advisory only, async, never in the trade path |
| `research/` | backtest analytics, metrics, experiment registry, leakage checks |
| `learning/` | experience projection, Gymnasium environment, offline training, champion-challenger evaluation |

### Independent watchdog (standalone)

A **standalone minimal C++ binary plus scripts** (per the approved M0 architecture):
a separate process with zero dependency on the engine or the Python runtime — it must
keep working precisely when everything else is dead. Responsibilities: heartbeat
supervision, persistent kill state, owner alerting. It holds **no order authority** in
Phase 1 (live broker authority deferred to a pre-LIVE review). Trade-off note: a POSIX
shell/launchd implementation would be even lighter, but the C++ binary keeps the logic
portable and testable; the approved decision stands.

**Process boundary:** the watchdog runs as a separate OS process from M1.T4.S2 onward
(heartbeat file/socket protocol defined then). General agent messaging over ZeroMQ —
including any intel↔engine channels — remains deferred to M5; the watchdog's health
protocol deliberately does not depend on it.

A Python fast-path simulator may mirror engine semantics for RL training throughput;
the golden-vector equivalence suite must prove mirror == engine before training results
are trusted (decision D-P03).

## 4. Inter-process communication

Protocol Buffers define all shared contracts; ZeroMQ is the local transport where a
second process exists (deferred until M5 — M1–M4 are in-process). Three delivery
classes: **telemetry** (PUB/SUB, lossy, sequence gaps tolerated), **critical**
(acked ROUTER/DEALER: correlation IDs, sequence numbers, expiry, duplicate rejection),
**durable** (event journal only). ZeroMQ is transport; durability lives in the journal.

## 5. Event journal

Append-only, sequence-numbered, checksummed (JSONL in M1 behind an abstraction), with
partial-write detection and deterministic replay. It is the crash-consistency boundary
and the single durable authority: experiences, audits, backtests and reward
recomputation are all projections of it. Order intents are journaled before external
submission (future adapters); no exactly-once external execution is claimed.
In-memory buffers are **volatile** — events not yet durably written may be lost in a
crash; sequence-number gap detection plus broker reconciliation close the gap, and new
exposure stays blocked until authoritative state is re-established. Gap detection has
a known limit: it cannot detect every lost, uncommitted *tail* event (an event the
writer never fully flushed leaves no gap for successors to expose). The M1.T3.S2
journal implementation therefore defines explicit durable write boundaries, checkpoint
semantics and incomplete-write detection rather than relying on gaps alone.

## 6. Quantitative engine

Dedicated module (C++ for performance-sensitive paths after profiling; Python for
research/reference): pricing and payoffs, Greeks with input-quality tagging, implied
volatility with conservative fallbacks, volatility and regime statistics, liquidity and
cost models. Everything is validated against independent reference values. Unvalidated
or stale quant inputs cannot authorize exposure.

## 7. Decision agent and reward

The agent fuses market state, chain features, quantitative signals, news intelligence
and portfolio state into constrained proposals (STAY_FLAT / HOLD_POSITION / OPEN /
CLOSE / REDUCE / ADJUST). Every proposal passes risk. The canonical reward engine
computes versioned reward points from portfolio transitions; Python recomputes rewards
offline from the same journal events for research, with golden test vectors proving
cross-language equivalence. Experimental reward functions never overwrite canonical
records. See [REWARD_DESIGN.md](REWARD_DESIGN.md).

## 8. Experience store and offline learning

The experience store is a deterministic rebuildable projection (DuckDB + Parquet) of
journal events, including rejected and HOLD decisions. Training is offline:
chronological splits, walk-forward, champion-challenger against baselines; promotion
requires validation evidence and owner approval. If learned policies do not beat the
simple validated baseline, the baseline stays.

## 9. Deployment architecture

One engine binary, three modes — `BACKTEST`, `PAPER`, `LIVE` (disabled; separate
owner-created config required). Environments `np` (from branch `np`) and `prod` (from
`main`) are GitHub Environments with branch policies; CD workflows are **non-deploying
validation stubs** until the personal VPS is provisioned and authorized. Target:
cloud-provider-neutral VPS (Mumbai region), ARM64/x86_64 aware, Docker Compose +
systemd, no Kubernetes. Production deployment never activates live trading.

## 10. Failure boundaries

Safety-critical behaviour is deterministic; AI outputs are advisory. Intel/LLM failure
blocks only intel-dependent **entries** (risk-reducing exits remain available where
safely possible, subject to exit validation — see
[FAILURE_HANDLING.md](FAILURE_HANDLING.md)).

## 11. Repository layout (logical)

```text
engine/        C++20 trading engine (core, marketdata, strategy, risk, oms, portfolio, reward, gateway)
contracts/     Protobuf schemas shared by C++ and Python
intel/         Python news/LLM intelligence (advisory)
research/      Python backtesting, metrics, experiments
learning/      Python experience store, gym env, training
watchdog/      Independent supervisor
infrastructure/ Deployment packaging (deferred until M7.T3)
configs/       Owner-approved configuration (risk, reward, sessions) — versioned, hashed
tests/         Cross-cutting integration tests
scripts/       Development and validation scripts
docs/          Authoritative documentation (see README for the map)
```

Physical module creation is deferred to the subtask that populates it.
