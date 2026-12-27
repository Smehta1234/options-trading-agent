# Architecture

> How the system is built. Component scope lives here; decision rationale in
> [DECISIONS.md](DECISIONS.md); event schemas in [DATA_CONTRACTS.md](DATA_CONTRACTS.md);
> failure behaviour in [FAILURE_HANDLING.md](FAILURE_HANDLING.md).
> Revised for the global-equities pivot (P01, 2026-12-27).

## 1. Topology

```mermaid
flowchart LR
    EDGAR["SEC EDGAR / NSE-BSE filings"] --> NEWS["news pipeline (Python)"]
    NEWSAPIS["news APIs"] --> NEWS
    FXREF["FX reference (pinned daily)"] --> ACCT
    NEWS --> KG["knowledge graph v1"] --> SIG["cross-market signals"]
    NEWS --> LLM["LLM structured extraction"]
    subgraph ENG["C++ financial core - one process, single writer"]
        MD1["marketdata: NSE/BSE feed"] --> VAL["validation, dedup, staleness flags"]
        MD2["marketdata: US feed"] --> VAL
        VAL --> LOOP["deterministic event loop"]
        LOOP --> ACCT["portfolio accounting: INR+USD positions, cash, corporate actions, T+1 settlement"]
        ACCT --> RWD["reward engine: checkpoint-based, INR-consolidated"]
        LOOP --> STRAT["baseline strategies"]
        LOOP --> JRN[("event journal - single durable authority")]
        ACCT --> JRN
        RWD --> JRN
        RISK["risk engine (default-deny)"] -->|"rejection + reason (journaled)"| JRN
        RISK -->|"approved order intent"| OMS["OMS + execution (idempotent)"]
        OMS --> BRK["broker adapters: sim → paper → live (authorized only)"]
    end
    FXR["risk FX marks (freshest validated, fail-closed)"] --> RISK
    subgraph INT["Python intelligence - advisory, async"]
        IA["India agent"]
        UA["US agent"]
        EXCH["shared intelligence exchange (structured events)"]
        GPM["global portfolio manager (per-market budgets, priority)"]
    end
    SIG --> IA
    SIG --> UA
    IA <--> EXCH
    UA <--> EXCH
    IA -->|"structured proposals"| GPM
    UA -->|"structured proposals"| GPM
    STRAT -->|"proposals (in-process)"| RISK
    GPM -->|"consolidated proposals"| GW["gateway (acked critical channel)"]
    GW --> RISK
    LOOP -->|"PUB: bars, snapshots, portfolio (telemetry)"| IA
    LOOP -->|"PUB: bars, snapshots, portfolio (telemetry)"| UA
    WD["watchdog (separate process)"] -.->|"heartbeat + kill"| ENG
    JRN --> PROJ["experience projection (Python, offline)"]
    PROJ --> STORE[("DuckDB + Parquet")]
    STORE --> LEARN["offline training + champion-challenger"]
```

**Execution path (exhaustive):** agent proposal → global portfolio manager →
gateway → risk engine → *approved order intent* → OMS → broker. In-engine baseline
strategies take the same risk gate in-process. **Rejections terminate at the journal
with a reason code and never reach the OMS or a broker** — no edge exists from the
event loop, the agents, the portfolio manager or the gateway to the OMS except
through an approved risk decision. One C++ engine owns money and orders; two Python
agents think around it and share one intelligence layer; nothing Python says becomes
an order without passing the global portfolio manager and the C++ risk engine.

## 2. C++ engine (single-writer core)

| Module | Responsibility |
|---|---|
| `core` | event loop, injectable clocks (real/sim), config, append-only journal |
| `marketdata` | two-market feed parse, validation, dedup, resequencing, bars — ticks never blocked |
| `strategy` | strategy interface, dependency registry, baseline strategies |
| `quant` | equity statistics, volatility/regime analysis, liquidity and cost models — with input-quality tagging |
| `risk` | typed policies (exposure, correlation buckets, currency caps, settled-cash funding, overnight policy), capital reservation, fail-closed verdicts, kill-state hook |
| `oms`/`execution` | order state machine, idempotency, broker adapters (sim → paper → live) |
| `portfolio` | multi-currency positions, cash, corporate actions, T+1 settlement, FX marks, equity |
| `reward` | canonical versioned reward calculation from portfolio transitions (INR-consolidated) |
| `gateway` | message endpoints: lossy telemetry PUB, acked critical channel |

**Concurrency model:** one single-threaded deterministic event loop owns all financial
state; async I/O workers (feed sockets, journal writer, messaging) only pass messages
through bounded queues. No shared mutable state across threads. Wall-clock reads are
banned outside the clock module (CI-enforced). Sessions are sequential in IST, so one
loop serves both markets.

**Hard dependency rules:** `risk/` imports nothing from intelligence or learning;
nothing reaches `execution/` except through `risk/`; the knowledge graph advises
owner-versioned configuration (sector/factor bucket maps) but is never a runtime risk
input; `reward/` reads only portfolio transitions and owner-approved config; research
reuses production components (no separate backtest code path for fills or accounting).

## 3. Python side

| Package | Responsibility |
|---|---|
| `intel/` | news ingestion, LLM structured extraction, knowledge graph v1, cross-market signals, the two autonomous agents, global portfolio manager, shared intelligence exchange — advisory only, async, never in the trade path |
| `research/` | backtest analytics, metrics, experiment registry, leakage checks |
| `learning/` | experience projection, Gymnasium environment, offline training, champion-challenger evaluation |

**Agents (decision A-30).** Each agent is a genuine autonomous researcher: multi-step
planning, allowlisted tools, hypothesis generation, structured self-challenge,
experience-informed reasoning, position/thesis monitoring. They hold zero financial
authority: every proposal flows through the global portfolio manager and the C++ risk
engine. Mandatory self-challenge is single-pass; multi-role bull/bear debate is an
optional research enhancement (P53) that must measurably beat single-pass to survive.
Per-agent LLM cost/rate budgets are enforced. Recorded LLM outputs support
deterministic replay; rerunning an LLM is never assumed to reproduce identical
reasoning.

**FX two-plane (decision A-33).** Accounting marks use one pinned daily reference
rate (consistency, reward, attribution). Risk checks use the freshest validated mark
with a staleness bound; stale risk FX fails closed for new currency exposure.

### Independent watchdog (standalone)

A **standalone minimal C++ binary plus scripts**: a separate process with zero
dependency on the engine or the Python runtime — it must keep working precisely when
everything else is dead. Responsibilities: heartbeat supervision, persistent kill
state, owner alerting (including the 19:00–02:30 IST US session window). It holds **no
order authority** in Phase 1 (live broker authority deferred to a pre-LIVE review).

**Process boundary:** the watchdog runs as a separate OS process from P08 onward.
General agent messaging over ZeroMQ arrives with the acked proposals channel (P47).

A Python fast-path simulator may mirror engine semantics for RL training throughput;
the golden-vector equivalence suite must prove mirror == engine before training results
are trusted (decision P-03, carried).

## 4. Inter-process communication

Protocol Buffers define all shared contracts; ZeroMQ is the local transport where a
second process exists (acked channel from P47). Three delivery classes: **telemetry**
(PUB/SUB, lossy, sequence gaps tolerated), **critical** (acked: correlation IDs,
sequence numbers, expiry, **idempotent processing with durable deduplication —
delivery is at-least-once and an unacknowledged message is UNKNOWN, not
"not delivered"**), **durable** (event journal only). External broker delivery cannot
be guaranteed at all; see [FAILURE_HANDLING.md](FAILURE_HANDLING.md). ZeroMQ is
transport; durability lives in the journal.

## 5. Event journal

Append-only, sequence-numbered, checksummed (JSONL in M1 behind an abstraction), with
partial-write detection and deterministic replay. It is the crash-consistency boundary
and the single durable authority **for committed internal events**: experiences,
audits, backtests and reward recomputation are all projections of it. **The external
broker remains the authority for broker-side orders and fills** — the two authorities
are reconciled, never conflated, and exactly-once external execution is never claimed.
Order intents are journaled before external submission. In-memory buffers are
**volatile** — events not yet durably written may be lost in a crash; sequence-number
gap detection plus broker reconciliation close the gap, and new exposure stays blocked
until authoritative state is re-established. Gap detection has a known limit: it
cannot detect every lost, uncommitted *tail* event. The journal implementation (P05)
defines explicit durable write boundaries, checkpoint semantics and incomplete-write
detection rather than relying on gaps alone.

## 6. Quantitative engine

Equity-focused: statistical features, volatility and regime statistics, liquidity and
cost models (both markets, plus FX conversion cost). Everything is validated against
independent reference values. Unvalidated or stale quant inputs cannot authorize
exposure. (Options pricing/Greeks/IV from the options-era design are removed.)

## 7. Decision agents and reward

The agents fuse market state, quantitative signals, news intelligence, cross-market
signals and portfolio state into constrained proposals (BUY / SELL / HOLD / REDUCE /
STAY_FLAT). The global portfolio manager consolidates and prioritizes; every proposal
passes risk. The canonical reward engine computes versioned reward points from
non-overlapping consolidated INR equity changes between checkpoints; Python recomputes
rewards offline from the same journal events for research, with golden test vectors
proving cross-language equivalence. Experimental reward functions never overwrite
canonical records. See [REWARD_DESIGN.md](REWARD_DESIGN.md).

## 8. Experience store and offline learning

The experience store is a deterministic rebuildable projection (DuckDB + Parquet) of
journal events, including rejected and HOLD decisions, cross-market features and
inter-agent intelligence consumption. Training is offline: chronological splits,
walk-forward, champion-challenger against baselines; promotion requires validation
evidence (including diagnostic evaluation, P64) and owner approval. If learned
policies do not beat the simple validated baseline, the baseline stays.

## 9. Deployment architecture

One engine binary, three modes — `BACKTEST`, `PAPER`, `LIVE` (disabled; separate
owner-created configuration and per-part authorization required). Environments `np`
(from branch `np`) and `prod` (from `main`) are GitHub Environments with branch
policies; CD workflows are **non-deploying validation stubs** until the personal VPS
is provisioned and authorized. Target: cloud-provider-neutral VPS (Mumbai region),
ARM64/x86_64 aware, Docker Compose + systemd, no Kubernetes. Production deployment
never activates live trading.

## 10. Failure boundaries

Safety-critical behaviour is deterministic; AI outputs are advisory. Intel/LLM failure
blocks only intel-dependent **entries** (risk-reducing exits remain available where
safely possible, subject to exit validation — see
[FAILURE_HANDLING.md](FAILURE_HANDLING.md)). Unknown order states always require
reconciliation before further action.

## 11. Repository layout (logical)

```text
engine/        C++20 financial core (core, marketdata, strategy, quant, risk, oms, portfolio, reward, gateway)
contracts/     Protobuf schemas shared by C++ and Python
intel/         Python intelligence: news, KG, cross-market signals, agents, global portfolio manager
research/      Python backtesting, metrics, experiments
learning/      Python experience store, gym env, training
watchdog/      Independent supervisor
infrastructure/ Deployment packaging (deferred until authorized)
configs/       Owner-approved configuration (risk, reward, sessions, currencies, universe) — versioned, hashed
tests/         Cross-cutting integration tests
scripts/       Development and validation scripts
docs/          Authoritative documentation (see README for the map)
```

Physical module creation is deferred to the part that populates it.
