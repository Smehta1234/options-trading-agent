// Envelope-level contract rules (P03), exercised by mutating a valid envelope.
#include <limits>

#include "test_support.hpp"

namespace agota::contracts::testing {
namespace {

namespace v1 = ::agota::contracts::v1;

using v1::CurrencyCode;
using v1::Envelope;

Envelope valid_tick() {
    Envelope envelope;
    envelope.set_schema_version(1);
    envelope.set_message_id("env-rule-tick");
    envelope.set_delivery_class(v1::DELIVERY_CLASS_TELEMETRY);
    envelope.set_payload_type(v1::PAYLOAD_TYPE_MARKET_TICK);
    envelope.mutable_emitted_at()->set_epoch_nanoseconds(1798121730000000000);
    envelope.set_sequence(42);
    v1::MarketTick& tick = *envelope.mutable_market_tick();
    tick.mutable_instrument()->set_value("TCS");
    tick.mutable_venue()->set_market(v1::MARKET_INDIA);
    tick.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    tick.mutable_price()->set_currency(CurrencyCode::CURRENCY_CODE_INR);
    tick.mutable_price()->set_units(3500250000);
    tick.mutable_event_time()->set_epoch_nanoseconds(1798121730000000000);
    return envelope;
}

Envelope valid_proposal() {
    Envelope envelope;
    envelope.set_schema_version(1);
    envelope.set_message_id("env-rule-proposal");
    envelope.set_delivery_class(v1::DELIVERY_CLASS_CRITICAL);
    envelope.set_payload_type(v1::PAYLOAD_TYPE_TRADE_PROPOSAL);
    envelope.mutable_emitted_at()->set_epoch_nanoseconds(1798169400000000000);
    envelope.set_sequence(1);
    envelope.mutable_correlation_id()->set_value("corr-env-rule");
    envelope.mutable_expires_at()->set_epoch_nanoseconds(1798169400000000000 + 300000000000LL);
    v1::TradeProposal& proposal = *envelope.mutable_trade_proposal();
    proposal.mutable_proposal_id()->set_value("prop-env-rule");
    proposal.mutable_decision_id()->set_value("dec-env-rule");
    proposal.set_originating_agent("us-agent");
    proposal.mutable_venue()->set_market(v1::MARKET_US);
    proposal.mutable_venue()->set_exchange(v1::EXCHANGE_NASDAQ);
    proposal.mutable_instrument()->set_value("AAPL");
    proposal.set_action(v1::ORDER_ACTION_BUY);
    proposal.mutable_quantity()->set_units(100000000);
    proposal.mutable_proposed_price()->set_currency(CurrencyCode::CURRENCY_CODE_USD);
    proposal.mutable_proposed_price()->set_units(258790000);
    proposal.mutable_decision_time()->set_epoch_nanoseconds(1798169400000000000);
    proposal.mutable_expires_at()->set_epoch_nanoseconds(1798169400000000000 + 60000000000LL);
    return envelope;
}

TEST(EnvelopeRules, ValidEnvelopesValidateCleanly) {
    EXPECT_TRUE(validate_envelope(valid_tick()).ok());
    EXPECT_TRUE(validate_envelope(valid_proposal()).ok());
}

TEST(EnvelopeRules, SchemaVersionMustBeExactlyOne) {
    Envelope envelope = valid_tick();
    envelope.set_schema_version(0);
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.schema_version"));
    envelope.set_schema_version(2);
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.schema_version"));
    envelope.set_schema_version(99);
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.schema_version"));
    envelope.clear_schema_version();
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.schema_version"));
}

TEST(EnvelopeRules, PayloadIsRequiredAndTypeMustMatch) {
    Envelope envelope = valid_tick();
    envelope.clear_market_tick();
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.payload_required"));

    // Declared snapshot, actual tick: rejected as a mismatch, not silently
    // reinterpreted.
    Envelope mismatch = valid_tick();
    mismatch.set_payload_type(v1::PAYLOAD_TYPE_MARKET_SNAPSHOT);
    const ValidationResult result = validate_envelope(mismatch);
    EXPECT_TRUE(has_rule(result, "envelope.payload_type_mismatch"));
    EXPECT_EQ(result.issues().size(), 1);
}

TEST(EnvelopeRules, DeliveryClassMustMatchPayloadClass) {
    Envelope envelope = valid_proposal();
    envelope.set_delivery_class(v1::DELIVERY_CLASS_TELEMETRY);
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.delivery_class_mismatch"));
}

TEST(EnvelopeRules, UnknownPayloadTypeIsRejected) {
    Envelope envelope = valid_tick();
    envelope.set_payload_type(static_cast<v1::PayloadType>(99));
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.payload_type"));
}

TEST(EnvelopeRules, EmittedAtIsRequired) {
    Envelope envelope = valid_tick();
    envelope.clear_emitted_at();
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.emitted_at"));
}

TEST(EnvelopeRules, SequenceIsRequiredAndPresenceAware) {
    Envelope envelope = valid_tick();
    envelope.clear_sequence();
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.sequence_required"));
    // Zero is a legitimate sequence number (presence, not value, is required).
    envelope.set_sequence(0);
    EXPECT_TRUE(validate_envelope(envelope).ok());
}

TEST(EnvelopeRules, CriticalMetadataMatrix) {
    Envelope envelope = valid_proposal();
    envelope.clear_correlation_id();
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.correlation_required"));
    envelope.mutable_correlation_id()->set_value("corr-restored");
    envelope.clear_expires_at();
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.expires_required"));
    envelope.mutable_expires_at()->set_epoch_nanoseconds(1);
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.expires_before_emitted"));
}

TEST(EnvelopeRules, TelemetryMustNotCarryCorrelationOrExpiry) {
    Envelope envelope = valid_tick();
    envelope.mutable_correlation_id()->set_value("corr-forbidden");
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.correlation_forbidden"));
    envelope.clear_correlation_id();
    envelope.mutable_expires_at()->set_epoch_nanoseconds(1798121730000000000 + 1);
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.expires_forbidden"));
}

TEST(EnvelopeRules, DurableMessagesMayCarryCorrelationButNeverExpiry) {
    Envelope envelope = valid_tick();
    envelope.set_delivery_class(v1::DELIVERY_CLASS_DURABLE);
    envelope.set_payload_type(v1::PAYLOAD_TYPE_SESSION_EVENT);
    v1::SessionEvent& session = *envelope.mutable_session_event();
    session.set_market(v1::MARKET_INDIA);
    session.set_state(v1::SESSION_STATE_OPEN);
    session.mutable_session_date()->set_epoch_nanoseconds(1798121700000000000);
    session.mutable_transition_time()->set_epoch_nanoseconds(1798121700000000000);
    envelope.mutable_correlation_id()->set_value("corr-derived");
    EXPECT_TRUE(validate_envelope(envelope).ok());
    envelope.mutable_expires_at()->set_epoch_nanoseconds(1798121730000000000 + 1);
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.expires_forbidden"));
}

TEST(EnvelopeRules, MessageIdShapeIsEnforced) {
    Envelope envelope = valid_tick();
    envelope.set_message_id("");
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.message_id"));
    envelope.set_message_id("has space");
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.message_id"));
    envelope.set_message_id(std::string(65, 'a'));
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.message_id"));
    envelope.set_message_id(std::string(64, 'a'));
    EXPECT_TRUE(validate_envelope(envelope).ok());
}

TEST(EnvelopeRules, CorrelationIdShapeIsEnforced) {
    Envelope envelope = valid_proposal();
    envelope.mutable_correlation_id()->set_value("bad\nid");
    EXPECT_TRUE(has_rule(validate_envelope(envelope), "envelope.correlation_invalid"));
}

TEST(IdentifierShape, MatchesP02DomainRules) {
    EXPECT_TRUE(is_valid_identifier("abc-123_X"));
    EXPECT_TRUE(is_valid_identifier(std::string(64, 'z')));
    EXPECT_FALSE(is_valid_identifier(""));
    EXPECT_FALSE(is_valid_identifier(std::string(65, 'z')));
    EXPECT_FALSE(is_valid_identifier("has space"));
    EXPECT_FALSE(is_valid_identifier(std::string("bad\nid")));
    const std::string high_byte = "ok";
    EXPECT_TRUE(is_valid_identifier(high_byte));
    const unsigned char raw[] = {0x80};
    const std::string non_ascii(reinterpret_cast<const char*>(raw), 1);
    EXPECT_FALSE(is_valid_identifier(non_ascii));
}

}  // namespace
}  // namespace agota::contracts::testing
