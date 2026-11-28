# options-trading-agent

An autonomous, risk-constrained **options trading system** — a personal learning
project built to production-engineering standards. It consumes real-time market data
and financial news, analyses options chains and volatility, makes autonomous trading
decisions through an independent risk engine, evaluates itself with explicit reward
points, and improves through controlled offline learning.

**Status:** Phase 1 — Milestone M1 (engineering foundation). Real-money execution is
**disabled** throughout Phase 1; the Phase 1 end state is validated autonomous paper
trading. Profitability is not assumed or promised — the system exists to find out
honestly whether edge exists.

## Architecture (high level)

- **C++20 engine** — single-writer deterministic event loop owning market data,
  strategies, an independent risk engine, order management, portfolio accounting, the
  canonical reward engine and an append-only event journal.
- **Python** — news/LLM intelligence (advisory only), backtesting research, experience
  store (DuckDB/Parquet), offline RL training, champion-challenger validation.
- **Modes** — `BACKTEST`, `PAPER`, `LIVE` (LIVE disabled in Phase 1).
- Full design: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Technology stack

C++20 / CMake / CTest · Protocol Buffers · ZeroMQ (from the first multi-process
milestone) · Python / uv / pytest / ruff / mypy · PyTorch + Gymnasium (later
milestones) · DuckDB + Parquet · GitHub Actions CI · Docker Compose + systemd on a
personal VPS (deferred, authorized provisioning only).

## Development workflow

Feature branches from `np` → PR → CI + review (ChatGPT + owner) → squash-merge to
`np` → milestone release PRs `np`→`main` (merge commits). One subtask = one PR;
canonical tracker: [docs/TASK_BACKLOG.md](docs/TASK_BACKLOG.md). Rules for AI
implementers: [CLAUDE.md](CLAUDE.md).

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
| [docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md) | milestones M1–M7, exit gates |
| [docs/TASK_BACKLOG.md](docs/TASK_BACKLOG.md) | subtask tracker (canonical status) |
| [docs/PROGRESS.md](docs/PROGRESS.md) | dated narrative |
| [docs/RISK_POLICY.md](docs/RISK_POLICY.md) | risk invariants + limits |
| [docs/REWARD_DESIGN.md](docs/REWARD_DESIGN.md) | reward system design |
| [docs/FAILURE_HANDLING.md](docs/FAILURE_HANDLING.md) | failure matrix + recovery |
| [docs/DATA_CONTRACTS.md](docs/DATA_CONTRACTS.md) | event/message contracts |
| [docs/CD_PROCESS.md](docs/CD_PROCESS.md) | environments, promotion, rollback, secrets |
| [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) | branch workflow + governance |
| [docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md) | open issues |
| [SECURITY.md](SECURITY.md) | security policy + reporting |

## Financial risk disclaimer

This is a personal learning system, not financial advice or a product. Trading options
involves substantial risk of loss. No representation is made that any strategy,
backtest or paper-trading result will be profitable. Real-money trading stays disabled
until a separate, explicit owner authorization following the release gates in
[docs/PROJECT_SPEC.md](docs/PROJECT_SPEC.md).
