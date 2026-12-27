# options-trading-agent

An autonomous, risk-constrained **global stock trading agent** — a personal learning
project built to production-engineering standards. Two collaborative market agents
(India: NSE/BSE; US: NYSE/NASDAQ) trade **long-only, cash-funded equities** — intraday
and multi-day — on shared real-world intelligence (news, filings, cross-market
signals), with all proposals consolidated by a global portfolio manager and executed
only through an independent C++ risk engine. The system evaluates itself with explicit
reward points and improves through controlled offline learning. (Pivoted from the
original options-trading scope in December 2026; see
[docs/DECISIONS.md](docs/DECISIONS.md) A-29.)

**Status:** Phase 1 — Stage S1 (architecture revision, part P01). Real-money execution
is **disabled** throughout Phase 1 and is a separately authorized future phase (S12);
the Phase 1 end state is validated autonomous paper trading on both markets.
Profitability is not assumed or promised — the system exists to find out honestly
whether edge exists.

## Architecture (high level)

- **C++20 financial core** — single-writer deterministic event loop owning two-market
  market data, an independent default-deny risk engine (exposure, correlation buckets,
  currency caps, settled-cash funding, overnight policy), order management,
  multi-currency portfolio accounting (corporate actions, T+1 settlement, FX two
  planes), the canonical INR-consolidated reward engine and an append-only event
  journal.
- **Python intelligence** — two genuine autonomous agents (multi-step planning,
  approved tools, hypotheses, self-challenge, thesis monitoring; zero financial
  authority), a global portfolio manager, news/knowledge-graph/cross-market signals,
  backtesting research, experience store (DuckDB/Parquet), offline training,
  champion-challenger promotion.
- **Modes** — `BACKTEST`, `PAPER`, `LIVE` (LIVE disabled in Phase 1; separately
  authorized future phase).
- Full design: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Technology stack

C++20 / CMake / CTest · Protocol Buffers · ZeroMQ (from the first multi-process
milestone) · Python / uv / pytest / ruff / mypy · PyTorch + Gymnasium (later
milestones) · DuckDB + Parquet · GitHub Actions CI · Docker Compose + systemd on a
personal VPS (deferred, authorized provisioning only).

## Development workflow

Feature branches from `np` → PR → CI + review (ChatGPT + owner) → squash-merge to
`np` → release PRs `np`→`main` (merge commits). One part = one PR; only one part
active at a time; canonical tracker: [docs/TASK_BACKLOG.md](docs/TASK_BACKLOG.md).
Rules for AI implementers: [CLAUDE.md](CLAUDE.md).

## Build & test (quickstart)

```bash
# C++ (presets: debug, release, sanitize, tsan)
cmake --preset release && cmake --build --preset release && ctest --preset release

# Python (uv 0.11.28 verified; Python 3.12) — isolated dependency operations
bash scripts/uv-isolated.sh sync --locked
bash scripts/uv-isolated.sh run pytest --cov
bash scripts/uv-isolated.sh run ruff check .
bash scripts/uv-isolated.sh run mypy intel research learning tests/py scripts
```

Full command reference: [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Documentation map

| Document | Owns |
|---|---|
| [docs/PROJECT_SPEC.md](docs/PROJECT_SPEC.md) | what the system is and must do |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | how it is built |
| [docs/DECISIONS.md](docs/DECISIONS.md) | every decision + status |
| [docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md) | stages S1–S12, exit gates |
| [docs/TASK_BACKLOG.md](docs/TASK_BACKLOG.md) | part tracker (canonical status) |
| [docs/PROGRESS.md](docs/PROGRESS.md) | dated narrative |
| [docs/RISK_POLICY.md](docs/RISK_POLICY.md) | risk invariants + limits |
| [docs/REWARD_DESIGN.md](docs/REWARD_DESIGN.md) | reward system design |
| [docs/FAILURE_HANDLING.md](docs/FAILURE_HANDLING.md) | failure matrix + recovery |
| [docs/DATA_CONTRACTS.md](docs/DATA_CONTRACTS.md) | event/message contracts |
| [docs/CD_PROCESS.md](docs/CD_PROCESS.md) | environments, promotion, rollback, secrets |
| [docs/PROVIDER_ANNEX.md](docs/PROVIDER_ANNEX.md) | data/provider feasibility annex (verified vs unverified) |
| [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) | branch workflow + governance |
| [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md) | open issues |
| [SECURITY.md](SECURITY.md) | security policy + reporting |

## Financial risk disclaimer

This is a personal learning system, not financial advice or a product. Trading
equities involves substantial risk of loss, including overnight gap risk that
stop-loss orders cannot eliminate. No representation is made that any strategy,
backtest or paper-trading result will be profitable. Real-money trading stays disabled
until separate, explicit owner authorizations following the Stage S12 gates in
[docs/PROJECT_SPEC.md](docs/PROJECT_SPEC.md).
