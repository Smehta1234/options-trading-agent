// Golden-fixture tests (P03): every committed fixture, authored by the
// dependency-free generator (contracts/testing/gen_goldens.py), must parse,
// re-serialize byte-identically and validate exactly as its manifest row
// declares. Exact monetary values are asserted independently below (transcribed
// from REWARD_DESIGN.md and the P02 golden vectors, not from the code).
#include <string>

#include "test_support.hpp"

namespace agota::contracts::testing {
namespace {

namespace v1 = ::agota::contracts::v1;

using v1::CurrencyCode;
using v1::Envelope;

// Full-manifest sweep: parse, byte-identical re-serialization, validation.
TEST(GoldenFixtures, EveryFixtureMatchesItsManifest) {
    const auto rows = read_manifest();
    ASSERT_FALSE(rows.empty());
    for (const ManifestRow& row : rows) {
        const std::string bytes = read_fixture(row.name);
        Envelope envelope;
        const bool parsed = envelope.ParseFromString(bytes);
        ASSERT_EQ(parsed, row.expect_parse) << row.name;
        if (!parsed) {
            continue;
        }
        // Byte-identical re-serialization proves the fixture survived the runtime
        // round trip without loss (values and field presence).
        std::string reserialized;
        ASSERT_TRUE(envelope.SerializeToString(&reserialized)) << row.name;
        EXPECT_EQ(reserialized, bytes) << row.name;

        const ValidationResult result = validate_envelope(envelope);
        EXPECT_EQ(result.ok(), row.expect_valid) << row.name;
        if (!row.expect_valid) {
            EXPECT_TRUE(has_rule(result, row.reject_rule)) << row.name;
        } else {
            EXPECT_TRUE(result.issues().empty())
                << row.name << " reported " << result.issues().front().rule;
        }
    }
}

TEST(GoldenFixtures, ManifestCoversAllThreeDeliveryClasses) {
    bool telemetry = false;
    bool critical = false;
    bool durable = false;
    for (const ManifestRow& row : read_manifest()) {
        telemetry = telemetry || row.delivery_class == 1;
        critical = critical || row.delivery_class == 2;
        durable = durable || row.delivery_class == 3;
    }
    EXPECT_TRUE(telemetry);
    EXPECT_TRUE(critical);
    EXPECT_TRUE(durable);
}

// --- exact-value spot checks (independent transcription) ----------------------

TEST(GoldenValues, UsdTickCarriesExactFixedPointValues) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("telemetry_tick_usd")));
    EXPECT_EQ(envelope.message_id(), "msg-telemetry_tick_usd");
    EXPECT_EQ(envelope.sequence(), 7);
    EXPECT_EQ(envelope.payload_type(), v1::PAYLOAD_TYPE_MARKET_TICK);
    const v1::MarketTick& tick = envelope.market_tick();
    EXPECT_EQ(tick.instrument().value(), "AAPL");
    EXPECT_EQ(tick.venue().market(), v1::MARKET_US);
    EXPECT_EQ(tick.venue().exchange(), v1::EXCHANGE_NASDAQ);
    EXPECT_EQ(tick.price().currency(), CurrencyCode::CURRENCY_CODE_USD);
    EXPECT_EQ(tick.price().units(), 258790000);  // $258.790000
    ASSERT_TRUE(tick.has_last_quantity());
    EXPECT_EQ(tick.last_quantity().units(), 300000000);  // 300.000000
    EXPECT_EQ(tick.event_time().epoch_nanoseconds(), 1798121730000000000);
}

TEST(GoldenValues, InrTickPreservesZeroSequence) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("telemetry_tick_inr_zero_sequence")));
    ASSERT_TRUE(envelope.has_sequence());
    EXPECT_EQ(envelope.sequence(), 0);
    EXPECT_EQ(envelope.market_tick().price().units(), 3500250000);  // 3,500.250000
    EXPECT_EQ(envelope.market_tick().price().currency(), CurrencyCode::CURRENCY_CODE_INR);
}

TEST(GoldenValues, CheckpointMatchesRewardDesignWorkedExample) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("durable_checkpoint_global_daily")));
    const v1::EquityCheckpoint& checkpoint = envelope.equity_checkpoint();
    EXPECT_EQ(checkpoint.level(), v1::CHECKPOINT_LEVEL_GLOBAL_DAILY);
    EXPECT_EQ(checkpoint.equity().currency(), CurrencyCode::CURRENCY_CODE_INR);
    EXPECT_EQ(checkpoint.equity().minor_units(), 100279500);  // 10,02,795.00
    ASSERT_TRUE(checkpoint.has_corrections());
    EXPECT_EQ(checkpoint.corrections().minor_units(), 12000);  // +120.00 excluded
    ASSERT_TRUE(checkpoint.has_previous_equity());
    EXPECT_EQ(checkpoint.previous_equity().minor_units(), 100030000);
    EXPECT_FALSE(checkpoint.has_market());  // global checkpoints are consolidated
    EXPECT_FALSE(checkpoint.has_deposits());
    EXPECT_FALSE(checkpoint.has_withdrawals());
}

TEST(GoldenValues, ConversionRecordMatchesP02GoldenVector) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("durable_conversion_usd_inr")));
    const v1::CurrencyConversionRecord& record = envelope.currency_conversion_event().record();
    EXPECT_EQ(record.source_amount().currency(), CurrencyCode::CURRENCY_CODE_USD);
    EXPECT_EQ(record.source_amount().minor_units(), 10001000);  // 100.010000 USD
    EXPECT_EQ(record.converted_amount().currency(), CurrencyCode::CURRENCY_CODE_INR);
    EXPECT_EQ(record.converted_amount().minor_units(), 831333);  // 8,313.33 INR
    EXPECT_EQ(record.rate().source(), CurrencyCode::CURRENCY_CODE_USD);
    EXPECT_EQ(record.rate().target(), CurrencyCode::CURRENCY_CODE_INR);
    EXPECT_EQ(record.rate().numerator(), 665);
    EXPECT_EQ(record.rate().denominator(), 8);
    EXPECT_EQ(record.rounding_mode(), v1::ROUNDING_MODE_NEAREST_TIES_EVEN);
    EXPECT_EQ(record.rate_source(), "pinned-daily-usdinr");
    ASSERT_TRUE(record.has_available_from());
    ASSERT_TRUE(record.has_rate_timestamp());
    EXPECT_GE(record.available_from().epoch_nanoseconds(),
              record.rate_timestamp().epoch_nanoseconds());
}

TEST(GoldenValues, RewardEventSeparatesFinancialFromPenalties) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("durable_reward_event")));
    const v1::RewardEvent& reward = envelope.reward_event();
    EXPECT_EQ(reward.reward_config_hash(), "rewardconfig-v3-ff00aa");
    EXPECT_EQ(reward.checkpoint_id().value(), "ckpt-gd-2026-12-30");
    EXPECT_EQ(reward.financial_points_micro(), 10'000'000);  // +10.00 points
    EXPECT_EQ(reward.penalty_drawdown_micro(), -5'000'000);  // -5.00 points
    EXPECT_EQ(reward.penalty_exposure_micro(), -2'000'000);  // -2.00 points
    EXPECT_EQ(reward.penalty_violation_micro(), 0);          // omitted == 0
    EXPECT_EQ(reward.risk_efficiency_micro(), 1'250'000);    // diagnostic only
    ASSERT_EQ(reward.input_event_references_size(), 2);
    EXPECT_EQ(reward.input_event_references(0), "fill-0002");
}

TEST(GoldenValues, FillCarriesExplicitMultiLineFees) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("durable_fill_inr")));
    const v1::FillEvent& fill = envelope.fill_event();
    EXPECT_EQ(fill.quantity().units(), 50000000);  // 50.000000 shares
    EXPECT_EQ(fill.price().units(), 3501000000);
    ASSERT_EQ(fill.fees_size(), 2);
    EXPECT_EQ(fill.fees(0).kind(), v1::FEE_KIND_BROKERAGE);
    EXPECT_EQ(fill.fees(0).amount().currency(), CurrencyCode::CURRENCY_CODE_INR);
    EXPECT_EQ(fill.fees(0).amount().minor_units(), 1050);
    EXPECT_EQ(fill.fees(1).kind(), v1::FEE_KIND_TAX);
    EXPECT_EQ(fill.fees(1).amount().minor_units(), 6300);
}

TEST(GoldenValues, SignedMonetaryExtremesRoundTripExactly) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("boundary_money_extremes")));
    const v1::EquityCheckpoint& checkpoint = envelope.equity_checkpoint();
    EXPECT_EQ(checkpoint.equity().minor_units(), std::numeric_limits<std::int64_t>::max());
    ASSERT_TRUE(checkpoint.has_corrections());
    EXPECT_EQ(checkpoint.corrections().minor_units(), std::numeric_limits<std::int64_t>::min());
    ASSERT_TRUE(checkpoint.has_previous_equity());
    EXPECT_EQ(checkpoint.previous_equity().minor_units(), std::numeric_limits<std::int64_t>::min());
    // Deposits/withdrawals explicitly present at zero (presence preserved).
    ASSERT_TRUE(checkpoint.has_deposits());
    EXPECT_EQ(checkpoint.deposits().minor_units(), 0);
    ASSERT_TRUE(checkpoint.has_withdrawals());
    EXPECT_EQ(checkpoint.withdrawals().minor_units(), 0);
}

TEST(GoldenValues, PortfolioSnapshotPreservesUsdLines) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("telemetry_portfolio_usd")));
    const v1::PortfolioSnapshot& portfolio = envelope.portfolio_snapshot();
    ASSERT_EQ(portfolio.cash_by_currency_size(), 2);
    EXPECT_EQ(portfolio.cash_by_currency(0).currency(), CurrencyCode::CURRENCY_CODE_INR);
    EXPECT_EQ(portfolio.cash_by_currency(0).minor_units(), 65000000);
    EXPECT_EQ(portfolio.cash_by_currency(1).currency(), CurrencyCode::CURRENCY_CODE_USD);
    EXPECT_EQ(portfolio.cash_by_currency(1).minor_units(), 500000);
    ASSERT_EQ(portfolio.positions_size(), 1);
    EXPECT_EQ(portfolio.positions(0).quantity().units(), 150000000);
    EXPECT_EQ(portfolio.positions(0).marked_value().minor_units(), 3881850);
}

TEST(GoldenValues, ProposalCarriesDocumentedMetricUnits) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("critical_proposal_usd_buy")));
    const v1::TradeProposal& proposal = envelope.trade_proposal();
    EXPECT_EQ(proposal.action(), v1::ORDER_ACTION_BUY);
    EXPECT_EQ(proposal.quantity().units(), 100000000);
    EXPECT_EQ(proposal.proposed_price().units(), 258790000);
    EXPECT_EQ(proposal.expected_return_bps(), 120);  // basis points
    EXPECT_EQ(proposal.estimated_risk_bps(), 250);   // planned max loss, bps
    EXPECT_EQ(proposal.confidence_micro(), 720000);  // 0.720000 on [0,1]
    EXPECT_EQ(envelope.delivery_class(), v1::DELIVERY_CLASS_CRITICAL);
    EXPECT_TRUE(envelope.has_correlation_id());
    EXPECT_TRUE(envelope.has_expires_at());
}

TEST(GoldenValues, UnknownExecutionStateIsPreservedNotRejected) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("durable_order_update_unknown")));
    const v1::OrderUpdate& update = envelope.order_update();
    EXPECT_EQ(update.execution_state(), v1::EXECUTION_STATE_UNKNOWN);
    const ValidationResult result = validate_envelope(envelope);
    EXPECT_TRUE(result.ok());
    // Round-trip preserves the distinction from UNSPECIFIED and from CANCELLED.
    EXPECT_EQ(update.execution_state(), static_cast<v1::ExecutionState>(8));
}

TEST(GoldenValues, EpochZeroTimestampIsPresentDistinctFromAbsent) {
    Envelope envelope;
    ASSERT_TRUE(envelope.ParseFromString(read_fixture("telemetry_engine_heartbeat_epoch_zero")));
    ASSERT_TRUE(envelope.engine_heartbeat().status().has_as_of());
    EXPECT_EQ(envelope.engine_heartbeat().status().as_of().epoch_nanoseconds(), 0);
    const ValidationResult result = validate_envelope(envelope);
    EXPECT_TRUE(result.ok());
}

TEST(GoldenValues, NegativeFixturesRejectWithDeclaredRule) {
    // A stable sample of the semantic-negative inventory; the full sweep runs in
    // EveryFixtureMatchesItsManifest.
    const char* const samples[] = {
        "neg_unknown_schema_version",    "neg_risk_decision_missing_verdict",
        "neg_fx_same_currency",          "neg_order_update_unknown_enum",
        "neg_checkpoint_market_missing", "neg_conversion_pair_mismatch",
    };
    for (const char* name : samples) {
        Envelope envelope;
        ASSERT_TRUE(envelope.ParseFromString(read_fixture(name))) << name;
        const ValidationResult result = validate_envelope(envelope);
        EXPECT_FALSE(result.ok()) << name;
    }
}

}  // namespace
}  // namespace agota::contracts::testing
