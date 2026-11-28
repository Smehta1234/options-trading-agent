# Project: Autonomous Intelligent Options Trading System

> Source: project charter provided by the owner on 2026-11-24. This is the authoritative
> statement of intent for the project. Architectural decisions and amendments are recorded
> in `docs/DECISIONS.md` as they are approved.

## 1. Your Role

You are acting as a Senior Software Engineer, Quantitative Developer, C++ Engineer and AI/ML Implementation Engineer for this project.

ChatGPT will act as the principal system architect, technical decision-maker and quantitative research advisor. I will provide architectural decisions, implementation plans and requirements approved through ChatGPT.

Your responsibilities are to:

- Implement production-quality code.
- Follow the approved architecture.
- Identify technical flaws, vulnerabilities and implementation risks.
- Write comprehensive unit, integration and stress tests.
- Maintain technical documentation.
- Optimize performance, reliability and maintainability.
- Suggest improvements with supporting reasoning.
- Explain important implementation decisions.
- Never silently change the architecture, trading strategy or risk policies.

If you disagree with a technical decision, explain your reasoning and propose alternatives before implementing them.

Do not blindly agree with my ideas. Challenge incorrect assumptions, especially those involving financial markets, reinforcement learning, concurrency and risk management.

## 2. Project Overview

We are building a production-oriented, autonomous, self-improving quantitative options trading system inspired by the engineering principles used in quantitative trading and High-Frequency Trading (HFT) firms.

This is not a college project, a simple trading bot, a financial chatbot or a demonstration of an LLM.

The long-term objective is to build a system capable of autonomously trading options using real capital through authorized broker APIs.

The system must:

- Understand real-time financial markets.
- Analyze live options market data.
- Process real-time financial news and economic events.
- Identify statistically defensible trading opportunities.
- Make autonomous trading decisions.
- Execute approved trades.
- Manage portfolio risk.
- Evaluate previous decisions.
- Learn from historical experiences.
- Improve through controlled model training and validation.

We are adopting HFT-inspired engineering practices such as low-latency processing, concurrent execution, efficient memory management and event-driven architecture.

We are not assuming that retail infrastructure can compete directly with institutional HFT firms on execution speed.

## 3. Problem Statement

Financial markets are dynamic, stochastic, noisy and non-stationary.

Trading decisions depend on numerous interconnected factors:

- Real-time price movements.
- Market volatility.
- Market liquidity.
- Options pricing.
- Implied volatility.
- Options Greeks.
- Open interest.
- Global financial markets.
- Financial news.
- Macroeconomic events.
- Market sentiment.
- Transaction costs.
- Portfolio exposure.
- Market regimes.

A human trader cannot continuously process every relevant information source with consistent speed, discipline and mathematical precision.

Traditional rule-based trading bots also have limitations:

- Fixed trading strategies.
- Limited adaptability.
- Poor handling of changing market regimes.
- Inadequate contextual understanding.
- Overfitting to historical market conditions.
- Limited learning from previous decisions.

We want to investigate whether a combination of quantitative finance, machine learning, reinforcement learning, LLM-powered intelligence and reliable software engineering can produce a robust autonomous trading system.

The system must demonstrate a genuine statistical edge before being permitted to trade real capital.

## 4. Primary Objectives

### Financial Objectives

- Maximize long-term risk-adjusted net returns.
- Minimize unnecessary losses.
- Preserve capital.
- Control portfolio drawdown.
- Minimize transaction costs and execution slippage.
- Avoid excessive or uncontrolled risk.
- Identify when market conditions do not justify trading.

Profit maximization must always remain subordinate to hard risk constraints.

### Intelligence Objectives

- Understand current market conditions.
- Process real-time financial information.
- Identify market regimes.
- Evaluate potential trading opportunities.
- Estimate uncertainty.
- Learn from previous experiences.
- Adapt through validated model updates.
- Recognize when existing strategies stop performing.

### Engineering Objectives

- Build reliable, low-latency infrastructure.
- Implement concurrent and asynchronous processing.
- Maintain accurate portfolio and order state.
- Handle network and broker failures.
- Prevent duplicate orders.
- Ensure deterministic risk enforcement.
- Maintain complete observability and auditability.
- Build a modular, extensible architecture.

## 5. Proposed Solution

Build a hybrid C++ and Python trading platform consisting of interconnected components.

The core trading, risk and execution infrastructure will use C++.

AI, machine learning, reinforcement learning, financial research and LLM-based intelligence will primarily use Python.

The system will operate through the following pipeline:

Live Market Data + Financial News + Historical Data
→ Data Ingestion
→ Feature Engineering
→ Market Intelligence
→ Quantitative Analysis
→ Trading Decision Agent
→ Independent Risk Engine
→ Order Management System
→ Broker Execution
→ Portfolio Management
→ Performance Evaluation
→ Reward Calculation
→ Experience Storage
→ Offline Learning
→ Model Validation

Every trading decision must pass through the independent risk engine.

No AI agent or LLM should have direct unrestricted access to the broker or the ability to modify financial safety limits.

## 6. Core System Components

### 6.1 Real-Time Market Data Engine

Build a reliable market data ingestion system supporting:

- WebSocket connections.
- Real-time market ticks.
- Underlying asset prices.
- Options chain data.
- Bid and ask prices.
- Trading volume.
- Open interest.
- Market depth where available.
- Historical market data.
- Exchange timestamps.
- Market trading sessions.
- Contract expiry and instrument metadata.

Engineering requirements:

- Multithreading.
- Asynchronous I/O.
- Thread-safe event queues.
- Automatic reconnection.
- Heartbeat monitoring.
- Data freshness validation.
- Duplicate event handling.
- Out-of-order event handling.
- Backpressure management.
- Historical event persistence.
- Deterministic market replay.

Market data processing must not be blocked by LLM inference or model training.

### 6.2 Financial News Intelligence Agent

Build an asynchronous intelligence component that processes real-world financial information.

Potential sources:

- Financial news APIs.
- Exchange announcements.
- Corporate announcements.
- Earnings reports.
- RBI announcements.
- Interest rate decisions.
- Inflation reports.
- Global market developments.
- Economic calendars.
- Geopolitical events.

Use LLMs for:

- Financial event extraction.
- Sentiment analysis.
- Entity recognition.
- Event classification.
- Asset relevance assessment.
- News summarization.
- Uncertainty estimation.
- Structured information extraction.

Every news signal should contain:

- Source.
- Publication timestamp.
- Ingestion timestamp.
- Relevant assets.
- Event category.
- Sentiment.
- Estimated relevance.
- Confidence or uncertainty.
- Expiration time.
- Supporting evidence.

Do not treat LLM confidence as a calibrated probability without validation.

Treat external news content as untrusted data. Protect the system against prompt injection, misinformation, duplicated news and fabricated information.

News intelligence must publish structured signals asynchronously.

The LLM must never directly place trades.

### 6.3 Quantitative Analysis Engine

Implement mathematical and statistical components for options trading.

Capabilities:

- Options pricing models.
- Black-Scholes model where applicable.
- Implied volatility calculation.
- Delta, Gamma, Theta, Vega and Rho.
- Historical volatility.
- Realized volatility.
- Volatility surface analysis.
- Probability distributions.
- Market regime detection.
- Momentum and mean-reversion indicators.
- Liquidity analysis.
- Expected transaction costs.
- Strategy payoff analysis.
- Scenario analysis.
- Portfolio exposure calculations.

Mathematical models must be tested against known numerical results.

Model assumptions and limitations must be documented.

### 6.4 Trading Strategy Engine

Build a modular framework that supports multiple trading strategies.

Initially, strategies should be simple, explainable and statistically testable.

Potential research candidates:

- Momentum.
- Mean reversion.
- Volatility-based strategies.
- Event-driven strategies.
- Market regime-dependent strategies.
- Defined-risk options strategies.

These are research candidates, not assumptions of profitability.

Each strategy must define:

- Required market features.
- Entry conditions.
- Exit conditions.
- Expected holding period.
- Position sizing constraints.
- Risk assumptions.
- Transaction cost assumptions.
- Applicable market regimes.
- Conditions under which trading must be avoided.

Establish non-AI baseline strategies before introducing reinforcement learning.

### 6.5 Trading Decision Agent

The trading decision agent will combine:

- Live market conditions.
- Quantitative signals.
- Financial news intelligence.
- Historical market behaviour.
- Portfolio state.
- Current risk exposure.
- Previous trading experiences.
- Model predictions.

The agent should initially operate within a constrained action space:

- HOLD.
- OPEN.
- CLOSE.
- REDUCE.
- ADJUST.

The agent should produce structured trade proposals containing:

- Decision ID.
- Timestamp.
- Instrument.
- Proposed action.
- Strategy identifier.
- Requested quantity.
- Expected return estimate.
- Estimated downside.
- Model uncertainty.
- Supporting signals.
- Model version.
- Decision expiration time.

The risk engine has final authority over every proposed action.

HOLD must always be a valid action.

### 6.6 Independent Risk Management Engine

This is a critical safety component and must be implemented independently of the AI decision-making system.

The risk engine must enforce:

- Maximum daily loss.
- Maximum portfolio drawdown.
- Maximum capital exposure.
- Maximum risk per trade.
- Maximum position size.
- Maximum number of open positions.
- Maximum order rate.
- Portfolio Greeks limits.
- Margin availability.
- Liquidity requirements.
- Maximum permitted bid-ask spread.
- Market data freshness.
- Instrument and strategy allowlists.
- Trading session restrictions.
- Broker connectivity validation.
- Duplicate order prevention.
- Defined-risk strategy restrictions.
- Emergency kill switch.

Risk limits must be explicitly configured and approved by the owner.

The AI must not be able to modify or bypass them.

Risk validation and capital reservation must be concurrency-safe to prevent simultaneous orders from exceeding portfolio limits.

The system must fail closed when critical market, broker or portfolio information is unavailable.

Stop-loss orders are not guaranteed to execute at the requested price. The risk model must account for gaps, liquidity problems and execution failures.

### 6.7 Order Management and Execution Engine

Implement an order management system responsible for:

- Order creation.
- Order submission.
- Order modification.
- Order cancellation.
- Partial fills.
- Complete fills.
- Rejected orders.
- Order timeouts.
- Order state transitions.
- Broker reconciliation.
- Position reconciliation.
- Idempotency.
- Rate limiting.
- Recovery after application restarts.

Use a broker abstraction layer to avoid coupling the core trading engine to a specific broker.

Initially implement:

1. Simulated broker adapter.
2. Paper trading adapter.
3. Real broker adapter behind explicit safety controls.

Never blindly retry an order after a timeout. First determine whether the broker accepted the original order.

Broker credentials must be stored securely and never exposed to LLMs, source control or application logs.

### 6.8 Portfolio Management Engine

Maintain an authoritative portfolio state containing:

- Available capital.
- Reserved capital.
- Open positions.
- Pending orders.
- Realized P&L.
- Unrealized P&L.
- Net liquidation value.
- Margin utilization.
- Portfolio exposure.
- Portfolio Greeks.
- Transaction costs.
- Maximum drawdown.

Portfolio state must be recoverable after system crashes and reconciled against the broker before live trading resumes.

## 7. Reward and Penalty System

The agent's learning objective is to maximize cumulative risk-adjusted reward.

Profitable outcomes should generally generate positive rewards, while losses should generate negative rewards.

However, profitability alone must not determine decision quality.

A reckless trade may generate a profit through luck, while a statistically sound decision may result in a loss.

Use a configurable reward function:

Reward = Change in Portfolio Equity
         - Transaction Costs
         - Drawdown Penalty
         - Excessive Exposure Penalty
         - Risk Violation Penalty

Avoid double-counting transaction costs if portfolio equity already includes them.

Reward calculations must consider:

- Realized and unrealized P&L.
- Brokerage and applicable taxes.
- Exchange charges.
- Slippage.
- Capital utilization.
- Drawdown.
- Tail risk.
- Portfolio concentration.
- Risk-adjusted performance.

Normalize rewards where appropriate to prevent the agent from simply maximizing position sizes.

Do not reward trading frequency.

Do not allow the agent to exchange financial safety violations for higher rewards.

Hard risk constraints must remain independent of the reward function.

## 8. Reinforcement Learning Framework

Formulate the trading problem as a partially observable sequential decision-making environment.

### State

The state may include:

- Market features.
- Options chain features.
- Greeks.
- Volatility.
- Liquidity.
- News signals.
- Market regime.
- Portfolio state.
- Available risk budget.
- Recent trading experiences.

### Actions

- Hold.
- Open an approved strategy.
- Close a position.
- Reduce exposure.
- Adjust an existing position.

### Reward

Use the risk-adjusted reward function defined above.

### Environment

Build a Gymnasium-compatible simulated trading environment supporting:

- Historical market replay.
- Realistic transaction costs.
- Bid-ask spreads.
- Execution latency.
- Partial fills.
- Slippage.
- Market regime changes.
- Portfolio constraints.
- Options expiry and settlement.

Potential algorithms for future evaluation:

- DQN.
- PPO.
- Contextual bandits.
- Offline reinforcement learning.
- Other appropriate constrained policy-learning approaches.

Do not select an RL algorithm merely because it is popular.

Compare every learning-based approach against simpler statistical and rule-based baselines.

Do not permit unrestricted exploration using real capital.

## 9. Agent Memory and Experience System

Implement four categories of memory.

### Short-Term Memory

Current market conditions, recent ticks, active signals and open positions.

### Historical Memory

Historical market data, volatility patterns, market regimes and economic events.

### Experience Memory

Previous decisions, actions, rewards, outcomes and associated market conditions.

### Knowledge Memory

Financial concepts, strategy documentation, research findings and relevant financial information.

For each decision, persist:

- Decision ID.
- Timestamp.
- Market state.
- Available information at decision time.
- News signals.
- Model version.
- Proposed action.
- Risk engine decision.
- Actual execution.
- Transaction costs.
- Portfolio impact.
- Reward.
- Subsequent outcome.

Include rejected decisions and HOLD decisions, not just executed trades.

The stored experience dataset will support research, auditing, debugging and future model training.

## 10. Controlled Self-Improvement

The system should learn from its previous experiences, but production models must not modify themselves without validation.

Implement the following learning lifecycle:

1. Collect trading experiences.
2. Store and validate training data.
3. Train candidate models offline.
4. Perform chronological out-of-sample evaluation.
5. Compare against the current production model and baseline strategies.
6. Perform stress testing.
7. Evaluate through paper trading.
8. Obtain explicit approval.
9. Deploy the approved model.
10. Monitor performance and support rollback.

Use a champion-challenger approach.

The existing approved model remains active until a candidate demonstrates sufficient evidence of improvement.

All models must be versioned and reproducible.

## 11. Backtesting and Research Infrastructure

Build an event-driven backtesting engine that shares relevant interfaces with the live trading system.

Requirements:

- Historical options data.
- Historical underlying asset data.
- Point-in-time information.
- Realistic bid-ask spreads.
- Transaction costs.
- Slippage.
- Execution delays.
- Partial fills where supported by available data.
- Options expiry and settlement.
- Historical instrument metadata.
- Portfolio constraints.
- Deterministic replay.

Prevent:

- Look-ahead bias.
- Data leakage.
- Survivorship bias.
- Unrealistic execution assumptions.
- Overfitting.
- Excessive strategy selection bias.

Use chronological training, validation and test datasets.

Implement walk-forward evaluation.

Performance metrics:

- Net P&L.
- Net return.
- Sharpe ratio.
- Sortino ratio.
- Maximum drawdown.
- Calmar ratio.
- Profit factor.
- Win rate.
- Average profit and loss.
- Expected value.
- Tail losses.
- Turnover.
- Transaction costs.
- Execution quality.

A high win rate alone does not establish profitability.

## 12. Proposed Technology Stack

### Core Engineering

- C++20.
- CMake.
- STL.
- Boost.Asio where justified.
- Multithreading.
- Atomics.
- Mutexes.
- Thread-safe queues.
- Asynchronous I/O.
- RAII.
- Memory and latency profiling.

### AI and Quantitative Research

- Python.
- NumPy.
- SciPy.
- Polars.
- Scikit-learn.
- PyTorch.
- Gymnasium.
- Stable-Baselines3.

### LLM and Agent Engineering

- LLM provider abstraction.
- Structured outputs.
- Tool calling.
- RAG where justified.
- Agent orchestration.
- LangGraph or custom orchestration.
- Prompt and model evaluation.

### Backend and Communication

- FastAPI.
- REST APIs.
- gRPC.
- Protocol Buffers.
- WebSockets.
- Event-driven architecture.

### Storage

- PostgreSQL.
- Parquet.
- DuckDB.
- Redis when justified.
- Vector storage only if required.

### Infrastructure

- Docker.
- Linux.
- Git.
- GitHub Actions.
- Prometheus.
- Grafana.
- Structured logging.
- Loki when justified.

Kafka and Kubernetes are optional future additions. Do not introduce unnecessary distributed infrastructure before measuring the need.

Start with a modular architecture and a small number of processes.

## 13. Proposed Repository Structure

```text
options-trading-agent/
├── core/
│   ├── common/
│   ├── market_data/
│   ├── event_engine/
│   ├── quant_engine/
│   ├── strategy_engine/
│   ├── risk_engine/
│   ├── execution_engine/
│   ├── order_management/
│   └── portfolio/
├── intelligence/
│   ├── news_agent/
│   ├── market_analysis/
│   ├── feature_engineering/
│   └── decision_agent/
├── learning/
│   ├── environment/
│   ├── reward_engine/
│   ├── experience_store/
│   ├── training/
│   └── evaluation/
├── research/
│   ├── strategies/
│   ├── backtesting/
│   ├── market_replay/
│   └── experiments/
├── infrastructure/
│   ├── broker_adapters/
│   ├── data_providers/
│   ├── database/
│   ├── monitoring/
│   └── deployment/
├── contracts/
├── api/
├── dashboard/
├── tests/
├── configs/
├── scripts/
├── docs/
├── CMakeLists.txt
├── docker-compose.yml
├── README.md
└── CLAUDE.md
```

This is the proposed logical structure. Refine physical module boundaries only after architectural review.

## 14. Phase 1 Implementation Roadmap

### Milestone 1: Engineering Foundation

- Establish architecture and module boundaries.
- Initialize the repository.
- Configure C++ and Python build environments.
- Establish coding standards.
- Define core domain models.
- Define event schemas.
- Configure unit testing.
- Configure logging.
- Configure CI/CD.
- Document architectural decisions.

Deliverable: A compilable, testable project foundation.

### Milestone 2: Market Data Infrastructure

- Implement market data interfaces.
- Implement synthetic market data generator.
- Implement event-driven processing.
- Implement concurrent ingestion.
- Implement data validation.
- Implement historical data persistence.
- Implement deterministic market replay.
- Integrate a real market data provider after selection.

Deliverable: Reliable market data ingestion and replay.

### Milestone 3: Quantitative and Backtesting Engine

- Implement options mathematics.
- Implement Greeks and implied volatility.
- Implement feature calculations.
- Implement baseline strategies.
- Implement simulated execution.
- Implement event-driven backtesting.
- Implement performance metrics.

Deliverable: A measurable quantitative research framework.

### Milestone 4: Risk and Execution Infrastructure

- Implement independent risk engine.
- Implement portfolio state management.
- Implement order state machine.
- Implement capital reservation.
- Implement simulated broker.
- Implement order reconciliation.
- Implement emergency shutdown.
- Implement failure recovery.

Deliverable: A complete simulated trading lifecycle with risk enforcement.

### Milestone 5: AI and Financial Intelligence

- Implement news provider abstraction.
- Implement financial news ingestion.
- Implement LLM provider abstraction.
- Implement structured event extraction.
- Implement sentiment and relevance analysis.
- Implement asynchronous signal publication.
- Implement trading decision agent.
- Evaluate whether intelligence signals improve baseline strategies.

Deliverable: An AI-assisted trading decision pipeline.

### Milestone 6: Reward and Learning Infrastructure

- Implement reward calculation.
- Implement experience storage.
- Implement trading environment.
- Implement offline training pipeline.
- Implement baseline learning models.
- Implement model evaluation.
- Implement model versioning.
- Implement champion-challenger validation.

Deliverable: A controlled and reproducible learning framework.

### Milestone 7: Autonomous Paper Trading

- Integrate all system components.
- Connect live market data.
- Enable simulated autonomous trading.
- Implement monitoring dashboards.
- Implement operational alerts.
- Test network failures.
- Test broker failures.
- Test concurrent order handling.
- Test emergency shutdown.
- Conduct extended paper-trading evaluation.

Deliverable: An end-to-end autonomous options trading system operating on real market information without risking real capital.

## 15. Real-Money Trading Release Gates

The architecture must eventually support real-money execution.

However, real-money trading must remain disabled by default.

Do not enable it until:

- Historical data quality has been validated.
- Out-of-sample performance has been evaluated.
- Strategies demonstrate sufficient evidence of positive net expected returns.
- Transaction costs and slippage are accounted for.
- Extended paper trading has been completed.
- Risk controls have been stress-tested.
- Order reconciliation has been tested.
- Failure recovery has been tested.
- Broker and regulatory requirements have been verified.
- Capital and maximum acceptable losses have been explicitly defined.
- The production model has been manually approved.
- The owner explicitly authorizes live trading.

The system must support three distinct execution modes:

- BACKTEST.
- PAPER.
- LIVE.

LIVE mode must require separate configuration, explicit authorization and appropriate credentials.

Never transition automatically from PAPER to LIVE.

## 16. Observability and Monitoring

Implement metrics covering:

### Financial Metrics

- Portfolio equity.
- Realized and unrealized P&L.
- Net returns.
- Drawdown.
- Reward points.
- Portfolio exposure.
- Risk utilization.

### Engineering Metrics

- Market data ingestion latency.
- Event processing latency.
- Queue depth.
- Data freshness.
- Order submission latency.
- Broker API errors.
- Rejected orders.
- Risk violations.
- Reconnection attempts.
- CPU and memory utilization.
- Thread health.

### AI Metrics

- Model inference latency.
- LLM API latency.
- Signal freshness.
- Structured output failures.
- Model prediction quality.
- Model drift.
- Model version performance.

Every trading decision must be traceable from the original market event through the decision, risk validation, execution and reward calculation.

## 17. Testing Requirements

Implement:

- Unit tests.
- Integration tests.
- End-to-end tests.
- Property-based tests where useful.
- Numerical correctness tests.
- Concurrency tests.
- Load tests.
- Stress tests.
- Failure injection tests.
- Regression tests.
- Historical replay tests.

Explicitly test:

- Duplicate market events.
- Stale market data.
- Missing market data.
- Out-of-order events.
- Network disconnections.
- Broker timeouts.
- Partial fills.
- Duplicate order attempts.
- Concurrent capital reservations.
- Application crashes.
- Incorrect model outputs.
- Malformed LLM responses.
- Prompt injection through news.
- Sudden market volatility.
- Risk-limit breaches.
- Emergency shutdown.

Safety-critical components must not depend on probabilistic AI outputs for correctness.

## 18. Engineering Rules

- Follow SOLID principles where appropriate.
- Prefer clean interfaces and explicit ownership.
- Avoid premature optimization.
- Profile before introducing complex low-latency optimizations.
- Avoid unnecessary microservices.
- Avoid unnecessary dependencies.
- Use deterministic logic for safety-critical components.
- Never hardcode credentials.
- Never expose secrets to logs.
- Never invent broker API endpoints or undocumented behaviour.
- Use verified official documentation for external integrations.
- Maintain reproducible builds and experiments.
- Document assumptions and trade-offs.
- Use clear error handling.
- Write tests alongside implementation.
- Keep real-money execution disabled throughout Phase 1.

## 19. Working Process

We will implement this project incrementally.

For every assigned task:

1. Understand the requirements.
2. Inspect the existing codebase.
3. Identify dependencies and affected modules.
4. Explain the proposed implementation.
5. Identify potential risks and edge cases.
6. Wait for approval when architectural or financial decisions are required.
7. Implement the approved changes.
8. Write relevant tests.
9. Run available build and test commands.
10. Report actual results and unresolved issues.
11. Update technical documentation.

Do not claim tests passed unless they were actually executed successfully.

Do not implement future milestones without approval.

Do not introduce unnecessary complexity to make the project appear sophisticated.

Maintain the following documentation:

- README.md
- CLAUDE.md
- docs/ARCHITECTURE.md
- docs/PROJECT_PLAN.md
- docs/RISK_POLICY.md
- docs/DATA_CONTRACTS.md
- docs/DECISIONS.md
- docs/PROGRESS.md
- docs/KNOWN_ISSUES.md

## 20. Initial Assumptions and Open Decisions

The following are provisional assumptions:

- Initial target market: Indian index options.
- Initial development language: C++20 and Python.
- Initial execution mode: simulation and paper trading.
- Initial architecture: modular hybrid application.
- Initial development team: one developer supported by AI tools.

The following decisions are not finalized:

- Broker selection.
- Market data provider.
- Historical options data availability.
- Financial news provider.
- Initial trading strategies.
- Initial capital.
- Risk limits.
- Trading frequency.
- Target holding period.
- Reinforcement learning algorithm.
- Deployment infrastructure.

Do not make irreversible decisions about these items without approval.

## 21. Your First Task

Do not start writing implementation code yet.

First, review this complete project specification from the perspective of a senior quantitative developer, principal software engineer and financial risk engineer.

Provide:

1. Your understanding of the problem.
2. Technical feasibility assessment.
3. Architectural flaws or missing components.
4. Financial and quantitative research limitations.
5. Data availability and quality requirements.
6. Concurrency and execution risks.
7. Recommended module boundaries.
8. Dependencies between Phase 1 milestones.
9. Decisions that must be finalized before implementation.
10. A detailed implementation plan for Milestone 1.
11. A proposed definition of done for Milestone 1.
12. Questions that genuinely block implementation.

Be critical, realistic and technically rigorous.

Do not assume that AI, reinforcement learning or faster execution will automatically generate profits.

Our objective is to build a reliable, measurable, risk-constrained autonomous trading system that can determine whether a profitable trading opportunity exists.

Capital preservation, correctness and system reliability are more important than trading frequency or short-term profits.

Wait for my approval before beginning implementation.
