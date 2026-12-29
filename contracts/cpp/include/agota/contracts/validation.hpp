// Contract-boundary structural validation for agota contracts (P03).
//
// Scope: lightweight, envelope-and-message-level structure only. This layer
// distinguishes successful Protobuf parsing (a wire-format property) from
// semantic validation (a contract property, implemented here and mirrored in
// Python). Portfolio-dependent and runtime trading checks belong to later
// parts (P07/P09/P12/P14). Protobuf itself provides no delivery guarantees,
// durable storage or exactly-once execution.
//
// Every failure carries a stable dotted `rule` identifier shared verbatim with
// the Python implementation (agota_contracts.validation) and documented in
// docs/DATA_CONTRACTS.md. Tests assert rule parity across languages.
#ifndef AGOTA_CONTRACTS_VALIDATION_HPP_
#define AGOTA_CONTRACTS_VALIDATION_HPP_

#include <string>
#include <vector>

#include "agota/contracts/v1/critical.pb.h"
#include "agota/contracts/v1/envelope.pb.h"
#include "agota/contracts/v1/events.pb.h"
#include "agota/contracts/v1/financial_types.pb.h"
#include "agota/contracts/v1/telemetry.pb.h"

namespace agota::contracts {

// One failed validation rule.
struct ValidationIssue {
    std::string rule;
    std::string message;
};

// Accumulated validation outcome. Issues are reported in evaluation order;
// validation never throws, never mutates the message and never has a
// partially-valid "pass with warnings" state.
class ValidationResult {
public:
    void add_issue(std::string rule, std::string message) {
        issues_.push_back(ValidationIssue{std::move(rule), std::move(message)});
    }

    // Merges every issue from another result into this one (payload dispatch).
    void absorb(ValidationResult&& other) {
        for (auto& issue : other.issues_) {
            issues_.push_back(std::move(issue));
        }
    }

    [[nodiscard]] bool ok() const { return issues_.empty(); }
    [[nodiscard]] const std::vector<ValidationIssue>& issues() const { return issues_; }

private:
    std::vector<ValidationIssue> issues_;
};

// Full envelope validation: metadata rules plus dispatch into the payload's
// own validation. This is the single entry point for wire messages.
[[nodiscard]] ValidationResult validate_envelope(const agota::contracts::v1::Envelope& envelope);

// Per-message validation without envelope context (usable when a message is
// embedded elsewhere or handled outside an envelope). One overload per
// payload message type.
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::MarketTick& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::MarketSnapshot& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::BarClose& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::PortfolioSnapshot& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::EngineHeartbeat& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::IntelHeartbeat& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::TradeProposal& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::ProposalAck& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::RiskDecision& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::ControlCommand& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::ControlAck& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::MarketDataEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::OrderIntent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::OrderUpdate& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::FillEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::PositionTransition& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::CorporateActionEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::SettlementStateEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::FXMarkEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::EquityCheckpoint& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::RewardEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::RiskViolationEvent& message);
[[nodiscard]] ValidationResult validate(
    const agota::contracts::v1::DecisionExperienceRecord& message);
[[nodiscard]] ValidationResult validate(
    const agota::contracts::v1::IntelligenceExchangeEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::ThesisRecordEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::SignalReceivedEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::CorrectionEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::SessionEvent& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::ConfigVersionEvent& message);
[[nodiscard]] ValidationResult validate(
    const agota::contracts::v1::CurrencyConversionEvent& message);

// Shared primitive rules, exposed for tests and embedded use.
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::Money& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::Price& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::Quantity& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::ExchangeRate& message);
[[nodiscard]] ValidationResult validate(
    const agota::contracts::v1::CurrencyConversionRecord& message);
[[nodiscard]] ValidationResult validate(const agota::contracts::v1::EvidenceItem& message);

// Identifier shape shared with the P02 domain types: non-empty, at most 64
// bytes, every byte printable ASCII in [0x21, 0x7E].
[[nodiscard]] bool is_valid_identifier(std::string_view value);

}  // namespace agota::contracts

#endif  // AGOTA_CONTRACTS_VALIDATION_HPP_
