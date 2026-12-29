// Per-message contract rules (P03): primitive types, critical semantics,
// durable event invariants, and the rule inventory's negative cases.
#include <limits>

#include "test_support.hpp"

namespace agota::contracts::testing {
namespace {

namespace v1 = ::agota::contracts::v1;

using v1::BarClose;
using v1::CorporateActionEvent;
using v1::CorrectionEvent;
using v1::CurrencyCode;
using v1::CurrencyConversionRecord;
using v1::DecisionExperienceRecord;
using v1::EquityCheckpoint;
using v1::EvidenceItem;
using v1::ExchangeRate;
using v1::FillEvent;
using v1::FXMarkEvent;
using v1::IntelligenceExchangeEvent;
using v1::Money;
using v1::OrderIntent;
using v1::OrderUpdate;
using v1::PortfolioSnapshot;
using v1::Price;
using v1::Quantity;
using v1::RewardEvent;
using v1::RiskDecision;
using v1::RiskViolationEvent;
using v1::TradeProposal;

constexpr std::int64_t kNs = 1798121730000000000;

Price inr_price(std::int64_t units) {
    Price price;
    price.set_currency(CurrencyCode::CURRENCY_CODE_INR);
    price.set_units(units);
    return price;
}

Money inr_money(std::int64_t minor) {
    Money money;
    money.set_currency(CurrencyCode::CURRENCY_CODE_INR);
    money.set_minor_units(minor);
    return money;
}

ExchangeRate usd_inr_rate() {
    ExchangeRate rate;
    rate.set_source(CurrencyCode::CURRENCY_CODE_USD);
    rate.set_target(CurrencyCode::CURRENCY_CODE_INR);
    rate.set_numerator(665);
    rate.set_denominator(8);
    return rate;
}

TradeProposal base_proposal(v1::OrderAction action) {
    TradeProposal proposal;
    proposal.mutable_proposal_id()->set_value("prop-rule");
    proposal.mutable_decision_id()->set_value("dec-rule");
    proposal.set_originating_agent("us-agent");
    proposal.mutable_venue()->set_market(v1::MARKET_US);
    proposal.mutable_venue()->set_exchange(v1::EXCHANGE_NASDAQ);
    proposal.mutable_instrument()->set_value("AAPL");
    proposal.set_action(action);
    proposal.mutable_decision_time()->set_epoch_nanoseconds(kNs);
    proposal.mutable_expires_at()->set_epoch_nanoseconds(kNs + 60000000000LL);
    return proposal;
}

// --- shared primitives --------------------------------------------------------

TEST(PrimitiveRules, MoneyRequiresKnownCurrency) {
    Money money = inr_money(-12345);
    EXPECT_TRUE(validate(money).ok());  // signed money is legal
    money.clear_currency();
    EXPECT_TRUE(has_rule(validate(money), "money.currency"));
    money.set_currency(static_cast<CurrencyCode>(99));
    EXPECT_TRUE(has_rule(validate(money), "money.currency"));
}

TEST(PrimitiveRules, PriceRejectsNegativeUnitsAndUnknownCurrency) {
    Price price = inr_price(0);
    EXPECT_TRUE(validate(price).ok());  // zero is legitimate
    price.set_units(-1);
    EXPECT_TRUE(has_rule(validate(price), "price.rule"));
    price = inr_price(3500250000);
    price.clear_currency();
    EXPECT_TRUE(has_rule(validate(price), "price.rule"));
}

TEST(PrimitiveRules, QuantityRejectsNegativeUnits) {
    Quantity quantity;
    quantity.set_units(-5);
    EXPECT_TRUE(has_rule(validate(quantity), "quantity.rule"));
    quantity.set_units(0);
    EXPECT_TRUE(validate(quantity).ok());
}

TEST(ExchangeRateRules, RequiresDistinctValidPositiveBoundedTerms) {
    EXPECT_TRUE(validate(usd_inr_rate()).ok());
    ExchangeRate rate = usd_inr_rate();
    rate.set_target(CurrencyCode::CURRENCY_CODE_USD);
    EXPECT_TRUE(has_rule(validate(rate), "exchangerate.same_currency"));
    rate = usd_inr_rate();
    rate.set_source(static_cast<CurrencyCode>(99));
    EXPECT_TRUE(has_rule(validate(rate), "exchangerate.currency"));
    rate = usd_inr_rate();
    rate.set_numerator(0);
    EXPECT_TRUE(has_rule(validate(rate), "exchangerate.numerator"));
    rate = usd_inr_rate();
    rate.set_denominator(-1);
    EXPECT_TRUE(has_rule(validate(rate), "exchangerate.denominator"));
    rate = usd_inr_rate();
    rate.set_numerator(1'000'000'000'000'001LL);  // 10^15 + 1 exceeds kMaxRateTerm
    EXPECT_TRUE(has_rule(validate(rate), "exchangerate.term_bound"));
    rate.set_numerator(1'000'000'000'000'000LL);  // exactly 10^15 is allowed
    EXPECT_TRUE(validate(rate).ok());
}

TEST(CurrencyConversionRules, ReproducesTheP02ConversionPath) {
    CurrencyConversionRecord record;
    *record.mutable_source_amount() = [] {
        Money money;
        money.set_currency(CurrencyCode::CURRENCY_CODE_USD);
        money.set_minor_units(10001000);  // 100.010000 USD
        return money;
    }();
    *record.mutable_converted_amount() = [] {
        Money money;
        money.set_currency(CurrencyCode::CURRENCY_CODE_INR);
        money.set_minor_units(831333);  // 8,313.33 INR (ties-even from 8313.33125)
        return money;
    }();
    *record.mutable_rate() = usd_inr_rate();
    record.set_rounding_mode(v1::ROUNDING_MODE_NEAREST_TIES_EVEN);
    record.set_rate_source("pinned-daily-usdinr");
    record.mutable_rate_timestamp()->set_epoch_nanoseconds(kNs);
    record.mutable_available_from()->set_epoch_nanoseconds(kNs + 1);
    EXPECT_TRUE(validate(record).ok());

    // Amounts must match the rate's declared direction.
    *record.mutable_source_amount() = inr_money(10001000);
    EXPECT_TRUE(has_rule(validate(record), "conversionrecord.pair_mismatch"));
    *record.mutable_source_amount() = [] {
        Money money;
        money.set_currency(CurrencyCode::CURRENCY_CODE_USD);
        money.set_minor_units(10001000);
        return money;
    }();
    // available_from may equal rate_timestamp but never precede it.
    record.mutable_available_from()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(validate(record).ok());
    record.mutable_available_from()->set_epoch_nanoseconds(kNs - 1);
    EXPECT_TRUE(has_rule(validate(record), "conversionrecord.time_order"));
    // Rounding mode is mandatory.
    record.mutable_available_from()->set_epoch_nanoseconds(kNs + 1);
    record.set_rounding_mode(v1::ROUNDING_MODE_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(record), "conversionrecord.rounding_mode"));
}

// --- critical -----------------------------------------------------------------

TEST(ProposalRules, MarketFacingActionsRequireQuantityAndPrice) {
    TradeProposal proposal = base_proposal(v1::ORDER_ACTION_BUY);
    proposal.mutable_quantity()->set_units(100000000);
    proposal.mutable_proposed_price()->CopyFrom(inr_price(1));
    EXPECT_TRUE(validate(proposal).ok());
    proposal.clear_quantity();
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.quantity_required"));
    proposal.mutable_quantity()->set_units(100000000);
    proposal.clear_proposed_price();
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.proposed_price_required"));
}

TEST(ProposalRules, HoldAndStayFlatMustNotCarryQuantityOrPrice) {
    TradeProposal proposal = base_proposal(v1::ORDER_ACTION_HOLD);
    proposal.clear_quantity();
    proposal.clear_proposed_price();
    EXPECT_TRUE(validate(proposal).ok());
    proposal.mutable_quantity()->set_units(100000000);
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.quantity_forbidden"));
    proposal.clear_quantity();
    proposal.mutable_proposed_price()->CopyFrom(inr_price(1));
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.proposed_price_forbidden"));
}

TEST(ProposalRules, ExpiryMustStrictlyFollowDecisionTime) {
    TradeProposal proposal = base_proposal(v1::ORDER_ACTION_SELL);
    proposal.mutable_quantity()->set_units(1);
    proposal.mutable_proposed_price()->CopyFrom(inr_price(1));
    EXPECT_TRUE(validate(proposal).ok());
    proposal.mutable_expires_at()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.expiry_order"));
    proposal.mutable_expires_at()->set_epoch_nanoseconds(kNs - 1);
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.expiry_order"));
}

TEST(ProposalRules, MetricsHaveDocumentedUnitsAndRanges) {
    TradeProposal proposal = base_proposal(v1::ORDER_ACTION_BUY);
    proposal.mutable_quantity()->set_units(100000000);
    proposal.mutable_proposed_price()->CopyFrom(inr_price(1));
    proposal.set_estimated_risk_bps(-1);
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.estimated_risk"));
    proposal.set_estimated_risk_bps(250);
    proposal.set_confidence_micro(1'000'001);
    EXPECT_TRUE(has_rule(validate(proposal), "tradeproposal.confidence"));
    proposal.set_confidence_micro(1'000'000);
    EXPECT_TRUE(validate(proposal).ok());
    proposal.set_expected_return_bps(-120);  // signed expected return is legal
    EXPECT_TRUE(validate(proposal).ok());
}

TEST(RiskDecisionRules, MissingOrUnknownVerdictNeverImpliesApproval) {
    RiskDecision decision;
    decision.mutable_risk_decision_id()->set_value("riskd-rule");
    decision.mutable_proposal_id()->set_value("prop-rule");
    decision.set_verdict(v1::RISK_VERDICT_APPROVED);
    decision.mutable_decision_time()->set_epoch_nanoseconds(kNs);
    decision.set_risk_config_version(7);
    EXPECT_TRUE(validate(decision).ok());
    decision.set_verdict(v1::RISK_VERDICT_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(decision), "riskdecision.verdict"));
    decision.set_verdict(static_cast<v1::RiskVerdict>(42));
    EXPECT_TRUE(has_rule(validate(decision), "riskdecision.verdict"));
    decision.set_verdict(v1::RISK_VERDICT_REJECTED);
    decision.clear_risk_config_version();
    EXPECT_TRUE(has_rule(validate(decision), "riskdecision.config_reference"));
    decision.set_risk_config_hash("riskconfig-v7-a1b2c3");
    EXPECT_TRUE(validate(decision).ok());
}

TEST(ProposalAckRules, StatusIsExplicit) {
    v1::ProposalAck ack;
    ack.mutable_proposal_id()->set_value("prop-rule");
    ack.set_status(v1::ACK_STATUS_ACCEPTED);
    ack.mutable_received_at()->set_epoch_nanoseconds(kNs);
    ack.set_acked_by("risk-gateway");
    EXPECT_TRUE(validate(ack).ok());
    ack.set_status(v1::ACK_STATUS_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(ack), "proposalack.status"));
    ack.set_status(static_cast<v1::AckStatus>(77));
    EXPECT_TRUE(has_rule(validate(ack), "proposalack.status"));
}

TEST(ControlRules, CommandAndAckPair) {
    v1::ControlCommand command;
    command.mutable_command_id()->set_value("ctrl-rule");
    command.set_action(v1::CONTROL_ACTION_HALT_TRADING);
    command.mutable_issued_at()->set_epoch_nanoseconds(kNs);
    command.mutable_expires_at()->set_epoch_nanoseconds(kNs + 1);
    command.set_issued_by("watchdog");
    EXPECT_TRUE(validate(command).ok());
    command.set_action(v1::CONTROL_ACTION_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(command), "controlcommand.action"));
    command.set_action(v1::CONTROL_ACTION_HALT_TRADING);
    command.mutable_expires_at()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(has_rule(validate(command), "controlcommand.expiry_order"));

    v1::ControlAck ack;
    ack.mutable_command_id()->set_value("ctrl-rule");
    ack.set_status(v1::CONTROL_ACK_STATUS_APPLIED);
    ack.mutable_completed_at()->set_epoch_nanoseconds(kNs);
    ack.set_acked_by("engine-core");
    EXPECT_TRUE(validate(ack).ok());
    ack.set_status(static_cast<v1::ControlAckStatus>(99));
    EXPECT_TRUE(has_rule(validate(ack), "controlack.status"));
}

// --- durable ------------------------------------------------------------------

TEST(MarketDataEventRules, DetailMustMatchKindAndTimeMustFlowForward) {
    v1::MarketDataEvent event;
    event.set_kind(v1::MARKET_DATA_KIND_TICK);
    event.mutable_instrument()->set_value("TCS");
    event.mutable_venue()->set_market(v1::MARKET_INDIA);
    event.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    event.mutable_event_time()->set_epoch_nanoseconds(kNs);
    event.mutable_received_time()->set_epoch_nanoseconds(kNs + 1);
    event.set_quality(v1::DATA_QUALITY_FRESH);
    v1::MarketTick& tick = *event.mutable_tick();
    tick.mutable_instrument()->set_value("TCS");
    tick.mutable_venue()->set_market(v1::MARKET_INDIA);
    tick.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    *tick.mutable_price() = inr_price(3500250000);
    tick.mutable_event_time()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(validate(event).ok());

    event.set_kind(v1::MARKET_DATA_KIND_BAR);
    EXPECT_TRUE(has_rule(validate(event), "marketdataevent.detail_mismatch"));
    event.set_kind(v1::MARKET_DATA_KIND_TICK);
    event.mutable_received_time()->set_epoch_nanoseconds(kNs - 1);
    EXPECT_TRUE(has_rule(validate(event), "marketdataevent.time_order"));
    event.mutable_received_time()->set_epoch_nanoseconds(kNs + 1);
    event.clear_tick();
    EXPECT_TRUE(has_rule(validate(event), "marketdataevent.detail"));
}

TEST(OrderIntentRules, LimitRequiresPriceAndMarketForbidsIt) {
    OrderIntent intent;
    intent.mutable_intent_id()->set_value("intent-rule");
    intent.mutable_order_id()->set_value("ord-rule");
    intent.mutable_venue()->set_market(v1::MARKET_INDIA);
    intent.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    intent.mutable_instrument()->set_value("TCS");
    intent.set_side(v1::ORDER_SIDE_BUY);
    intent.set_order_type(v1::ORDER_TYPE_LIMIT);
    intent.mutable_quantity()->set_units(100000000);
    *intent.mutable_limit_price() = inr_price(3500250000);
    intent.set_time_in_force(v1::TIME_IN_FORCE_IOC);
    intent.mutable_created_at()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(validate(intent).ok());
    intent.clear_limit_price();
    EXPECT_TRUE(has_rule(validate(intent), "orderintent.limit_price_required"));
    intent.set_order_type(v1::ORDER_TYPE_MARKET);
    EXPECT_TRUE(validate(intent).ok());
    *intent.mutable_limit_price() = inr_price(3500250000);
    EXPECT_TRUE(has_rule(validate(intent), "orderintent.limit_price_forbidden"));
}

TEST(OrderUpdateRules, UnknownIsLegitimateButUnspecifiedIsNot) {
    OrderUpdate update;
    update.mutable_order_id()->set_value("ord-rule");
    update.set_execution_state(v1::EXECUTION_STATE_UNKNOWN);
    update.mutable_update_time()->set_epoch_nanoseconds(kNs);
    update.mutable_venue()->set_market(v1::MARKET_US);
    update.mutable_venue()->set_exchange(v1::EXCHANGE_NASDAQ);
    update.mutable_instrument()->set_value("AAPL");
    update.set_reason("submission timed out; state unknown");
    EXPECT_TRUE(validate(update).ok());
    EXPECT_EQ(update.execution_state(), v1::EXECUTION_STATE_UNKNOWN);
    update.set_execution_state(v1::EXECUTION_STATE_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(update), "orderupdate.execution_state"));
    update.set_execution_state(static_cast<v1::ExecutionState>(42));
    EXPECT_TRUE(has_rule(validate(update), "orderupdate.execution_state"));
    update.set_execution_state(v1::EXECUTION_STATE_PARTIALLY_FILLED);
    update.mutable_cumulative_filled_quantity()->set_units(-1);
    EXPECT_TRUE(has_rule(validate(update), "orderupdate.cumulative_filled_quantity"));
}

TEST(FillRules, QuantityPriceAndFeesAreConstrained) {
    FillEvent fill;
    fill.mutable_fill_id()->set_value("fill-rule");
    fill.mutable_order_id()->set_value("ord-rule");
    fill.mutable_venue()->set_market(v1::MARKET_INDIA);
    fill.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    fill.mutable_instrument()->set_value("TCS");
    fill.set_side(v1::ORDER_SIDE_SELL);
    fill.mutable_quantity()->set_units(50000000);
    *fill.mutable_price() = inr_price(3501000000);
    fill.mutable_fill_time()->set_epoch_nanoseconds(kNs);
    v1::FeeLine& fee = *fill.add_fees();
    fee.set_kind(v1::FEE_KIND_TAX);
    *fee.mutable_amount() = inr_money(6300);
    EXPECT_TRUE(validate(fill).ok());

    fill.mutable_quantity()->set_units(0);
    EXPECT_TRUE(has_rule(validate(fill), "fillevent.quantity"));
    fill.mutable_quantity()->set_units(50000000);
    fill.mutable_price()->set_units(0);
    EXPECT_TRUE(has_rule(validate(fill), "fillevent.price"));
    *fill.mutable_price() = inr_price(3501000000);
    fee.mutable_amount()->set_minor_units(-1);
    EXPECT_TRUE(has_rule(validate(fill), "feeline.amount"));
    fee.set_kind(v1::FEE_KIND_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(fill), "feeline.kind"));
}

TEST(PositionTransitionRules, CauseIsExplicit) {
    v1::PositionTransition transition;
    transition.mutable_instrument()->set_value("TCS");
    transition.mutable_venue()->set_market(v1::MARKET_INDIA);
    transition.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    transition.mutable_from_quantity()->set_units(200000000);
    transition.mutable_to_quantity()->set_units(150000000);
    transition.set_cause(v1::POSITION_CHANGE_CAUSE_TRADE);
    transition.mutable_transition_time()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(validate(transition).ok());
    transition.set_cause(v1::POSITION_CHANGE_CAUSE_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(transition), "positiontransition.cause"));
}

TEST(CorporateActionRules, RatiosAndCashAreKindSpecific) {
    CorporateActionEvent action;
    action.mutable_instrument()->set_value("RELIANCE");
    action.mutable_venue()->set_market(v1::MARKET_INDIA);
    action.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    action.set_action(v1::CORPORATE_ACTION_KIND_STOCK_SPLIT);
    action.mutable_effective_at()->set_epoch_nanoseconds(kNs);
    action.set_ratio_numerator(2);
    action.set_ratio_denominator(1);
    EXPECT_TRUE(validate(action).ok());
    action.set_ratio_denominator(2);  // 1:1 forbidden for splits
    EXPECT_TRUE(has_rule(validate(action), "corporateaction.ratio"));
    action.set_ratio_denominator(1);
    action.set_action(v1::CORPORATE_ACTION_KIND_SYMBOL_CHANGE);
    EXPECT_TRUE(has_rule(validate(action), "corporateaction.ratio_forbidden"));
    action.clear_ratio_numerator();
    action.clear_ratio_denominator();
    action.set_action(v1::CORPORATE_ACTION_KIND_DIVIDEND_CASH);
    EXPECT_TRUE(has_rule(validate(action), "corporateaction.cash_required"));
    action.mutable_cash_amount()->set_currency(CurrencyCode::CURRENCY_CODE_USD);
    action.mutable_cash_amount()->set_minor_units(25);
    EXPECT_TRUE(validate(action).ok());
    action.mutable_cash_amount()->set_minor_units(-25);
    EXPECT_TRUE(has_rule(validate(action), "corporateaction.cash"));
}

TEST(SettlementRules, CycleIsExplicit) {
    v1::SettlementStateEvent settlement;
    settlement.mutable_instrument()->set_value("TCS");
    settlement.mutable_venue()->set_market(v1::MARKET_INDIA);
    settlement.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    settlement.set_cycle(v1::SETTLEMENT_CYCLE_T_PLUS_1);
    settlement.mutable_settled_quantity()->set_units(50000000);
    settlement.mutable_pending_quantity()->set_units(0);
    settlement.mutable_settlement_date()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(validate(settlement).ok());
    settlement.set_cycle(v1::SETTLEMENT_CYCLE_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(settlement), "settlementstate.cycle"));
}

TEST(FxMarkRules, PlaneAndTimeOrderAreEnforced) {
    FXMarkEvent mark;
    *mark.mutable_rate() = usd_inr_rate();
    mark.set_plane(v1::FX_PLANE_ACCOUNTING);
    mark.mutable_mark_time()->set_epoch_nanoseconds(kNs);
    mark.mutable_available_from()->set_epoch_nanoseconds(kNs + 1);
    mark.set_rate_source("pinned-daily-usdinr");
    EXPECT_TRUE(validate(mark).ok());
    mark.set_plane(v1::FX_PLANE_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(mark), "fxmarkevent.plane"));
    mark.set_plane(v1::FX_PLANE_RISK);
    mark.mutable_available_from()->set_epoch_nanoseconds(kNs - 1);
    EXPECT_TRUE(has_rule(validate(mark), "fxmarkevent.time_order"));
}

TEST(EquityCheckpointRules, CanonicalCurrencyAndMarketScoping) {
    EquityCheckpoint checkpoint;
    checkpoint.mutable_checkpoint_id()->set_value("ckpt-rule");
    checkpoint.set_level(v1::CHECKPOINT_LEVEL_GLOBAL_DAILY);
    checkpoint.mutable_as_of()->set_epoch_nanoseconds(kNs);
    *checkpoint.mutable_equity() = inr_money(100279500);
    EXPECT_TRUE(validate(checkpoint).ok());

    checkpoint.mutable_equity()->set_currency(CurrencyCode::CURRENCY_CODE_USD);
    EXPECT_TRUE(has_rule(validate(checkpoint), "equitycheckpoint.equity_currency"));
    *checkpoint.mutable_equity() = inr_money(100279500);

    checkpoint.set_level(v1::CHECKPOINT_LEVEL_MARKET_CLOSE);
    EXPECT_TRUE(has_rule(validate(checkpoint), "equitycheckpoint.market_required"));
    checkpoint.set_market(v1::MARKET_INDIA);
    EXPECT_TRUE(validate(checkpoint).ok());
    checkpoint.set_level(v1::CHECKPOINT_LEVEL_GLOBAL_DAILY);
    EXPECT_TRUE(has_rule(validate(checkpoint), "equitycheckpoint.market_forbidden"));
    checkpoint.clear_market();

    checkpoint.mutable_deposits()->CopyFrom(inr_money(-1));
    EXPECT_TRUE(has_rule(validate(checkpoint), "equitycheckpoint.deposits"));
    *checkpoint.mutable_deposits() = inr_money(0);
    EXPECT_TRUE(validate(checkpoint).ok());  // zero deposits are present-and-legal
    *checkpoint.mutable_deposits() = inr_money(5000000);
    checkpoint.mutable_withdrawals()->CopyFrom(inr_money(-1));
    EXPECT_TRUE(has_rule(validate(checkpoint), "equitycheckpoint.withdrawals"));
}

TEST(RewardRules, CheckpointReferenceIsRequiredAndPenaltiesSubtractOnly) {
    RewardEvent reward;
    reward.mutable_reward_id()->set_value("reward-rule");
    reward.mutable_checkpoint_id()->set_value("ckpt-rule");
    reward.set_reward_config_hash("rewardconfig-v3-ff00aa");
    reward.set_financial_points_micro(10'000'000);
    reward.set_penalty_drawdown_micro(-5'000'000);
    EXPECT_TRUE(validate(reward).ok());
    reward.clear_checkpoint_id();
    EXPECT_TRUE(has_rule(validate(reward), "rewardevent.checkpoint_id"));
    reward.mutable_checkpoint_id()->set_value("ckpt-rule");
    reward.set_penalty_violation_micro(1);  // positive penalty is impossible
    EXPECT_TRUE(has_rule(validate(reward), "rewardevent.penalty_violation"));
    reward.set_penalty_violation_micro(0);
    EXPECT_TRUE(validate(reward).ok());
}

TEST(RiskViolationRules, SeverityAndPolicyAreExplicit) {
    RiskViolationEvent violation;
    violation.mutable_violation_id()->set_value("viol-rule");
    violation.set_violated_policy("MAX_SINGLE_ORDER_NOTIONAL");
    violation.set_severity(v1::VIOLATION_SEVERITY_HARD);
    violation.mutable_detection_time()->set_epoch_nanoseconds(kNs);
    violation.set_blocked_action(v1::ORDER_ACTION_BUY);
    EXPECT_TRUE(validate(violation).ok());
    violation.set_severity(v1::VIOLATION_SEVERITY_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(violation), "riskviolation.severity"));
    violation.set_severity(v1::VIOLATION_SEVERITY_HARD);
    violation.clear_blocked_action();
    EXPECT_TRUE(validate(violation).ok());  // blocked_action optional
}

TEST(EvidenceRules, ProvenanceTimeOrderAndConfidence) {
    EvidenceItem item;
    item.set_reference("news-item-5521");
    item.set_source("news-ingest");
    item.mutable_published_at()->set_epoch_nanoseconds(kNs);
    item.mutable_available_from()->set_epoch_nanoseconds(kNs);
    item.mutable_expires_at()->set_epoch_nanoseconds(kNs + 1);
    item.set_confidence_micro(780000);
    EXPECT_TRUE(validate(item).ok());
    item.mutable_available_from()->set_epoch_nanoseconds(kNs - 1);
    EXPECT_TRUE(has_rule(validate(item), "evidenceitem.time_order"));
    item.mutable_available_from()->set_epoch_nanoseconds(kNs);
    item.mutable_expires_at()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(has_rule(validate(item), "evidenceitem.expiry_order"));
    item.mutable_expires_at()->set_epoch_nanoseconds(kNs + 1);
    item.set_confidence_micro(1'000'001);
    EXPECT_TRUE(has_rule(validate(item), "evidenceitem.confidence"));
    item.set_confidence_micro(1'000'000);
    item.clear_source();
    EXPECT_TRUE(has_rule(validate(item), "evidenceitem.source"));
}

TEST(DecisionExperienceRules, VerdictAndOutcomeAreCheckedWhenPresent) {
    DecisionExperienceRecord record;
    record.mutable_decision_id()->set_value("dec-rule");
    record.mutable_decided_at()->set_epoch_nanoseconds(kNs);
    record.set_originating_agent("us-agent");
    record.set_verdict(v1::RISK_VERDICT_APPROVED);
    record.set_outcome(v1::DECISION_OUTCOME_POSITIVE);
    EXPECT_TRUE(validate(record).ok());
    record.set_verdict(v1::RISK_VERDICT_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(record), "decisionexperience.verdict"));
    record.clear_verdict();
    EXPECT_TRUE(validate(record).ok());  // verdict may be absent pre-decision
    record.set_outcome(v1::DECISION_OUTCOME_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(record), "decisionexperience.outcome"));
    record.clear_outcome();
    record.add_reward_event_references();
    EXPECT_TRUE(has_rule(validate(record), "decisionexperience.reward_reference"));
}

TEST(IntelligenceExchangeRules, ProvenanceIsRequired) {
    IntelligenceExchangeEvent exchange;
    exchange.mutable_exchange_id()->set_value("intel-rule");
    exchange.set_from_agent("us-agent");
    exchange.set_to_agent("india-agent");
    exchange.set_kind(v1::INTEL_KIND_FINDING);
    exchange.set_payload_reference("artifact-intel-0001");
    EXPECT_TRUE(has_rule(validate(exchange), "intelligenceexchange.provenance"));
    EvidenceItem& provenance = *exchange.mutable_provenance();
    provenance.set_reference("news-item-5521");
    provenance.set_source("news-ingest");
    EXPECT_TRUE(validate(exchange).ok());
    exchange.set_kind(static_cast<v1::IntelKind>(42));
    EXPECT_TRUE(has_rule(validate(exchange), "intelligenceexchange.kind"));
}

TEST(ThesisRules, StatementAndValidityAreConstrained) {
    v1::ThesisRecordEvent thesis;
    thesis.set_thesis_id("thesis-aapl-2026-48");
    thesis.set_thesis_type(v1::THESIS_TYPE_ENTRY);
    thesis.set_statement("US mega-cap IT spend momentum supports a long bias.");
    thesis.mutable_created_at()->set_epoch_nanoseconds(kNs);
    thesis.set_validity_state(v1::THESIS_VALIDITY_ACTIVE);
    EXPECT_TRUE(validate(thesis).ok());
    thesis.set_statement("");
    EXPECT_TRUE(has_rule(validate(thesis), "thesisrecord.statement"));
    thesis.set_statement(std::string(4097, 'x'));
    EXPECT_TRUE(has_rule(validate(thesis), "thesisrecord.statement"));
    thesis.set_statement("valid");
    thesis.set_validity_state(static_cast<v1::ThesisValidity>(99));
    EXPECT_TRUE(has_rule(validate(thesis), "thesisrecord.validity_state"));
}

TEST(SignalRules, AvailabilityFollowsReceipt) {
    v1::SignalReceivedEvent signal;
    signal.mutable_signal_id()->set_value("signal-rule");
    signal.set_source("us-agent");
    signal.set_kind(v1::SIGNAL_KIND_NEWS);
    signal.set_payload_reference("artifact-intel-0001");
    signal.mutable_received_at()->set_epoch_nanoseconds(kNs);
    signal.mutable_available_from()->set_epoch_nanoseconds(kNs + 1);
    EXPECT_TRUE(validate(signal).ok());
    signal.mutable_available_from()->set_epoch_nanoseconds(kNs - 1);
    EXPECT_TRUE(has_rule(validate(signal), "signalreceived.time_order"));
}

TEST(CorrectionRules, RewardTreatmentIsRequired) {
    CorrectionEvent correction;
    correction.mutable_correction_id()->set_value("corr-ev-rule");
    correction.set_kind(v1::CORRECTION_KIND_FEE_MIS_BILLING);
    *correction.mutable_amount() = inr_money(12000);
    correction.set_reward_treatment(v1::REWARD_TREATMENT_REWARD_EXCLUDED);
    correction.mutable_finalized_at()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(validate(correction).ok());
    correction.set_reward_treatment(v1::REWARD_TREATMENT_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(correction), "correctionevent.reward_treatment"));
    correction.set_reward_treatment(v1::REWARD_TREATMENT_REWARD_INCLUDED);
    EXPECT_TRUE(validate(correction).ok());
    correction.clear_amount();
    EXPECT_TRUE(has_rule(validate(correction), "correctionevent.amount"));
}

TEST(SessionAndConfigRules, EnumsAreExplicit) {
    v1::SessionEvent session;
    session.set_market(v1::MARKET_INDIA);
    session.set_state(v1::SESSION_STATE_OPEN);
    session.mutable_session_date()->set_epoch_nanoseconds(kNs);
    session.mutable_transition_time()->set_epoch_nanoseconds(kNs);
    session.set_venue(v1::EXCHANGE_NSE);
    EXPECT_TRUE(validate(session).ok());
    session.set_state(v1::SESSION_STATE_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(session), "sessionevent.state"));

    v1::ConfigVersionEvent config;
    config.set_config_kind(v1::CONFIG_KIND_RISK);
    config.set_config_hash("riskconfig-v7-a1b2c3");
    config.mutable_activated_at()->set_epoch_nanoseconds(kNs);
    config.set_activated_by("owner");
    EXPECT_TRUE(validate(config).ok());
    config.clear_config_hash();
    EXPECT_TRUE(has_rule(validate(config), "configversion.config_hash"));
}

TEST(PortfolioSnapshotRules, ConsolidatedEquityIsInr) {
    PortfolioSnapshot portfolio;
    portfolio.mutable_as_of()->set_epoch_nanoseconds(kNs);
    *portfolio.mutable_consolidated_equity() = inr_money(100279500);
    portfolio.set_quality(v1::DATA_QUALITY_FRESH);
    EXPECT_TRUE(validate(portfolio).ok());
    portfolio.mutable_consolidated_equity()->set_currency(CurrencyCode::CURRENCY_CODE_USD);
    EXPECT_TRUE(has_rule(validate(portfolio), "portfoliosnapshot.equity_currency"));
    *portfolio.mutable_consolidated_equity() = inr_money(100279500);
    portfolio.set_quality(v1::DATA_QUALITY_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(portfolio), "portfoliosnapshot.quality"));
    portfolio.set_quality(v1::DATA_QUALITY_CONSERVATIVE_MARK);
    auto& position = *portfolio.add_positions();
    position.mutable_instrument()->set_value("AAPL");
    position.mutable_venue()->set_market(v1::MARKET_US);
    position.mutable_venue()->set_exchange(v1::EXCHANGE_NASDAQ);
    position.mutable_quantity()->set_units(150000000);
    EXPECT_TRUE(validate(portfolio).ok());
    position.mutable_quantity()->set_units(-1);
    EXPECT_TRUE(has_rule(validate(portfolio), "portfoliosnapshot.position_quantity"));
}

TEST(HeartbeatRules, StateIsExplicit) {
    v1::HeartbeatInfo info;
    info.set_component("engine-core");
    info.set_state(v1::SERVICE_STATE_RUNNING);
    info.mutable_as_of()->set_epoch_nanoseconds(0);  // epoch zero is legitimate
    v1::EngineHeartbeat heartbeat;
    *heartbeat.mutable_status() = info;
    EXPECT_TRUE(validate(heartbeat).ok());
    info.set_state(v1::SERVICE_STATE_UNSPECIFIED);
    *heartbeat.mutable_status() = info;
    EXPECT_TRUE(has_rule(validate(heartbeat), "heartbeatinfo.state"));
}

TEST(BarRules, TimeOrderIsEnforced) {
    BarClose bar;
    bar.mutable_instrument()->set_value("RELIANCE");
    bar.mutable_venue()->set_market(v1::MARKET_INDIA);
    bar.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    bar.set_period(v1::BAR_PERIOD_DAILY);
    *bar.mutable_open() = inr_price(3500250000);
    *bar.mutable_high() = inr_price(3510100000);
    *bar.mutable_low() = inr_price(3498750000);
    *bar.mutable_close() = inr_price(3509900000);
    bar.mutable_volume()->set_units(1250000);
    bar.mutable_open_time()->set_epoch_nanoseconds(kNs);
    bar.mutable_close_time()->set_epoch_nanoseconds(kNs + 1);
    EXPECT_TRUE(validate(bar).ok());
    bar.mutable_close_time()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(has_rule(validate(bar), "barclose.time_order"));
    bar.set_period(v1::BAR_PERIOD_UNSPECIFIED);
    EXPECT_TRUE(has_rule(validate(bar), "barclose.period"));
}

TEST(SnapshotRules, OptionalPricesAreIndependent) {
    v1::MarketSnapshot snapshot;
    snapshot.mutable_instrument()->set_value("TCS");
    snapshot.mutable_venue()->set_market(v1::MARKET_INDIA);
    snapshot.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    snapshot.mutable_event_time()->set_epoch_nanoseconds(kNs);
    EXPECT_TRUE(validate(snapshot).ok());  // all three prices optional
    snapshot.mutable_bid()->CopyFrom(inr_price(-1));
    EXPECT_TRUE(has_rule(validate(snapshot), "marketsnapshot.bid"));
}

}  // namespace
}  // namespace agota::contracts::testing
