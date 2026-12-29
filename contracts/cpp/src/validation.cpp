// Contract-boundary structural validation (see validation.hpp for scope).
// Rule identifiers are stable and shared with the Python implementation;
// the full table is documented in docs/DATA_CONTRACTS.md.
#include "agota/contracts/validation.hpp"

#include <cstdint>
#include <string_view>
#include <utility>

namespace agota::contracts {
namespace {

using agota::contracts::v1::AckStatus;
using agota::contracts::v1::AlternativeConsidered;
using agota::contracts::v1::BarClose;
using agota::contracts::v1::BarPeriod;
using agota::contracts::v1::CheckpointLevel;
using agota::contracts::v1::ConfigKind;
using agota::contracts::v1::ConfigVersionEvent;
using agota::contracts::v1::ControlAck;
using agota::contracts::v1::ControlAckStatus;
using agota::contracts::v1::ControlAction;
using agota::contracts::v1::ControlCommand;
using agota::contracts::v1::CorporateActionEvent;
using agota::contracts::v1::CorporateActionKind;
using agota::contracts::v1::CorrectionEvent;
using agota::contracts::v1::CorrectionKind;
using agota::contracts::v1::CurrencyCode;
using agota::contracts::v1::CurrencyConversionEvent;
using agota::contracts::v1::CurrencyConversionRecord;
using agota::contracts::v1::DataQuality;
using agota::contracts::v1::DecisionExperienceRecord;
using agota::contracts::v1::DecisionOutcome;
using agota::contracts::v1::DeliveryClass;
using agota::contracts::v1::EngineHeartbeat;
using agota::contracts::v1::Envelope;
using agota::contracts::v1::EquityCheckpoint;
using agota::contracts::v1::EvidenceItem;
using agota::contracts::v1::Exchange;
using agota::contracts::v1::ExchangeRate;
using agota::contracts::v1::ExecutionState;
using agota::contracts::v1::FeeKind;
using agota::contracts::v1::FeeLine;
using agota::contracts::v1::FillEvent;
using agota::contracts::v1::FillId;
using agota::contracts::v1::FXMarkEvent;
using agota::contracts::v1::FxPlane;
using agota::contracts::v1::HeartbeatInfo;
using agota::contracts::v1::IntelHeartbeat;
using agota::contracts::v1::IntelKind;
using agota::contracts::v1::IntelligenceExchangeEvent;
using agota::contracts::v1::Market;
using agota::contracts::v1::MarketDataEvent;
using agota::contracts::v1::MarketDataKind;
using agota::contracts::v1::MarketSnapshot;
using agota::contracts::v1::MarketTick;
using agota::contracts::v1::MarketVenue;
using agota::contracts::v1::Money;
using agota::contracts::v1::OrderAction;
using agota::contracts::v1::OrderIntent;
using agota::contracts::v1::OrderSide;
using agota::contracts::v1::OrderType;
using agota::contracts::v1::OrderUpdate;
using agota::contracts::v1::PayloadType;
using agota::contracts::v1::PortfolioSnapshot;
using agota::contracts::v1::PositionChangeCause;
using agota::contracts::v1::PositionTransition;
using agota::contracts::v1::Price;
using agota::contracts::v1::ProposalAck;
using agota::contracts::v1::ProposalId;
using agota::contracts::v1::Quantity;
using agota::contracts::v1::RewardEvent;
using agota::contracts::v1::RewardTreatment;
using agota::contracts::v1::RiskDecision;
using agota::contracts::v1::RiskVerdict;
using agota::contracts::v1::RiskViolationEvent;
using agota::contracts::v1::RoundingMode;
using agota::contracts::v1::ServiceState;
using agota::contracts::v1::SessionEvent;
using agota::contracts::v1::SessionState;
using agota::contracts::v1::SettlementCycle;
using agota::contracts::v1::SettlementStateEvent;
using agota::contracts::v1::SignalKind;
using agota::contracts::v1::SignalReceivedEvent;
using agota::contracts::v1::ThesisRecordEvent;
using agota::contracts::v1::ThesisType;
using agota::contracts::v1::ThesisValidity;
using agota::contracts::v1::TimeInForce;
using agota::contracts::v1::Timestamp;
using agota::contracts::v1::TradeProposal;
using agota::contracts::v1::ViolationSeverity;

constexpr std::int64_t kMaxRateTerm = 1'000'000'000'000'000LL;  // 10^15
constexpr std::int64_t kMaxConfidenceMicro = 1'000'000LL;
constexpr std::int64_t kMaxNoteBytes = 4096;
constexpr std::int64_t kMaxSubjectBytes = 512;

bool is_valid_identifier_impl(std::string_view value) {
    if (value.empty() || value.size() > 64) {
        return false;
    }
    for (const char c : value) {
        const auto b = static_cast<unsigned char>(c);
        if (b < 0x21 || b > 0x7E) {
            return false;
        }
    }
    return true;
}

bool known(CurrencyCode v) {
    switch (v) {
        case CurrencyCode::CURRENCY_CODE_UNSPECIFIED:
        case CurrencyCode::CURRENCY_CODE_INR:
        case CurrencyCode::CURRENCY_CODE_USD:
            return true;
        default:
            return false;
    }
}

bool known(Market v) {
    switch (v) {
        case Market::MARKET_UNSPECIFIED:
        case Market::MARKET_INDIA:
        case Market::MARKET_US:
            return true;
        default:
            return false;
    }
}

bool known(Exchange v) {
    switch (v) {
        case Exchange::EXCHANGE_UNSPECIFIED:
        case Exchange::EXCHANGE_NSE:
        case Exchange::EXCHANGE_BSE:
        case Exchange::EXCHANGE_NYSE:
        case Exchange::EXCHANGE_NASDAQ:
            return true;
        default:
            return false;
    }
}

bool known(RoundingMode v) {
    switch (v) {
        case RoundingMode::ROUNDING_MODE_UNSPECIFIED:
        case RoundingMode::ROUNDING_MODE_TOWARD_ZERO:
        case RoundingMode::ROUNDING_MODE_FLOOR:
        case RoundingMode::ROUNDING_MODE_CEILING:
        case RoundingMode::ROUNDING_MODE_NEAREST_TIES_EVEN:
            return true;
        default:
            return false;
    }
}

bool known(DataQuality v) {
    switch (v) {
        case DataQuality::DATA_QUALITY_UNSPECIFIED:
        case DataQuality::DATA_QUALITY_FRESH:
        case DataQuality::DATA_QUALITY_STALE:
        case DataQuality::DATA_QUALITY_CONSERVATIVE_MARK:
        case DataQuality::DATA_QUALITY_GAPPED:
            return true;
        default:
            return false;
    }
}

bool known(ServiceState v) {
    switch (v) {
        case ServiceState::SERVICE_STATE_UNSPECIFIED:
        case ServiceState::SERVICE_STATE_STARTING:
        case ServiceState::SERVICE_STATE_RUNNING:
        case ServiceState::SERVICE_STATE_DEGRADED:
        case ServiceState::SERVICE_STATE_STOPPING:
            return true;
        default:
            return false;
    }
}

bool known(BarPeriod v) {
    switch (v) {
        case BarPeriod::BAR_PERIOD_UNSPECIFIED:
        case BarPeriod::BAR_PERIOD_MIN_1:
        case BarPeriod::BAR_PERIOD_MIN_5:
        case BarPeriod::BAR_PERIOD_MIN_15:
        case BarPeriod::BAR_PERIOD_MIN_60:
        case BarPeriod::BAR_PERIOD_SESSION:
        case BarPeriod::BAR_PERIOD_DAILY:
            return true;
        default:
            return false;
    }
}

bool known(OrderAction v) {
    switch (v) {
        case OrderAction::ORDER_ACTION_UNSPECIFIED:
        case OrderAction::ORDER_ACTION_BUY:
        case OrderAction::ORDER_ACTION_SELL:
        case OrderAction::ORDER_ACTION_HOLD:
        case OrderAction::ORDER_ACTION_REDUCE:
        case OrderAction::ORDER_ACTION_STAY_FLAT:
            return true;
        default:
            return false;
    }
}

bool known(AckStatus v) {
    switch (v) {
        case AckStatus::ACK_STATUS_UNSPECIFIED:
        case AckStatus::ACK_STATUS_ACCEPTED:
        case AckStatus::ACK_STATUS_REJECTED_DUPLICATE:
        case AckStatus::ACK_STATUS_REJECTED_EXPIRED:
        case AckStatus::ACK_STATUS_REJECTED_MALFORMED:
        case AckStatus::ACK_STATUS_REJECTED_OTHER:
            return true;
        default:
            return false;
    }
}

bool known(RiskVerdict v) {
    switch (v) {
        case RiskVerdict::RISK_VERDICT_UNSPECIFIED:
        case RiskVerdict::RISK_VERDICT_APPROVED:
        case RiskVerdict::RISK_VERDICT_REJECTED:
            return true;
        default:
            return false;
    }
}

bool known(ControlAction v) {
    switch (v) {
        case ControlAction::CONTROL_ACTION_UNSPECIFIED:
        case ControlAction::CONTROL_ACTION_PAUSE_ENTRIES:
        case ControlAction::CONTROL_ACTION_RESUME_ENTRIES:
        case ControlAction::CONTROL_ACTION_HALT_TRADING:
        case ControlAction::CONTROL_ACTION_RESUME_TRADING:
        case ControlAction::CONTROL_ACTION_REQUEST_SNAPSHOT:
            return true;
        default:
            return false;
    }
}

bool known(ControlAckStatus v) {
    switch (v) {
        case ControlAckStatus::CONTROL_ACK_STATUS_UNSPECIFIED:
        case ControlAckStatus::CONTROL_ACK_STATUS_ACCEPTED:
        case ControlAckStatus::CONTROL_ACK_STATUS_APPLIED:
        case ControlAckStatus::CONTROL_ACK_STATUS_REJECTED_UNKNOWN:
        case ControlAckStatus::CONTROL_ACK_STATUS_REJECTED_EXPIRED:
        case ControlAckStatus::CONTROL_ACK_STATUS_REJECTED_NOT_PERMITTED:
            return true;
        default:
            return false;
    }
}

bool known(MarketDataKind v) {
    switch (v) {
        case MarketDataKind::MARKET_DATA_KIND_UNSPECIFIED:
        case MarketDataKind::MARKET_DATA_KIND_TICK:
        case MarketDataKind::MARKET_DATA_KIND_BAR:
        case MarketDataKind::MARKET_DATA_KIND_SNAPSHOT:
            return true;
        default:
            return false;
    }
}

bool known(OrderSide v) {
    switch (v) {
        case OrderSide::ORDER_SIDE_UNSPECIFIED:
        case OrderSide::ORDER_SIDE_BUY:
        case OrderSide::ORDER_SIDE_SELL:
            return true;
        default:
            return false;
    }
}

bool known(OrderType v) {
    switch (v) {
        case OrderType::ORDER_TYPE_UNSPECIFIED:
        case OrderType::ORDER_TYPE_MARKET:
        case OrderType::ORDER_TYPE_LIMIT:
            return true;
        default:
            return false;
    }
}

bool known(TimeInForce v) {
    switch (v) {
        case TimeInForce::TIME_IN_FORCE_UNSPECIFIED:
        case TimeInForce::TIME_IN_FORCE_DAY:
        case TimeInForce::TIME_IN_FORCE_IOC:
        case TimeInForce::TIME_IN_FORCE_FOK:
            return true;
        default:
            return false;
    }
}

bool known(ExecutionState v) {
    switch (v) {
        case ExecutionState::EXECUTION_STATE_UNSPECIFIED:
        case ExecutionState::EXECUTION_STATE_PENDING_NEW:
        case ExecutionState::EXECUTION_STATE_ACKNOWLEDGED:
        case ExecutionState::EXECUTION_STATE_PARTIALLY_FILLED:
        case ExecutionState::EXECUTION_STATE_FILLED:
        case ExecutionState::EXECUTION_STATE_CANCELLED:
        case ExecutionState::EXECUTION_STATE_REJECTED:
        case ExecutionState::EXECUTION_STATE_EXPIRED:
        case ExecutionState::EXECUTION_STATE_UNKNOWN:
            return true;
        default:
            return false;
    }
}

bool known(FeeKind v) {
    switch (v) {
        case FeeKind::FEE_KIND_UNSPECIFIED:
        case FeeKind::FEE_KIND_BROKERAGE:
        case FeeKind::FEE_KIND_TAX:
        case FeeKind::FEE_KIND_EXCHANGE_FEE:
        case FeeKind::FEE_KIND_REGULATORY:
        case FeeKind::FEE_KIND_OTHER:
            return true;
        default:
            return false;
    }
}

bool known(PositionChangeCause v) {
    switch (v) {
        case PositionChangeCause::POSITION_CHANGE_CAUSE_UNSPECIFIED:
        case PositionChangeCause::POSITION_CHANGE_CAUSE_TRADE:
        case PositionChangeCause::POSITION_CHANGE_CAUSE_CORPORATE_ACTION:
        case PositionChangeCause::POSITION_CHANGE_CAUSE_SETTLEMENT:
        case PositionChangeCause::POSITION_CHANGE_CAUSE_MANUAL_CORRECTION:
        case PositionChangeCause::POSITION_CHANGE_CAUSE_TRANSFER:
            return true;
        default:
            return false;
    }
}

bool known(CorporateActionKind v) {
    switch (v) {
        case CorporateActionKind::CORPORATE_ACTION_KIND_UNSPECIFIED:
        case CorporateActionKind::CORPORATE_ACTION_KIND_STOCK_SPLIT:
        case CorporateActionKind::CORPORATE_ACTION_KIND_REVERSE_SPLIT:
        case CorporateActionKind::CORPORATE_ACTION_KIND_DIVIDEND_CASH:
        case CorporateActionKind::CORPORATE_ACTION_KIND_BONUS_ISSUE:
        case CorporateActionKind::CORPORATE_ACTION_KIND_RIGHTS_ISSUE:
        case CorporateActionKind::CORPORATE_ACTION_KIND_SYMBOL_CHANGE:
        case CorporateActionKind::CORPORATE_ACTION_KIND_DELISTING:
            return true;
        default:
            return false;
    }
}

bool known(SettlementCycle v) {
    switch (v) {
        case SettlementCycle::SETTLEMENT_CYCLE_UNSPECIFIED:
        case SettlementCycle::SETTLEMENT_CYCLE_T_PLUS_1:
        case SettlementCycle::SETTLEMENT_CYCLE_T_PLUS_2:
            return true;
        default:
            return false;
    }
}

bool known(FxPlane v) {
    switch (v) {
        case FxPlane::FX_PLANE_UNSPECIFIED:
        case FxPlane::FX_PLANE_ACCOUNTING:
        case FxPlane::FX_PLANE_RISK:
            return true;
        default:
            return false;
    }
}

bool known(CheckpointLevel v) {
    switch (v) {
        case CheckpointLevel::CHECKPOINT_LEVEL_UNSPECIFIED:
        case CheckpointLevel::CHECKPOINT_LEVEL_PERIODIC:
        case CheckpointLevel::CHECKPOINT_LEVEL_MARKET_CLOSE:
        case CheckpointLevel::CHECKPOINT_LEVEL_GLOBAL_DAILY:
        case CheckpointLevel::CHECKPOINT_LEVEL_EPISODE_TERMINAL:
            return true;
        default:
            return false;
    }
}

bool known(ViolationSeverity v) {
    switch (v) {
        case ViolationSeverity::VIOLATION_SEVERITY_UNSPECIFIED:
        case ViolationSeverity::VIOLATION_SEVERITY_SOFT:
        case ViolationSeverity::VIOLATION_SEVERITY_HARD:
            return true;
        default:
            return false;
    }
}

bool known(DecisionOutcome v) {
    switch (v) {
        case DecisionOutcome::DECISION_OUTCOME_UNSPECIFIED:
        case DecisionOutcome::DECISION_OUTCOME_POSITIVE:
        case DecisionOutcome::DECISION_OUTCOME_NEGATIVE:
        case DecisionOutcome::DECISION_OUTCOME_NEUTRAL:
        case DecisionOutcome::DECISION_OUTCOME_EXPIRED_UNACTIONED:
            return true;
        default:
            return false;
    }
}

bool known(IntelKind v) {
    switch (v) {
        case IntelKind::INTEL_KIND_UNSPECIFIED:
        case IntelKind::INTEL_KIND_FINDING:
        case IntelKind::INTEL_KIND_SIGNAL:
        case IntelKind::INTEL_KIND_HYPOTHESIS:
        case IntelKind::INTEL_KIND_ANALYSIS:
            return true;
        default:
            return false;
    }
}

bool known(ThesisType v) {
    switch (v) {
        case ThesisType::THESIS_TYPE_UNSPECIFIED:
        case ThesisType::THESIS_TYPE_ENTRY:
        case ThesisType::THESIS_TYPE_HOLD_REVIEW:
        case ThesisType::THESIS_TYPE_EXIT:
        case ThesisType::THESIS_TYPE_MARKET_REGIME:
            return true;
        default:
            return false;
    }
}

bool known(ThesisValidity v) {
    switch (v) {
        case ThesisValidity::THESIS_VALIDITY_UNSPECIFIED:
        case ThesisValidity::THESIS_VALIDITY_PROPOSED:
        case ThesisValidity::THESIS_VALIDITY_ACTIVE:
        case ThesisValidity::THESIS_VALIDITY_WEAKENED:
        case ThesisValidity::THESIS_VALIDITY_INVALIDATED:
        case ThesisValidity::THESIS_VALIDITY_RETIRED:
        case ThesisValidity::THESIS_VALIDITY_EXPIRED:
            return true;
        default:
            return false;
    }
}

bool known(SignalKind v) {
    switch (v) {
        case SignalKind::SIGNAL_KIND_UNSPECIFIED:
        case SignalKind::SIGNAL_KIND_AGENT_TO_AGENT:
        case SignalKind::SIGNAL_KIND_NEWS:
        case SignalKind::SIGNAL_KIND_COMPUTED:
            return true;
        default:
            return false;
    }
}

bool known(CorrectionKind v) {
    switch (v) {
        case CorrectionKind::CORRECTION_KIND_UNSPECIFIED:
        case CorrectionKind::CORRECTION_KIND_BROKER_ERROR:
        case CorrectionKind::CORRECTION_KIND_FEE_MIS_BILLING:
        case CorrectionKind::CORRECTION_KIND_MIS_POSTED_FILL:
        case CorrectionKind::CORRECTION_KIND_DATA_FIX:
        case CorrectionKind::CORRECTION_KIND_CORPORATE_ACTION_ADJUSTMENT:
            return true;
        default:
            return false;
    }
}

bool known(RewardTreatment v) {
    switch (v) {
        case RewardTreatment::REWARD_TREATMENT_UNSPECIFIED:
        case RewardTreatment::REWARD_TREATMENT_REWARD_EXCLUDED:
        case RewardTreatment::REWARD_TREATMENT_REWARD_INCLUDED:
            return true;
        default:
            return false;
    }
}

bool known(SessionState v) {
    switch (v) {
        case SessionState::SESSION_STATE_UNSPECIFIED:
        case SessionState::SESSION_STATE_PRE_OPEN:
        case SessionState::SESSION_STATE_OPEN:
        case SessionState::SESSION_STATE_CLOSED:
        case SessionState::SESSION_STATE_HOLIDAY:
        case SessionState::SESSION_STATE_HALF_DAY:
            return true;
        default:
            return false;
    }
}

bool known(ConfigKind v) {
    switch (v) {
        case ConfigKind::CONFIG_KIND_UNSPECIFIED:
        case ConfigKind::CONFIG_KIND_RISK:
        case ConfigKind::CONFIG_KIND_REWARD:
        case ConfigKind::CONFIG_KIND_SESSIONS:
        case ConfigKind::CONFIG_KIND_CURRENCIES:
        case ConfigKind::CONFIG_KIND_UNIVERSE:
        case ConfigKind::CONFIG_KIND_ENGINE:
            return true;
        default:
            return false;
    }
}

bool known(DeliveryClass v) {
    switch (v) {
        case DeliveryClass::DELIVERY_CLASS_UNSPECIFIED:
        case DeliveryClass::DELIVERY_CLASS_TELEMETRY:
        case DeliveryClass::DELIVERY_CLASS_CRITICAL:
        case DeliveryClass::DELIVERY_CLASS_DURABLE:
            return true;
        default:
            return false;
    }
}

bool known(PayloadType v) {
    switch (v) {
        case PayloadType::PAYLOAD_TYPE_UNSPECIFIED:
        case PayloadType::PAYLOAD_TYPE_MARKET_TICK:
        case PayloadType::PAYLOAD_TYPE_MARKET_SNAPSHOT:
        case PayloadType::PAYLOAD_TYPE_BAR_CLOSE:
        case PayloadType::PAYLOAD_TYPE_PORTFOLIO_SNAPSHOT:
        case PayloadType::PAYLOAD_TYPE_ENGINE_HEARTBEAT:
        case PayloadType::PAYLOAD_TYPE_INTEL_HEARTBEAT:
        case PayloadType::PAYLOAD_TYPE_TRADE_PROPOSAL:
        case PayloadType::PAYLOAD_TYPE_PROPOSAL_ACK:
        case PayloadType::PAYLOAD_TYPE_RISK_DECISION:
        case PayloadType::PAYLOAD_TYPE_CONTROL_COMMAND:
        case PayloadType::PAYLOAD_TYPE_CONTROL_ACK:
        case PayloadType::PAYLOAD_TYPE_MARKET_DATA_EVENT:
        case PayloadType::PAYLOAD_TYPE_ORDER_INTENT:
        case PayloadType::PAYLOAD_TYPE_ORDER_UPDATE:
        case PayloadType::PAYLOAD_TYPE_FILL_EVENT:
        case PayloadType::PAYLOAD_TYPE_POSITION_TRANSITION:
        case PayloadType::PAYLOAD_TYPE_CORPORATE_ACTION_EVENT:
        case PayloadType::PAYLOAD_TYPE_SETTLEMENT_STATE_EVENT:
        case PayloadType::PAYLOAD_TYPE_FX_MARK_EVENT:
        case PayloadType::PAYLOAD_TYPE_EQUITY_CHECKPOINT:
        case PayloadType::PAYLOAD_TYPE_REWARD_EVENT:
        case PayloadType::PAYLOAD_TYPE_RISK_VIOLATION_EVENT:
        case PayloadType::PAYLOAD_TYPE_DECISION_EXPERIENCE_RECORD:
        case PayloadType::PAYLOAD_TYPE_INTELLIGENCE_EXCHANGE_EVENT:
        case PayloadType::PAYLOAD_TYPE_THESIS_RECORD_EVENT:
        case PayloadType::PAYLOAD_TYPE_SIGNAL_RECEIVED_EVENT:
        case PayloadType::PAYLOAD_TYPE_CORRECTION_EVENT:
        case PayloadType::PAYLOAD_TYPE_SESSION_EVENT:
        case PayloadType::PAYLOAD_TYPE_CONFIG_VERSION_EVENT:
        case PayloadType::PAYLOAD_TYPE_CURRENCY_CONVERSION_EVENT:
            return true;
        default:
            return false;
    }
}

// --- shared field helpers ---------------------------------------------------

void check_identifier(const std::string& value, std::string_view rule, ValidationResult& out) {
    if (!is_valid_identifier_impl(value)) {
        out.add_issue(std::string(rule),
                      "identifier must be non-empty printable ASCII, at most 64 bytes");
    }
}

void check_optional_identifier(const std::string& value, bool present, std::string_view rule,
                               ValidationResult& out) {
    if (present) {
        check_identifier(value, rule, out);
    }
}

void check_note(std::string_view prefix, const std::string& value, bool present, std::int64_t limit,
                ValidationResult& out) {
    if (present && static_cast<std::int64_t>(value.size()) > limit) {
        out.add_issue(std::string(prefix), "text field exceeds length limit");
    }
}

void check_money(const Money& money, std::string_view rule, ValidationResult& out) {
    if (!known(money.currency()) || money.currency() == CurrencyCode::CURRENCY_CODE_UNSPECIFIED) {
        out.add_issue(std::string(rule), "money requires a known currency");
    }
}

void check_price(const Price& price, std::string_view rule, ValidationResult& out) {
    if (!known(price.currency()) || price.currency() == CurrencyCode::CURRENCY_CODE_UNSPECIFIED) {
        out.add_issue(std::string(rule), "price requires a known currency");
    }
    if (price.units() < 0) {
        out.add_issue(std::string(rule), "price units must be non-negative");
    }
}

void check_quantity(const Quantity& quantity, std::string_view rule, ValidationResult& out) {
    if (quantity.units() < 0) {
        out.add_issue(std::string(rule), "quantity units must be non-negative");
    }
}

void check_venue(const MarketVenue& venue, std::string_view rule, ValidationResult& out) {
    if (!known(venue.market()) || venue.market() == Market::MARKET_UNSPECIFIED) {
        out.add_issue(std::string(rule), "venue requires a known market");
    }
    if (!known(venue.exchange()) || venue.exchange() == Exchange::EXCHANGE_UNSPECIFIED) {
        out.add_issue(std::string(rule), "venue requires a known exchange");
    }
    const bool india_exchange =
        venue.exchange() == Exchange::EXCHANGE_NSE || venue.exchange() == Exchange::EXCHANGE_BSE;
    const bool us_exchange = venue.exchange() == Exchange::EXCHANGE_NYSE ||
                             venue.exchange() == Exchange::EXCHANGE_NASDAQ;
    if ((india_exchange && venue.market() != Market::MARKET_INDIA) ||
        (us_exchange && venue.market() != Market::MARKET_US)) {
        out.add_issue(std::string(rule), "exchange does not belong to the declared market");
    }
}

void check_evidence(const EvidenceItem& item, ValidationResult& out) {
    check_identifier(item.reference(), "evidenceitem.reference", out);
    check_identifier(item.source(), "evidenceitem.source", out);
    if (item.has_published_at() && item.has_available_from() &&
        item.available_from().epoch_nanoseconds() < item.published_at().epoch_nanoseconds()) {
        out.add_issue("evidenceitem.time_order", "available_from must be at or after published_at");
    }
    if (item.has_available_from() && item.has_expires_at() &&
        item.expires_at().epoch_nanoseconds() <= item.available_from().epoch_nanoseconds()) {
        out.add_issue("evidenceitem.expiry_order",
                      "expires_at must be strictly after available_from");
    }
    if (item.has_confidence_micro() &&
        (item.confidence_micro() < 0 || item.confidence_micro() > kMaxConfidenceMicro)) {
        out.add_issue("evidenceitem.confidence", "confidence_micro must be in [0, 1000000]");
    }
}

void check_alternative(const AlternativeConsidered& alternative, ValidationResult& out) {
    check_identifier(alternative.label(), "alternativeconsidered.label", out);
    if (alternative.has_estimated_risk_bps() && alternative.estimated_risk_bps() < 0) {
        out.add_issue("alternativeconsidered.estimated_risk",
                      "estimated_risk_bps must be non-negative when present");
    }
    if (alternative.has_confidence_micro() &&
        (alternative.confidence_micro() < 0 ||
         alternative.confidence_micro() > kMaxConfidenceMicro)) {
        out.add_issue("alternativeconsidered.confidence",
                      "confidence_micro must be in [0, 1000000]");
    }
}

void check_exchange_rate(const ExchangeRate& rate, ValidationResult& out) {
    if (!known(rate.source()) || rate.source() == CurrencyCode::CURRENCY_CODE_UNSPECIFIED ||
        !known(rate.target()) || rate.target() == CurrencyCode::CURRENCY_CODE_UNSPECIFIED) {
        out.add_issue("exchangerate.currency", "rate requires known source and target currencies");
    }
    if (known(rate.source()) && known(rate.target()) &&
        rate.source() != CurrencyCode::CURRENCY_CODE_UNSPECIFIED &&
        rate.target() != CurrencyCode::CURRENCY_CODE_UNSPECIFIED &&
        rate.source() == rate.target()) {
        out.add_issue("exchangerate.same_currency", "rate source and target must differ");
    }
    if (rate.numerator() <= 0) {
        out.add_issue("exchangerate.numerator", "rate numerator must be positive");
    }
    if (rate.denominator() <= 0) {
        out.add_issue("exchangerate.denominator", "rate denominator must be positive");
    }
    if (rate.numerator() > kMaxRateTerm || rate.denominator() > kMaxRateTerm) {
        out.add_issue("exchangerate.term_bound", "rate terms must not exceed 10^15");
    }
}

void check_conversion_record(const CurrencyConversionRecord& record, ValidationResult& out) {
    if (!record.has_source_amount()) {
        out.add_issue("conversionrecord.source", "source_amount is required");
    } else {
        check_money(record.source_amount(), "conversionrecord.source", out);
    }
    if (!record.has_converted_amount()) {
        out.add_issue("conversionrecord.converted", "converted_amount is required");
    } else {
        check_money(record.converted_amount(), "conversionrecord.converted", out);
    }
    if (!record.has_rate()) {
        out.add_issue("conversionrecord.rate", "rate is required");
    } else {
        check_exchange_rate(record.rate(), out);
    }
    if (!known(record.rounding_mode()) ||
        record.rounding_mode() == RoundingMode::ROUNDING_MODE_UNSPECIFIED) {
        out.add_issue("conversionrecord.rounding_mode",
                      "rounding_mode must be a known non-UNSPECIFIED value");
    }
    check_identifier(record.rate_source(), "conversionrecord.rate_source", out);
    if (!record.has_rate_timestamp()) {
        out.add_issue("conversionrecord.rate_timestamp", "rate_timestamp is required");
    }
    if (!record.has_available_from()) {
        out.add_issue("conversionrecord.available_from", "available_from is required");
    }
    if (record.has_rate() && record.has_source_amount() && record.has_converted_amount() &&
        known(record.rate().source()) && known(record.rate().target()) &&
        (record.source_amount().currency() != record.rate().source() ||
         record.converted_amount().currency() != record.rate().target())) {
        out.add_issue("conversionrecord.pair_mismatch",
                      "amounts must match the rate's source and target currencies");
    }
    if (record.has_rate_timestamp() && record.has_available_from() &&
        record.available_from().epoch_nanoseconds() < record.rate_timestamp().epoch_nanoseconds()) {
        out.add_issue("conversionrecord.time_order",
                      "available_from must be at or after rate_timestamp");
    }
}

// --- telemetry ----------------------------------------------------------------

void validate_message(const MarketTick& message, ValidationResult& out) {
    check_identifier(message.instrument().value(), "markettick.instrument", out);
    check_venue(message.venue(), "markettick.venue", out);
    check_price(message.price(), "markettick.price", out);
    if (message.has_last_quantity()) {
        check_quantity(message.last_quantity(), "markettick.last_quantity", out);
    }
    if (!message.has_event_time()) {
        out.add_issue("markettick.event_time", "event_time is required");
    }
}

void validate_message(const MarketSnapshot& message, ValidationResult& out) {
    check_identifier(message.instrument().value(), "marketsnapshot.instrument", out);
    check_venue(message.venue(), "marketsnapshot.venue", out);
    if (message.has_bid()) {
        check_price(message.bid(), "marketsnapshot.bid", out);
    }
    if (message.has_ask()) {
        check_price(message.ask(), "marketsnapshot.ask", out);
    }
    if (message.has_last()) {
        check_price(message.last(), "marketsnapshot.last", out);
    }
    if (!message.has_event_time()) {
        out.add_issue("marketsnapshot.event_time", "event_time is required");
    }
}

void validate_message(const BarClose& message, ValidationResult& out) {
    check_identifier(message.instrument().value(), "barclose.instrument", out);
    check_venue(message.venue(), "barclose.venue", out);
    if (!known(message.period()) || message.period() == BarPeriod::BAR_PERIOD_UNSPECIFIED) {
        out.add_issue("barclose.period", "period must be a known non-UNSPECIFIED value");
    }
    check_price(message.open(), "barclose.open", out);
    check_price(message.high(), "barclose.high", out);
    check_price(message.low(), "barclose.low", out);
    check_price(message.close(), "barclose.close", out);
    check_quantity(message.volume(), "barclose.volume", out);
    if (!message.has_open_time()) {
        out.add_issue("barclose.open_time", "open_time is required");
    }
    if (!message.has_close_time()) {
        out.add_issue("barclose.close_time", "close_time is required");
    }
    if (message.has_open_time() && message.has_close_time() &&
        message.close_time().epoch_nanoseconds() <= message.open_time().epoch_nanoseconds()) {
        out.add_issue("barclose.time_order", "close_time must be strictly after open_time");
    }
}

void validate_message(const PortfolioSnapshot& message, ValidationResult& out) {
    if (!message.has_as_of()) {
        out.add_issue("portfoliosnapshot.as_of", "as_of is required");
    }
    if (!message.has_consolidated_equity()) {
        out.add_issue("portfoliosnapshot.equity", "consolidated_equity is required");
    } else if (message.consolidated_equity().currency() != CurrencyCode::CURRENCY_CODE_INR) {
        out.add_issue("portfoliosnapshot.equity_currency",
                      "consolidated equity must be INR (canonical consolidation currency)");
    }
    for (const Money& cash : message.cash_by_currency()) {
        check_money(cash, "portfoliosnapshot.cash", out);
    }
    for (const auto& position : message.positions()) {
        check_identifier(position.instrument().value(), "portfoliosnapshot.position_instrument",
                         out);
        check_venue(position.venue(), "portfoliosnapshot.position_venue", out);
        check_quantity(position.quantity(), "portfoliosnapshot.position_quantity", out);
        if (position.has_marked_value()) {
            check_money(position.marked_value(), "portfoliosnapshot.position_marked_value", out);
        }
    }
    if (!known(message.quality()) || message.quality() == DataQuality::DATA_QUALITY_UNSPECIFIED) {
        out.add_issue("portfoliosnapshot.quality", "quality must be a known non-UNSPECIFIED value");
    }
}

void validate_message(const HeartbeatInfo& info, ValidationResult& out) {
    check_identifier(info.component(), "heartbeatinfo.component", out);
    if (!known(info.state()) || info.state() == ServiceState::SERVICE_STATE_UNSPECIFIED) {
        out.add_issue("heartbeatinfo.state", "state must be a known non-UNSPECIFIED value");
    }
    if (!info.has_as_of()) {
        out.add_issue("heartbeatinfo.as_of", "as_of is required");
    }
    check_note("heartbeatinfo.detail", info.detail(), info.has_detail(), kMaxNoteBytes, out);
}

void validate_message(const EngineHeartbeat& message, ValidationResult& out) {
    if (!message.has_status()) {
        out.add_issue("engineheartbeat.status", "status is required");
    } else {
        validate_message(message.status(), out);
    }
}

void validate_message(const IntelHeartbeat& message, ValidationResult& out) {
    if (!message.has_status()) {
        out.add_issue("intelheartbeat.status", "status is required");
    } else {
        validate_message(message.status(), out);
    }
}

// --- critical -----------------------------------------------------------------

void validate_message(const TradeProposal& message, ValidationResult& out) {
    check_identifier(message.proposal_id().value(), "tradeproposal.proposal_id", out);
    check_identifier(message.decision_id().value(), "tradeproposal.decision_id", out);
    check_identifier(message.originating_agent(), "tradeproposal.originating_agent", out);
    check_venue(message.venue(), "tradeproposal.venue", out);
    check_identifier(message.instrument().value(), "tradeproposal.instrument", out);
    if (!known(message.action()) || message.action() == OrderAction::ORDER_ACTION_UNSPECIFIED) {
        out.add_issue("tradeproposal.action", "action must be a known non-UNSPECIFIED value");
    }
    const bool market_facing = message.action() == OrderAction::ORDER_ACTION_BUY ||
                               message.action() == OrderAction::ORDER_ACTION_SELL ||
                               message.action() == OrderAction::ORDER_ACTION_REDUCE;
    const bool passive = message.action() == OrderAction::ORDER_ACTION_HOLD ||
                         message.action() == OrderAction::ORDER_ACTION_STAY_FLAT;
    if (market_facing && !message.has_quantity()) {
        out.add_issue("tradeproposal.quantity_required", "market-facing actions require quantity");
    }
    if (market_facing && !message.has_proposed_price()) {
        out.add_issue("tradeproposal.proposed_price_required",
                      "market-facing actions require proposed_price");
    }
    if (passive && message.has_quantity()) {
        out.add_issue("tradeproposal.quantity_forbidden", "HOLD/STAY_FLAT must not carry quantity");
    }
    if (passive && message.has_proposed_price()) {
        out.add_issue("tradeproposal.proposed_price_forbidden",
                      "HOLD/STAY_FLAT must not carry proposed_price");
    }
    if (message.has_quantity()) {
        check_quantity(message.quantity(), "tradeproposal.quantity", out);
    }
    if (message.has_proposed_price()) {
        check_price(message.proposed_price(), "tradeproposal.proposed_price", out);
    }
    if (!message.has_decision_time()) {
        out.add_issue("tradeproposal.decision_time", "decision_time is required");
    }
    if (!message.has_expires_at()) {
        out.add_issue("tradeproposal.expires_at", "expires_at is required");
    }
    if (message.has_decision_time() && message.has_expires_at() &&
        message.expires_at().epoch_nanoseconds() <= message.decision_time().epoch_nanoseconds()) {
        out.add_issue("tradeproposal.expiry_order",
                      "expires_at must be strictly after decision_time");
    }
    for (const std::string& reference : message.evidence_references()) {
        check_identifier(reference, "tradeproposal.evidence_reference", out);
    }
    check_optional_identifier(message.thesis_reference(), message.has_thesis_reference(),
                              "tradeproposal.thesis_reference", out);
    if (message.has_estimated_risk_bps() && message.estimated_risk_bps() < 0) {
        out.add_issue("tradeproposal.estimated_risk",
                      "estimated_risk_bps must be non-negative when present");
    }
    if (message.has_confidence_micro() &&
        (message.confidence_micro() < 0 || message.confidence_micro() > kMaxConfidenceMicro)) {
        out.add_issue("tradeproposal.confidence", "confidence_micro must be in [0, 1000000]");
    }
}

void validate_message(const ProposalAck& message, ValidationResult& out) {
    check_identifier(message.proposal_id().value(), "proposalack.proposal_id", out);
    if (!known(message.status()) || message.status() == AckStatus::ACK_STATUS_UNSPECIFIED) {
        out.add_issue("proposalack.status", "status must be a known non-UNSPECIFIED value");
    }
    if (!message.has_received_at()) {
        out.add_issue("proposalack.received_at", "received_at is required");
    }
    check_identifier(message.acked_by(), "proposalack.acked_by", out);
    check_note("proposalack.detail", message.detail(), message.has_detail(), kMaxNoteBytes, out);
    check_optional_identifier(message.decision_id().value(), message.has_decision_id(),
                              "proposalack.decision_id", out);
}

void validate_message(const RiskDecision& message, ValidationResult& out) {
    check_identifier(message.risk_decision_id().value(), "riskdecision.risk_decision_id", out);
    check_identifier(message.proposal_id().value(), "riskdecision.proposal_id", out);
    // A missing or unrecognized verdict must never imply approval: UNSPECIFIED
    // (the default) and any out-of-range value are rejected outright.
    if (!known(message.verdict()) || message.verdict() == RiskVerdict::RISK_VERDICT_UNSPECIFIED) {
        out.add_issue("riskdecision.verdict",
                      "verdict must be APPROVED or REJECTED; missing/unknown is rejected");
    }
    for (const std::string& reason : message.reason_codes()) {
        check_identifier(reason, "riskdecision.reason_code", out);
    }
    if (!message.has_decision_time()) {
        out.add_issue("riskdecision.decision_time", "decision_time is required");
    }
    if (!message.has_risk_config_version() && !message.has_risk_config_hash()) {
        out.add_issue("riskdecision.config_reference",
                      "risk configuration version or hash is required");
    }
    check_optional_identifier(message.risk_config_hash(), message.has_risk_config_hash(),
                              "riskdecision.config_hash", out);
}

void validate_message(const ControlCommand& message, ValidationResult& out) {
    check_identifier(message.command_id().value(), "controlcommand.command_id", out);
    if (!known(message.action()) || message.action() == ControlAction::CONTROL_ACTION_UNSPECIFIED) {
        out.add_issue("controlcommand.action", "action must be a known non-UNSPECIFIED value");
    }
    if (!message.has_issued_at()) {
        out.add_issue("controlcommand.issued_at", "issued_at is required");
    }
    if (!message.has_expires_at()) {
        out.add_issue("controlcommand.expires_at", "expires_at is required");
    }
    if (message.has_issued_at() && message.has_expires_at() &&
        message.expires_at().epoch_nanoseconds() <= message.issued_at().epoch_nanoseconds()) {
        out.add_issue("controlcommand.expiry_order", "expires_at must be strictly after issued_at");
    }
    check_identifier(message.issued_by(), "controlcommand.issued_by", out);
    check_note("controlcommand.rationale", message.rationale(), message.has_rationale(),
               kMaxNoteBytes, out);
}

void validate_message(const ControlAck& message, ValidationResult& out) {
    check_identifier(message.command_id().value(), "controlack.command_id", out);
    if (!known(message.status()) ||
        message.status() == ControlAckStatus::CONTROL_ACK_STATUS_UNSPECIFIED) {
        out.add_issue("controlack.status", "status must be a known non-UNSPECIFIED value");
    }
    if (!message.has_completed_at()) {
        out.add_issue("controlack.completed_at", "completed_at is required");
    }
    check_identifier(message.acked_by(), "controlack.acked_by", out);
    check_note("controlack.detail", message.detail(), message.has_detail(), kMaxNoteBytes, out);
}

// --- durable ------------------------------------------------------------------

void validate_message(const MarketDataEvent& message, ValidationResult& out) {
    if (!known(message.kind()) || message.kind() == MarketDataKind::MARKET_DATA_KIND_UNSPECIFIED) {
        out.add_issue("marketdataevent.kind", "kind must be a known non-UNSPECIFIED value");
    }
    check_identifier(message.instrument().value(), "marketdataevent.instrument", out);
    check_venue(message.venue(), "marketdataevent.venue", out);
    if (!message.has_event_time()) {
        out.add_issue("marketdataevent.event_time", "event_time is required");
    }
    if (!message.has_received_time()) {
        out.add_issue("marketdataevent.received_time", "received_time is required");
    }
    if (message.has_event_time() && message.has_received_time() &&
        message.received_time().epoch_nanoseconds() < message.event_time().epoch_nanoseconds()) {
        out.add_issue("marketdataevent.time_order", "received_time must be at or after event_time");
    }
    if (!known(message.quality()) || message.quality() == DataQuality::DATA_QUALITY_UNSPECIFIED) {
        out.add_issue("marketdataevent.quality", "quality must be a known non-UNSPECIFIED value");
    }
    const bool kind_tick = message.kind() == MarketDataKind::MARKET_DATA_KIND_TICK;
    const bool kind_bar = message.kind() == MarketDataKind::MARKET_DATA_KIND_BAR;
    const bool kind_snapshot = message.kind() == MarketDataKind::MARKET_DATA_KIND_SNAPSHOT;
    const bool case_tick = message.detail_case() == MarketDataEvent::kTick;
    const bool case_bar = message.detail_case() == MarketDataEvent::kBar;
    const bool case_snapshot = message.detail_case() == MarketDataEvent::kSnapshot;
    if (message.detail_case() == MarketDataEvent::DETAIL_NOT_SET) {
        out.add_issue("marketdataevent.detail", "detail is required");
    } else if ((kind_tick && !case_tick) || (kind_bar && !case_bar) ||
               (kind_snapshot && !case_snapshot)) {
        out.add_issue("marketdataevent.detail_mismatch", "detail does not match kind");
    }
    if (case_tick) {
        validate_message(message.tick(), out);
    } else if (case_bar) {
        validate_message(message.bar(), out);
    } else if (case_snapshot) {
        validate_message(message.snapshot(), out);
    }
}

void validate_message(const OrderIntent& message, ValidationResult& out) {
    check_identifier(message.intent_id().value(), "orderintent.intent_id", out);
    check_identifier(message.order_id().value(), "orderintent.order_id", out);
    check_venue(message.venue(), "orderintent.venue", out);
    check_identifier(message.instrument().value(), "orderintent.instrument", out);
    if (!known(message.side()) || message.side() == OrderSide::ORDER_SIDE_UNSPECIFIED) {
        out.add_issue("orderintent.side", "side must be a known non-UNSPECIFIED value");
    }
    if (!known(message.order_type()) || message.order_type() == OrderType::ORDER_TYPE_UNSPECIFIED) {
        out.add_issue("orderintent.order_type", "order_type must be a known non-UNSPECIFIED value");
    }
    check_quantity(message.quantity(), "orderintent.quantity", out);
    if (message.order_type() == OrderType::ORDER_TYPE_LIMIT && !message.has_limit_price()) {
        out.add_issue("orderintent.limit_price_required", "LIMIT orders require limit_price");
    }
    if (message.order_type() == OrderType::ORDER_TYPE_MARKET && message.has_limit_price()) {
        out.add_issue("orderintent.limit_price_forbidden",
                      "MARKET orders must not carry limit_price");
    }
    if (message.has_limit_price()) {
        check_price(message.limit_price(), "orderintent.limit_price", out);
    }
    if (!known(message.time_in_force()) ||
        message.time_in_force() == TimeInForce::TIME_IN_FORCE_UNSPECIFIED) {
        out.add_issue("orderintent.time_in_force",
                      "time_in_force must be a known non-UNSPECIFIED value");
    }
    if (!message.has_created_at()) {
        out.add_issue("orderintent.created_at", "created_at is required");
    }
    check_optional_identifier(message.proposal_id().value(), message.has_proposal_id(),
                              "orderintent.proposal_id", out);
}

void validate_message(const OrderUpdate& message, ValidationResult& out) {
    check_identifier(message.order_id().value(), "orderupdate.order_id", out);
    // UNKNOWN is a legitimate, preserved state meaning "reconcile before acting";
    // only UNSPECIFIED and out-of-range values are rejected.
    if (!known(message.execution_state()) ||
        message.execution_state() == ExecutionState::EXECUTION_STATE_UNSPECIFIED) {
        out.add_issue("orderupdate.execution_state",
                      "execution_state must be a known non-UNSPECIFIED value (UNKNOWN allowed)");
    }
    if (!message.has_update_time()) {
        out.add_issue("orderupdate.update_time", "update_time is required");
    }
    check_venue(message.venue(), "orderupdate.venue", out);
    check_identifier(message.instrument().value(), "orderupdate.instrument", out);
    check_optional_identifier(message.intent_id().value(), message.has_intent_id(),
                              "orderupdate.intent_id", out);
    check_optional_identifier(message.broker_order_id(), message.has_broker_order_id(),
                              "orderupdate.broker_order_id", out);
    if (message.has_cumulative_filled_quantity()) {
        check_quantity(message.cumulative_filled_quantity(),
                       "orderupdate.cumulative_filled_quantity", out);
    }
    if (message.has_leaves_quantity()) {
        check_quantity(message.leaves_quantity(), "orderupdate.leaves_quantity", out);
    }
    check_note("orderupdate.reason", message.reason(), message.has_reason(), kMaxNoteBytes, out);
}

void validate_message(const FeeLine& line, ValidationResult& out) {
    if (!known(line.kind()) || line.kind() == FeeKind::FEE_KIND_UNSPECIFIED) {
        out.add_issue("feeline.kind", "fee kind must be a known non-UNSPECIFIED value");
    }
    if (!line.has_amount()) {
        out.add_issue("feeline.amount", "fee amount is required");
    } else {
        check_money(line.amount(), "feeline.amount", out);
        if (line.amount().minor_units() < 0) {
            out.add_issue("feeline.amount", "fee amounts must be non-negative (cost convention)");
        }
    }
}

void validate_message(const FillEvent& message, ValidationResult& out) {
    check_identifier(message.fill_id().value(), "fillevent.fill_id", out);
    check_identifier(message.order_id().value(), "fillevent.order_id", out);
    check_venue(message.venue(), "fillevent.venue", out);
    check_identifier(message.instrument().value(), "fillevent.instrument", out);
    if (!known(message.side()) || message.side() == OrderSide::ORDER_SIDE_UNSPECIFIED) {
        out.add_issue("fillevent.side", "side must be a known non-UNSPECIFIED value");
    }
    if (message.quantity().units() <= 0) {
        out.add_issue("fillevent.quantity", "fill quantity must be positive");
    }
    check_price(message.price(), "fillevent.price", out);
    if (message.price().units() <= 0) {
        out.add_issue("fillevent.price", "fill price must be positive");
    }
    if (!message.has_fill_time()) {
        out.add_issue("fillevent.fill_time", "fill_time is required");
    }
    for (const FeeLine& line : message.fees()) {
        validate_message(line, out);
    }
    check_optional_identifier(message.intent_id().value(), message.has_intent_id(),
                              "fillevent.intent_id", out);
}

void validate_message(const PositionTransition& message, ValidationResult& out) {
    check_identifier(message.instrument().value(), "positiontransition.instrument", out);
    check_venue(message.venue(), "positiontransition.venue", out);
    check_quantity(message.from_quantity(), "positiontransition.from_quantity", out);
    check_quantity(message.to_quantity(), "positiontransition.to_quantity", out);
    if (!known(message.cause()) ||
        message.cause() == PositionChangeCause::POSITION_CHANGE_CAUSE_UNSPECIFIED) {
        out.add_issue("positiontransition.cause", "cause must be a known non-UNSPECIFIED value");
    }
    if (!message.has_transition_time()) {
        out.add_issue("positiontransition.transition_time", "transition_time is required");
    }
    check_optional_identifier(message.reference_id().value(), message.has_reference_id(),
                              "positiontransition.reference_id", out);
}

void validate_message(const CorporateActionEvent& message, ValidationResult& out) {
    check_identifier(message.instrument().value(), "corporateaction.instrument", out);
    check_venue(message.venue(), "corporateaction.venue", out);
    if (!known(message.action()) ||
        message.action() == CorporateActionKind::CORPORATE_ACTION_KIND_UNSPECIFIED) {
        out.add_issue("corporateaction.action", "action must be a known non-UNSPECIFIED value");
    }
    if (!message.has_effective_at()) {
        out.add_issue("corporateaction.effective_at", "effective_at is required");
    }
    const bool ratio_kind =
        message.action() == CorporateActionKind::CORPORATE_ACTION_KIND_STOCK_SPLIT ||
        message.action() == CorporateActionKind::CORPORATE_ACTION_KIND_REVERSE_SPLIT ||
        message.action() == CorporateActionKind::CORPORATE_ACTION_KIND_BONUS_ISSUE ||
        message.action() == CorporateActionKind::CORPORATE_ACTION_KIND_RIGHTS_ISSUE;
    if (ratio_kind) {
        if (!message.has_ratio_numerator() || !message.has_ratio_denominator()) {
            out.add_issue("corporateaction.ratio_required", "split-like actions require the ratio");
        } else {
            if (message.ratio_numerator() <= 0 || message.ratio_denominator() <= 0) {
                out.add_issue("corporateaction.ratio", "ratio terms must be positive");
            }
            if (message.ratio_numerator() == message.ratio_denominator()) {
                out.add_issue("corporateaction.ratio", "ratio must not be 1:1");
            }
        }
    } else if (message.has_ratio_numerator() || message.has_ratio_denominator()) {
        out.add_issue("corporateaction.ratio_forbidden",
                      "ratio applies only to split-like actions");
    }
    const bool cash_kind =
        message.action() == CorporateActionKind::CORPORATE_ACTION_KIND_DIVIDEND_CASH;
    if (cash_kind && !message.has_cash_amount()) {
        out.add_issue("corporateaction.cash_required", "cash dividends require cash_amount");
    }
    if (!cash_kind && message.has_cash_amount()) {
        out.add_issue("corporateaction.cash_forbidden",
                      "cash_amount applies only to cash dividends");
    }
    if (message.has_cash_amount()) {
        check_money(message.cash_amount(), "corporateaction.cash", out);
        if (message.cash_amount().minor_units() < 0) {
            out.add_issue("corporateaction.cash", "cash_amount must be non-negative");
        }
    }
    check_note("corporateaction.notes", message.notes(), message.has_notes(), kMaxNoteBytes, out);
}

void validate_message(const SettlementStateEvent& message, ValidationResult& out) {
    check_identifier(message.instrument().value(), "settlementstate.instrument", out);
    check_venue(message.venue(), "settlementstate.venue", out);
    if (!known(message.cycle()) ||
        message.cycle() == SettlementCycle::SETTLEMENT_CYCLE_UNSPECIFIED) {
        out.add_issue("settlementstate.cycle", "cycle must be a known non-UNSPECIFIED value");
    }
    check_quantity(message.settled_quantity(), "settlementstate.settled_quantity", out);
    check_quantity(message.pending_quantity(), "settlementstate.pending_quantity", out);
    if (!message.has_settlement_date()) {
        out.add_issue("settlementstate.settlement_date", "settlement_date is required");
    }
    if (message.has_cash_settlement()) {
        check_money(message.cash_settlement(), "settlementstate.cash_settlement", out);
    }
}

void validate_message(const FXMarkEvent& message, ValidationResult& out) {
    if (!message.has_rate()) {
        out.add_issue("fxmarkevent.rate", "rate is required");
    } else {
        check_exchange_rate(message.rate(), out);
    }
    if (!known(message.plane()) || message.plane() == FxPlane::FX_PLANE_UNSPECIFIED) {
        out.add_issue("fxmarkevent.plane", "plane must be a known non-UNSPECIFIED value");
    }
    if (!message.has_mark_time()) {
        out.add_issue("fxmarkevent.mark_time", "mark_time is required");
    }
    if (!message.has_available_from()) {
        out.add_issue("fxmarkevent.available_from", "available_from is required");
    }
    if (message.has_mark_time() && message.has_available_from() &&
        message.available_from().epoch_nanoseconds() < message.mark_time().epoch_nanoseconds()) {
        out.add_issue("fxmarkevent.time_order", "available_from must be at or after mark_time");
    }
    check_identifier(message.rate_source(), "fxmarkevent.rate_source", out);
}

void validate_message(const EquityCheckpoint& message, ValidationResult& out) {
    check_identifier(message.checkpoint_id().value(), "equitycheckpoint.checkpoint_id", out);
    if (!known(message.level()) ||
        message.level() == CheckpointLevel::CHECKPOINT_LEVEL_UNSPECIFIED) {
        out.add_issue("equitycheckpoint.level", "level must be a known non-UNSPECIFIED value");
    }
    if (!message.has_as_of()) {
        out.add_issue("equitycheckpoint.as_of", "as_of is required");
    }
    if (!message.has_equity()) {
        out.add_issue("equitycheckpoint.equity", "equity is required");
    } else {
        check_money(message.equity(), "equitycheckpoint.equity", out);
        if (message.equity().currency() != CurrencyCode::CURRENCY_CODE_INR) {
            out.add_issue("equitycheckpoint.equity_currency",
                          "checkpoint equity must be INR (canonical consolidation currency)");
        }
    }
    if (message.has_deposits()) {
        check_money(message.deposits(), "equitycheckpoint.deposits", out);
        if (message.deposits().minor_units() < 0) {
            out.add_issue("equitycheckpoint.deposits", "deposits must be non-negative");
        }
    }
    if (message.has_withdrawals()) {
        check_money(message.withdrawals(), "equitycheckpoint.withdrawals", out);
        if (message.withdrawals().minor_units() < 0) {
            out.add_issue("equitycheckpoint.withdrawals", "withdrawals must be non-negative");
        }
    }
    if (message.has_corrections()) {
        check_money(message.corrections(), "equitycheckpoint.corrections", out);
    }
    const bool market_scoped = message.level() == CheckpointLevel::CHECKPOINT_LEVEL_PERIODIC ||
                               message.level() == CheckpointLevel::CHECKPOINT_LEVEL_MARKET_CLOSE;
    const bool global_scoped =
        message.level() == CheckpointLevel::CHECKPOINT_LEVEL_GLOBAL_DAILY ||
        message.level() == CheckpointLevel::CHECKPOINT_LEVEL_EPISODE_TERMINAL;
    if (market_scoped && !message.has_market()) {
        out.add_issue("equitycheckpoint.market_required",
                      "PERIODIC and MARKET_CLOSE checkpoints require the market");
    }
    if (global_scoped && message.has_market()) {
        out.add_issue("equitycheckpoint.market_forbidden",
                      "GLOBAL_DAILY and EPISODE_TERMINAL checkpoints are consolidated");
    }
    if (message.has_market() &&
        (!known(message.market()) || message.market() == Market::MARKET_UNSPECIFIED)) {
        out.add_issue("equitycheckpoint.market", "market must be a known non-UNSPECIFIED value");
    }
    if (message.has_previous_equity()) {
        check_money(message.previous_equity(), "equitycheckpoint.previous_equity", out);
    }
    check_optional_identifier(message.reward_config_hash(), message.has_reward_config_hash(),
                              "equitycheckpoint.reward_config_hash", out);
}

void validate_message(const RewardEvent& message, ValidationResult& out) {
    check_identifier(message.reward_id().value(), "rewardevent.reward_id", out);
    check_identifier(message.checkpoint_id().value(), "rewardevent.checkpoint_id", out);
    check_identifier(message.reward_config_hash(), "rewardevent.reward_config_hash", out);
    // Financial points are freely signed; penalties can only subtract.
    if (message.penalty_drawdown_micro() > 0) {
        out.add_issue("rewardevent.penalty_drawdown", "penalties must be <= 0");
    }
    if (message.penalty_exposure_micro() > 0) {
        out.add_issue("rewardevent.penalty_exposure", "penalties must be <= 0");
    }
    if (message.penalty_violation_micro() > 0) {
        out.add_issue("rewardevent.penalty_violation", "penalties must be <= 0");
    }
    for (const std::string& reference : message.input_event_references()) {
        check_identifier(reference, "rewardevent.input_event_reference", out);
    }
    check_optional_identifier(message.episode_id(), message.has_episode_id(),
                              "rewardevent.episode_id", out);
}

void validate_message(const RiskViolationEvent& message, ValidationResult& out) {
    check_identifier(message.violation_id().value(), "riskviolation.violation_id", out);
    check_identifier(message.violated_policy(), "riskviolation.violated_policy", out);
    if (!known(message.severity()) ||
        message.severity() == ViolationSeverity::VIOLATION_SEVERITY_UNSPECIFIED) {
        out.add_issue("riskviolation.severity", "severity must be a known non-UNSPECIFIED value");
    }
    if (!message.has_detection_time()) {
        out.add_issue("riskviolation.detection_time", "detection_time is required");
    }
    check_optional_identifier(message.proposal_id().value(), message.has_proposal_id(),
                              "riskviolation.proposal_id", out);
    check_note("riskviolation.detail", message.detail(), message.has_detail(), kMaxNoteBytes, out);
    if (message.has_blocked_action() &&
        (!known(message.blocked_action()) ||
         message.blocked_action() == OrderAction::ORDER_ACTION_UNSPECIFIED)) {
        out.add_issue("riskviolation.blocked_action",
                      "blocked_action must be a known non-UNSPECIFIED value");
    }
}

void validate_message(const DecisionExperienceRecord& message, ValidationResult& out) {
    check_identifier(message.decision_id().value(), "decisionexperience.decision_id", out);
    if (!message.has_decided_at()) {
        out.add_issue("decisionexperience.decided_at", "decided_at is required");
    }
    check_identifier(message.originating_agent(), "decisionexperience.originating_agent", out);
    check_optional_identifier(message.proposal_id().value(), message.has_proposal_id(),
                              "decisionexperience.proposal_id", out);
    check_optional_identifier(message.risk_decision_id().value(), message.has_risk_decision_id(),
                              "decisionexperience.risk_decision_id", out);
    for (const EvidenceItem& item : message.evidence()) {
        check_evidence(item, out);
    }
    for (const AlternativeConsidered& alternative : message.alternatives_considered()) {
        check_alternative(alternative, out);
    }
    if (message.has_verdict() &&
        (!known(message.verdict()) || message.verdict() == RiskVerdict::RISK_VERDICT_UNSPECIFIED)) {
        out.add_issue("decisionexperience.verdict",
                      "verdict, when present, must be APPROVED or REJECTED");
    }
    if (message.has_outcome() &&
        (!known(message.outcome()) ||
         message.outcome() == DecisionOutcome::DECISION_OUTCOME_UNSPECIFIED)) {
        out.add_issue("decisionexperience.outcome",
                      "outcome, when present, must be a known non-UNSPECIFIED value");
    }
    for (const auto& reward_reference : message.reward_event_references()) {
        check_identifier(reward_reference.value(), "decisionexperience.reward_reference", out);
    }
    check_optional_identifier(message.thesis_reference(), message.has_thesis_reference(),
                              "decisionexperience.thesis_reference", out);
    if (message.has_estimated_risk_bps() && message.estimated_risk_bps() < 0) {
        out.add_issue("decisionexperience.estimated_risk",
                      "estimated_risk_bps must be non-negative when present");
    }
    if (message.has_confidence_micro() &&
        (message.confidence_micro() < 0 || message.confidence_micro() > kMaxConfidenceMicro)) {
        out.add_issue("decisionexperience.confidence", "confidence_micro must be in [0, 1000000]");
    }
}

void validate_message(const IntelligenceExchangeEvent& message, ValidationResult& out) {
    check_identifier(message.exchange_id().value(), "intelligenceexchange.exchange_id", out);
    check_identifier(message.from_agent(), "intelligenceexchange.from_agent", out);
    check_identifier(message.to_agent(), "intelligenceexchange.to_agent", out);
    if (!known(message.kind()) || message.kind() == IntelKind::INTEL_KIND_UNSPECIFIED) {
        out.add_issue("intelligenceexchange.kind", "kind must be a known non-UNSPECIFIED value");
    }
    check_note("intelligenceexchange.subject", message.subject(), message.has_subject(),
               kMaxSubjectBytes, out);
    check_identifier(message.payload_reference(), "intelligenceexchange.payload_reference", out);
    if (!message.has_provenance()) {
        out.add_issue("intelligenceexchange.provenance", "provenance is required");
    } else {
        check_evidence(message.provenance(), out);
    }
    check_optional_identifier(message.content_version(), message.has_content_version(),
                              "intelligenceexchange.content_version", out);
    check_optional_identifier(message.correlation_id().value(), message.has_correlation_id(),
                              "intelligenceexchange.correlation_id", out);
}

void validate_message(const ThesisRecordEvent& message, ValidationResult& out) {
    check_identifier(message.thesis_id(), "thesisrecord.thesis_id", out);
    check_optional_identifier(message.instrument().value(), message.has_instrument(),
                              "thesisrecord.instrument", out);
    if (!known(message.thesis_type()) ||
        message.thesis_type() == ThesisType::THESIS_TYPE_UNSPECIFIED) {
        out.add_issue("thesisrecord.thesis_type",
                      "thesis_type must be a known non-UNSPECIFIED value");
    }
    if (message.statement().empty() ||
        static_cast<std::int64_t>(message.statement().size()) > kMaxNoteBytes) {
        out.add_issue("thesisrecord.statement",
                      "statement must be non-empty and at most 4096 bytes");
    }
    if (!message.has_created_at()) {
        out.add_issue("thesisrecord.created_at", "created_at is required");
    }
    if (!known(message.validity_state()) ||
        message.validity_state() == ThesisValidity::THESIS_VALIDITY_UNSPECIFIED) {
        out.add_issue("thesisrecord.validity_state",
                      "validity_state must be a known non-UNSPECIFIED value");
    }
    for (const std::string& reference : message.evidence_references()) {
        check_identifier(reference, "thesisrecord.evidence_reference", out);
    }
    check_optional_identifier(message.superseded_by(), message.has_superseded_by(),
                              "thesisrecord.superseded_by", out);
}

void validate_message(const SignalReceivedEvent& message, ValidationResult& out) {
    check_identifier(message.signal_id().value(), "signalreceived.signal_id", out);
    check_identifier(message.source(), "signalreceived.source", out);
    if (!known(message.kind()) || message.kind() == SignalKind::SIGNAL_KIND_UNSPECIFIED) {
        out.add_issue("signalreceived.kind", "kind must be a known non-UNSPECIFIED value");
    }
    check_identifier(message.payload_reference(), "signalreceived.payload_reference", out);
    if (!message.has_received_at()) {
        out.add_issue("signalreceived.received_at", "received_at is required");
    }
    if (!message.has_available_from()) {
        out.add_issue("signalreceived.available_from", "available_from is required");
    }
    if (message.has_received_at() && message.has_available_from() &&
        message.available_from().epoch_nanoseconds() < message.received_at().epoch_nanoseconds()) {
        out.add_issue("signalreceived.time_order",
                      "available_from must be at or after received_at");
    }
    check_optional_identifier(message.correlation_id().value(), message.has_correlation_id(),
                              "signalreceived.correlation_id", out);
}

void validate_message(const CorrectionEvent& message, ValidationResult& out) {
    check_identifier(message.correction_id().value(), "correctionevent.correction_id", out);
    if (!known(message.kind()) || message.kind() == CorrectionKind::CORRECTION_KIND_UNSPECIFIED) {
        out.add_issue("correctionevent.kind", "kind must be a known non-UNSPECIFIED value");
    }
    if (!message.has_amount()) {
        out.add_issue("correctionevent.amount", "amount is required");
    } else {
        check_money(message.amount(), "correctionevent.amount", out);
    }
    if (!known(message.reward_treatment()) ||
        message.reward_treatment() == RewardTreatment::REWARD_TREATMENT_UNSPECIFIED) {
        out.add_issue("correctionevent.reward_treatment",
                      "reward_treatment is required (UNSPECIFIED rejected)");
    }
    if (!message.has_finalized_at()) {
        out.add_issue("correctionevent.finalized_at", "finalized_at is required");
    }
    check_optional_identifier(message.checkpoint_reference().value(),
                              message.has_checkpoint_reference(),
                              "correctionevent.checkpoint_reference", out);
    check_note("correctionevent.notes", message.notes(), message.has_notes(), kMaxNoteBytes, out);
}

void validate_message(const SessionEvent& message, ValidationResult& out) {
    if (!known(message.market()) || message.market() == Market::MARKET_UNSPECIFIED) {
        out.add_issue("sessionevent.market", "market must be a known non-UNSPECIFIED value");
    }
    if (!known(message.state()) || message.state() == SessionState::SESSION_STATE_UNSPECIFIED) {
        out.add_issue("sessionevent.state", "state must be a known non-UNSPECIFIED value");
    }
    if (!message.has_session_date()) {
        out.add_issue("sessionevent.session_date", "session_date is required");
    }
    if (!message.has_transition_time()) {
        out.add_issue("sessionevent.transition_time", "transition_time is required");
    }
    if (message.has_venue() &&
        (!known(message.venue()) || message.venue() == Exchange::EXCHANGE_UNSPECIFIED)) {
        out.add_issue("sessionevent.venue", "venue must be a known non-UNSPECIFIED exchange");
    }
    check_note("sessionevent.detail", message.detail(), message.has_detail(), kMaxNoteBytes, out);
}

void validate_message(const ConfigVersionEvent& message, ValidationResult& out) {
    if (!known(message.config_kind()) ||
        message.config_kind() == ConfigKind::CONFIG_KIND_UNSPECIFIED) {
        out.add_issue("configversion.config_kind",
                      "config_kind must be a known non-UNSPECIFIED value");
    }
    if (message.config_hash().empty()) {
        out.add_issue("configversion.config_hash", "config_hash is required");
    } else {
        check_identifier(message.config_hash(), "configversion.config_hash", out);
    }
    if (!message.has_activated_at()) {
        out.add_issue("configversion.activated_at", "activated_at is required");
    }
    check_identifier(message.activated_by(), "configversion.activated_by", out);
    check_optional_identifier(message.superseded_hash(), message.has_superseded_hash(),
                              "configversion.superseded_hash", out);
    check_note("configversion.notes", message.notes(), message.has_notes(), kMaxNoteBytes, out);
}

void validate_message(const CurrencyConversionEvent& message, ValidationResult& out) {
    if (!message.has_record()) {
        out.add_issue("conversionevent.record", "record is required");
    } else {
        check_conversion_record(message.record(), out);
    }
}

// --- envelope -----------------------------------------------------------------

struct PayloadInfo {
    PayloadType type;
    DeliveryClass delivery_class;
};

// PayloadType value N maps to oneof field 15 + N (documented in envelope.proto).
PayloadInfo payload_info_for_field(std::uint32_t field_number) {
    if (field_number >= 16 && field_number <= 21) {
        return PayloadInfo{static_cast<PayloadType>(field_number - 15),
                           DeliveryClass::DELIVERY_CLASS_TELEMETRY};
    }
    if (field_number >= 22 && field_number <= 26) {
        return PayloadInfo{static_cast<PayloadType>(field_number - 15),
                           DeliveryClass::DELIVERY_CLASS_CRITICAL};
    }
    if (field_number >= 27 && field_number <= 45) {
        return PayloadInfo{static_cast<PayloadType>(field_number - 15),
                           DeliveryClass::DELIVERY_CLASS_DURABLE};
    }
    return PayloadInfo{PayloadType::PAYLOAD_TYPE_UNSPECIFIED,
                       DeliveryClass::DELIVERY_CLASS_UNSPECIFIED};
}

}  // namespace

bool is_valid_identifier(std::string_view value) {
    return is_valid_identifier_impl(value);
}

ValidationResult validate(const Money& message) {
    ValidationResult out;
    check_money(message, "money.currency", out);
    return out;
}

ValidationResult validate(const Price& message) {
    ValidationResult out;
    check_price(message, "price.rule", out);
    return out;
}

ValidationResult validate(const Quantity& message) {
    ValidationResult out;
    check_quantity(message, "quantity.rule", out);
    return out;
}

ValidationResult validate(const ExchangeRate& message) {
    ValidationResult out;
    check_exchange_rate(message, out);
    return out;
}

ValidationResult validate(const CurrencyConversionRecord& message) {
    ValidationResult out;
    check_conversion_record(message, out);
    return out;
}

ValidationResult validate(const EvidenceItem& message) {
    ValidationResult out;
    check_evidence(message, out);
    return out;
}

ValidationResult validate(const MarketTick& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const MarketSnapshot& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const BarClose& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const PortfolioSnapshot& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const EngineHeartbeat& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const IntelHeartbeat& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const TradeProposal& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const ProposalAck& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const RiskDecision& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const ControlCommand& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const ControlAck& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const MarketDataEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const OrderIntent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const OrderUpdate& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const FillEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const PositionTransition& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const CorporateActionEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const SettlementStateEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const FXMarkEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const EquityCheckpoint& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const RewardEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const RiskViolationEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const DecisionExperienceRecord& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const IntelligenceExchangeEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const ThesisRecordEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const SignalReceivedEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const CorrectionEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const SessionEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const ConfigVersionEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate(const CurrencyConversionEvent& message) {
    ValidationResult out;
    validate_message(message, out);
    return out;
}

ValidationResult validate_envelope(const Envelope& envelope) {
    ValidationResult out;

    if (envelope.schema_version() != 1) {
        out.add_issue(
            "envelope.schema_version",
            "schema_version must be exactly 1 (absent, zero and unknown values are rejected)");
    }
    check_identifier(envelope.message_id(), "envelope.message_id", out);

    if (!known(envelope.delivery_class()) ||
        envelope.delivery_class() == DeliveryClass::DELIVERY_CLASS_UNSPECIFIED) {
        out.add_issue("envelope.delivery_class",
                      "delivery_class must be a known non-UNSPECIFIED value");
    }
    if (!known(envelope.payload_type()) ||
        envelope.payload_type() == PayloadType::PAYLOAD_TYPE_UNSPECIFIED) {
        out.add_issue("envelope.payload_type",
                      "payload_type must be a known non-UNSPECIFIED value");
    }

    if (envelope.payload_case() == Envelope::PAYLOAD_NOT_SET) {
        out.add_issue("envelope.payload_required", "a payload is required");
    } else {
        const PayloadInfo info =
            payload_info_for_field(static_cast<std::uint32_t>(envelope.payload_case()));
        if (info.type == PayloadType::PAYLOAD_TYPE_UNSPECIFIED) {
            out.add_issue("envelope.payload_type_mismatch",
                          "payload field is outside the declared payload range");
        } else if (envelope.payload_type() != info.type) {
            out.add_issue("envelope.payload_type_mismatch",
                          "payload_type does not match the set payload");
        } else if (known(envelope.delivery_class()) &&
                   envelope.delivery_class() != DeliveryClass::DELIVERY_CLASS_UNSPECIFIED &&
                   envelope.delivery_class() != info.delivery_class) {
            out.add_issue("envelope.delivery_class_mismatch",
                          "delivery_class does not match the payload's delivery class");
        }
    }

    if (!envelope.has_emitted_at()) {
        out.add_issue("envelope.emitted_at", "emitted_at is required for every delivery class");
    }

    if (!envelope.has_sequence()) {
        out.add_issue("envelope.sequence_required",
                      "sequence is required for every delivery class");
    }

    if (envelope.delivery_class() == DeliveryClass::DELIVERY_CLASS_CRITICAL) {
        if (!envelope.has_correlation_id()) {
            out.add_issue("envelope.correlation_required",
                          "critical messages require a correlation id");
        }
        if (!envelope.has_expires_at()) {
            out.add_issue("envelope.expires_required", "critical messages require expiry");
        }
        if (envelope.has_expires_at() && envelope.has_emitted_at() &&
            envelope.expires_at().epoch_nanoseconds() <=
                envelope.emitted_at().epoch_nanoseconds()) {
            out.add_issue("envelope.expires_before_emitted",
                          "expires_at must be strictly after emitted_at");
        }
    } else if (envelope.delivery_class() == DeliveryClass::DELIVERY_CLASS_TELEMETRY) {
        if (envelope.has_correlation_id()) {
            out.add_issue("envelope.correlation_forbidden",
                          "telemetry messages must not carry a correlation id");
        }
        if (envelope.has_expires_at()) {
            out.add_issue("envelope.expires_forbidden", "telemetry messages must not carry expiry");
        }
    } else if (envelope.delivery_class() == DeliveryClass::DELIVERY_CLASS_DURABLE) {
        if (envelope.has_expires_at()) {
            out.add_issue("envelope.expires_forbidden", "durable messages must not carry expiry");
        }
    }
    if (envelope.has_correlation_id()) {
        check_identifier(envelope.correlation_id().value(), "envelope.correlation_invalid", out);
    }

    // Dispatch into the payload's own validation (only when structurally sound).
    if (envelope.payload_case() != Envelope::PAYLOAD_NOT_SET) {
        switch (envelope.payload_case()) {
            case Envelope::kMarketTick: {
                ValidationResult payload = validate(envelope.market_tick());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kMarketSnapshot: {
                ValidationResult payload = validate(envelope.market_snapshot());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kBarClose: {
                ValidationResult payload = validate(envelope.bar_close());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kPortfolioSnapshot: {
                ValidationResult payload = validate(envelope.portfolio_snapshot());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kEngineHeartbeat: {
                ValidationResult payload = validate(envelope.engine_heartbeat());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kIntelHeartbeat: {
                ValidationResult payload = validate(envelope.intel_heartbeat());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kTradeProposal: {
                ValidationResult payload = validate(envelope.trade_proposal());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kProposalAck: {
                ValidationResult payload = validate(envelope.proposal_ack());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kRiskDecision: {
                ValidationResult payload = validate(envelope.risk_decision());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kControlCommand: {
                ValidationResult payload = validate(envelope.control_command());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kControlAck: {
                ValidationResult payload = validate(envelope.control_ack());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kMarketDataEvent: {
                ValidationResult payload = validate(envelope.market_data_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kOrderIntent: {
                ValidationResult payload = validate(envelope.order_intent());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kOrderUpdate: {
                ValidationResult payload = validate(envelope.order_update());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kFillEvent: {
                ValidationResult payload = validate(envelope.fill_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kPositionTransition: {
                ValidationResult payload = validate(envelope.position_transition());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kCorporateActionEvent: {
                ValidationResult payload = validate(envelope.corporate_action_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kSettlementStateEvent: {
                ValidationResult payload = validate(envelope.settlement_state_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kFxMarkEvent: {
                ValidationResult payload = validate(envelope.fx_mark_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kEquityCheckpoint: {
                ValidationResult payload = validate(envelope.equity_checkpoint());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kRewardEvent: {
                ValidationResult payload = validate(envelope.reward_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kRiskViolationEvent: {
                ValidationResult payload = validate(envelope.risk_violation_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kDecisionExperienceRecord: {
                ValidationResult payload = validate(envelope.decision_experience_record());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kIntelligenceExchangeEvent: {
                ValidationResult payload = validate(envelope.intelligence_exchange_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kThesisRecordEvent: {
                ValidationResult payload = validate(envelope.thesis_record_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kSignalReceivedEvent: {
                ValidationResult payload = validate(envelope.signal_received_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kCorrectionEvent: {
                ValidationResult payload = validate(envelope.correction_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kSessionEvent: {
                ValidationResult payload = validate(envelope.session_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kConfigVersionEvent: {
                ValidationResult payload = validate(envelope.config_version_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::kCurrencyConversionEvent: {
                ValidationResult payload = validate(envelope.currency_conversion_event());
                out.absorb(std::move(payload));
                break;
            }
            case Envelope::PAYLOAD_NOT_SET:
                break;
        }
    }

    return out;
}

}  // namespace agota::contracts
