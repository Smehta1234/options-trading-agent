# Architecture Review — Conditional Approval

> **Historical record (2026-11-25).** Preserved as review context. Where any statement
> here conflicts with current documents, `docs/DECISIONS.md` and the authoritative
> docs take precedence (e.g. reward semantics were corrected on 2026-11-28 — see
> [REWARD_DESIGN.md](../REWARD_DESIGN.md)).

Reviewer: ChatGPT, acting as principal system architect and technical decision-maker.
Date: 2026-11-25. Status: conditionally approved; revised architecture delivered 2026-11-25,
awaiting final approval before Milestone 1.

## 1. Approved Architectural Decisions

- Hybrid C++20 and Python architecture.
- Intraday-only trading.
- Staged capital deployment.
- Single-writer deterministic C++ event loop.
- Asynchronous I/O threads.
- Independent C++ risk engine.
- Append-only event log.
- Protocol Buffers for shared contracts.
- ZeroMQ for local inter-process communication.
- Python-based financial news and LLM intelligence.
- Offline quantitative research and model training.
- BACKTEST, PAPER and LIVE execution modes.
- Real-money execution disabled throughout Phase 1.

## 2. Point-Based Reward System — Mandatory Core Component

The primary learning objective of the trading agent is to maximize cumulative risk-adjusted reward points.

This is a fundamental project requirement and must be explicitly represented in the system architecture.

Implement a dedicated Reward Engine and Experience Store.

The following principles apply:

- Profitable financial outcomes generate positive base points.
- Losing financial outcomes generate negative base points.
- Larger net profits generate larger positive base rewards.
- Larger net losses generate larger negative base rewards.
- Reward magnitude must account for the task, capital at risk and objectively measurable decision quality.
- Excessive exposure and drawdown generate additional penalties.
- Attempted violations of hard risk constraints are rejected and recorded.
- Profitable but reckless decisions must not be incorrectly reinforced.
- HOLD must remain a valid action.
- The system must optimize long-term cumulative reward rather than short-term profit.

Proposed reward function:

Reward Points = Normalized Net Financial Outcome
              + Validated Task Quality Adjustment
              - Excessive Risk Penalty
              - Drawdown Penalty
              - Risk Violation Penalty

Task-specific evaluation scores must initially remain separate from the primary financial reward until validated.

Calculate financial rewards from authoritative portfolio equity changes after transaction costs.

Avoid double-counting P&L, slippage, costs and drawdown across overlapping decisions.

Explicitly define reward timing and credit assignment for trade entry, position management, partial fills, trade exit and HOLD decisions.

The reward engine must be deterministic, configurable, auditable and version-controlled.

The agent cannot modify its own reward function.

## 3. Experience-Based Learning

Persist the following information for every relevant decision:

- Decision ID.
- Timestamp.
- Market state.
- Options chain state.
- Financial news signals available at decision time.
- Task type.
- Proposed action.
- Model version.
- Expected outcome.
- Risk engine verdict.
- Actual execution.
- Actual financial outcome.
- Transaction costs.
- Reward components.
- Total reward points.
- Next market state.
- Portfolio impact.

Record executed, rejected and HOLD decisions.

Do not incorrectly treat unexecuted hypothetical profits as actual realized rewards.

The learning pipeline must follow:

Experience Collection
→ Reward Calculation
→ Experience Store
→ Offline Training
→ Out-of-Sample Validation
→ Champion-Challenger Comparison
→ Paper Trading
→ Manual Approval
→ Model Deployment

No unrestricted online reinforcement learning or experimentation using real capital.

## 4. Real-Time Market Intelligence

Do not restrict market observation to one-minute bars.

Separate the following frequencies:

- Market data ingestion: every received tick.
- Risk monitoring: event-driven.
- Order processing: event-driven.
- Emergency exits: event-driven.
- Feature calculation: configurable.
- Strategy evaluation: initially one minute, configurable.
- News intelligence: asynchronous.
- Reward computation: relevant portfolio transitions.
- Model training: offline.

The agent must consume real-time market information, including options chain data, bid-ask prices, volume, open interest, volatility, Greeks, liquidity and market regime features.

Financial news and macroeconomic intelligence must be timestamped and have explicit validity periods.

The LLM must never block the execution path.

## 5. Capital Deployment

The staged capital deployment concept is approved.

The proposed 10%, 25%, 40% and 60% allocation ladder is not yet approved.

The proposed per-trade, daily and weekly loss thresholds are also not yet approved.

These values remain unresolved until capital requirements, minimum contract sizes, strategy risk and historical performance are understood.

Promotion must require more than elapsed trading days.

Include:

- Positive net expected returns.
- Sufficient statistical evidence.
- Out-of-sample performance.
- Drawdown analysis.
- Tail-risk analysis.
- Execution quality.
- Market regime coverage.
- Explicit owner approval.

Define automatic demotion and halt conditions.

The AI must never increase its own allocation or modify risk limits.

## 6. Failure Handling

Do not automatically continue baseline trading when Python crashes.

Default to blocking new entries for strategies whose required intelligence or decision components are unavailable.

Permit independently validated C++ baseline strategies to continue only if explicitly configured and all their dependencies remain healthy.

Separate restrictions on new entries from risk-reducing exit actions.

The system must handle:

- Stale market data.
- Python crashes.
- LLM failures.
- C++ process crashes.
- Broker disconnections.
- Unknown order states.
- Event log failures.
- Invalid model outputs.
- Uncertain portfolio states.

Introduce an independent watchdog capable of detecting engine failure.

Document what emergency recovery is possible during broker or exchange outages.

## 7. Messaging and Durability

ZeroMQ is approved for Phase 1, but plain PUB/SUB is not sufficient for critical trading commands.

Use PUB/SUB for non-critical snapshot streams and heartbeats.

Critical trade proposals and control messages require explicit acknowledgement, correlation IDs, sequence numbers, expiry checks and duplicate protection.

Order and financial state events require durable recording.

Define crash-consistency guarantees, persistence boundaries and recovery procedures.

The engine must reconcile unresolved orders and positions with the broker before permitting new exposure after a restart.

## 8. Intraday Constraints

Intraday-only trading is approved.

However, force-flat cannot guarantee successful execution during outages or illiquid market conditions.

Implement configurable trading-session restrictions, entry cutoffs, forced-exit attempts, position reconciliation and emergency escalation.

Handle partial fills and multi-leg execution failures.

Avoid hardcoding exchange and broker timings.

## 9. Research and Model Validation

Establish conventional statistical and rule-based strategies before integrating RL-based trading decisions.

Compare:

- Non-AI baseline strategies.
- Quantitative ML strategies.
- News-enhanced strategies.
- Reinforcement learning strategies.

Every additional AI component must demonstrate measurable improvement after realistic transaction costs.

Do not assume a strategy is profitable merely because its reward increases during training.

## 10. Required Documentation

Update the architectural documentation to include:

- Explicit Reward Engine.
- Experience Store.
- Learning lifecycle.
- Agent decision lifecycle.
- Real-time market intelligence.
- Concurrency boundaries.
- Message delivery guarantees.
- Risk invariants.
- Capital deployment policy.
- Failure handling.
- Intraday exit recovery.
- Model deployment lifecycle.
- Open technical and financial decisions.

Maintain:

- docs/ARCHITECTURE.md
- docs/DECISIONS.md
- docs/PROJECT_PLAN.md
- docs/RISK_POLICY.md
- docs/REWARD_DESIGN.md
- docs/DATA_CONTRACTS.md
- docs/FAILURE_HANDLING.md
- docs/PROGRESS.md
- docs/KNOWN_ISSUES.md

## 11. Next Task

Revise the proposed architecture based on this review.

Then provide:

1. Updated system architecture.
2. Updated C++ and Python module boundaries.
3. Updated data and decision flow.
4. Reward Engine and Experience Store design.
5. Revised failure-handling matrix.
6. Proposed event contracts.
7. Revised Phase 1 roadmap.
8. Detailed Milestone 1 implementation specification.
9. Acceptance criteria for Milestone 1.
10. Remaining unresolved decisions.

Do not start implementation code yet.

Document any disagreements with the architectural review, explaining the technical reasoning.

Wait for final approval of the revised architecture before starting Milestone 1.

The project objective remains building a self-improving, real-time, risk-constrained autonomous options trading agent whose internal learning objective is to maximize cumulative points aligned with sustainable financial performance.
