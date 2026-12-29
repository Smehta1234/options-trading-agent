// Golden + failure + property tests for the explicit conversion path. Golden
// values were computed with an exact integer/Fraction reference, never with the
// code under test (see PR description).

#include "engine_core/domain/conversion.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace {

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();

using agota::CurrencyCode;
using agota::CurrencyConversion;
using agota::ExchangeRate;
using agota::Money;
using agota::RoundingMode;
using agota::Timestamp;

constexpr Timestamp kQuote(1700000000000000000LL);      // some fixed quote time
constexpr Timestamp kAvailable(1700000600000000000LL);  // available later (valid)
constexpr Timestamp kEarlier(1600000000000000000LL);

// USD -> INR at 83.125 INR per USD (the directive's example rate).
auto usd_inr_rate() -> ExchangeRate {
    return ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 83125, 1000);
}

auto make_record(Money source) -> CurrencyConversion {
    return CurrencyConversion(source, usd_inr_rate(), std::string("rbi-fbil-daily"), kQuote,
                              kAvailable, RoundingMode::kNearestTiesEven);
}

auto invalid_currency() -> CurrencyCode {
    return static_cast<CurrencyCode>(255);
}

}  // namespace

TEST(CurrencyConversion, DirectiveGoldenVector) {
    // USD 100.01 at 83.125 INR/USD, nearest-ties-even -> INR 8,313.33
    // (831333 paise; independently computed).
    const Money converted = agota::detail::supplied_rate_convert(
        Money(CurrencyCode::USD, 10001), usd_inr_rate(), RoundingMode::kNearestTiesEven);
    EXPECT_EQ(converted, Money(CurrencyCode::INR, 831333));
    EXPECT_EQ(converted.to_string(), "INR 8313.33");
}

TEST(CurrencyConversion, RoundingModesOnExactHalves) {
    // USD 100.01 at 3.5 INR/USD: exactly 35003.5 paise.
    const Money source(CurrencyCode::USD, 10001);
    const ExchangeRate rate(CurrencyCode::USD, CurrencyCode::INR, 7, 2);
    EXPECT_EQ(agota::detail::supplied_rate_convert(source, rate, RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, 35004));  // tie -> even
    EXPECT_EQ(agota::detail::supplied_rate_convert(source, rate, RoundingMode::kTowardZero),
              Money(CurrencyCode::INR, 35003));
    EXPECT_EQ(agota::detail::supplied_rate_convert(source, rate, RoundingMode::kFloor),
              Money(CurrencyCode::INR, 35003));
    EXPECT_EQ(agota::detail::supplied_rate_convert(source, rate, RoundingMode::kCeiling),
              Money(CurrencyCode::INR, 35004));
    // Negative source: ties-to-even is sign-symmetric (independently computed).
    const Money negative(CurrencyCode::USD, -10001);
    EXPECT_EQ(agota::detail::supplied_rate_convert(negative, rate, RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, -35004));
    EXPECT_EQ(agota::detail::supplied_rate_convert(negative, rate, RoundingMode::kTowardZero),
              Money(CurrencyCode::INR, -35003));
    EXPECT_EQ(agota::detail::supplied_rate_convert(negative, rate, RoundingMode::kFloor),
              Money(CurrencyCode::INR, -35004));
    EXPECT_EQ(agota::detail::supplied_rate_convert(negative, rate, RoundingMode::kCeiling),
              Money(CurrencyCode::INR, -35003));
}

TEST(CurrencyConversion, RateDirectionAndEquivalence) {
    const Money source(CurrencyCode::USD, 10001);
    // Identity rate (2/2 = 1): result equals source amount in the target currency.
    EXPECT_EQ(agota::detail::supplied_rate_convert(
                  source, ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 2, 2),
                  RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, 10001));
    // Reverse direction works with its own matching pair (INR -> USD at 1/83
    // USD per INR: 10000 paise / 83 = 120.48... -> 120 USD cents).
    EXPECT_EQ(agota::detail::supplied_rate_convert(
                  Money(CurrencyCode::INR, 10000),
                  ExchangeRate(CurrencyCode::INR, CurrencyCode::USD, 1, 83),
                  RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::USD, 120));
    // Equivalent rationals produce identical results (83125/1000 == 665/8).
    const ExchangeRate reduced(CurrencyCode::USD, CurrencyCode::INR, 665, 8);
    EXPECT_EQ(
        agota::detail::supplied_rate_convert(source, usd_inr_rate(),
                                             RoundingMode::kNearestTiesEven),
        agota::detail::supplied_rate_convert(source, reduced, RoundingMode::kNearestTiesEven));
    // Equality compares the exact supplied pair (identity of the stored rate),
    // not mathematical equivalence of rationals.
    EXPECT_EQ(usd_inr_rate(), ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 83125, 1000));
    EXPECT_NE(usd_inr_rate(), reduced);
}

TEST(CurrencyConversion, RecordPreservesEverythingNeededToReproduce) {
    const CurrencyConversion record = make_record(Money(CurrencyCode::USD, 10001));
    EXPECT_EQ(record.source_money(), Money(CurrencyCode::USD, 10001));
    EXPECT_EQ(record.converted_money(), Money(CurrencyCode::INR, 831333));
    EXPECT_EQ(record.from_currency(), CurrencyCode::USD);
    EXPECT_EQ(record.to_currency(), CurrencyCode::INR);
    EXPECT_EQ(record.rate(), usd_inr_rate());
    EXPECT_EQ(record.rate_numerator(), 83125);
    EXPECT_EQ(record.rate_denominator(), 1000);
    EXPECT_EQ(record.rate_source(), "rbi-fbil-daily");
    EXPECT_EQ(record.rate_timestamp(), kQuote);
    EXPECT_EQ(record.rate_available_from(), kAvailable);
    EXPECT_EQ(record.rounding_mode(), RoundingMode::kNearestTiesEven);
    // Reproduction: re-running the pure operation on the preserved inputs gives
    // the preserved result exactly.
    EXPECT_EQ(agota::detail::supplied_rate_convert(record.source_money(), record.rate(),
                                                   record.rounding_mode()),
              record.converted_money());
}

TEST(ExchangeRate, ValidationRejectsInvalidRatesAndPairs) {
    EXPECT_THROW(ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 0, 1000),
                 std::invalid_argument);
    EXPECT_THROW(ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 83125, 0),
                 std::invalid_argument);
    EXPECT_THROW(ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, -83125, 1000),
                 std::invalid_argument);
    EXPECT_THROW(ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, agota::kMaxRateTerm + 1, 1),
                 std::invalid_argument);
    EXPECT_THROW(ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 1, agota::kMaxRateTerm + 1),
                 std::invalid_argument);
    // Same-currency and invalid-currency pairs are rejected.
    EXPECT_THROW(ExchangeRate(CurrencyCode::USD, CurrencyCode::USD, 1, 1), std::invalid_argument);
    EXPECT_THROW(ExchangeRate(CurrencyCode::USD, invalid_currency(), 83125, 1000),
                 std::domain_error);
    EXPECT_THROW(ExchangeRate(invalid_currency(), CurrencyCode::INR, 83125, 1000),
                 std::domain_error);
    // Mixed integer literal types remain usable (independent deduction).
    EXPECT_NO_THROW((ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 83125, 1000LL)));
}

TEST(CurrencyConversion, PairMismatchIsRejectedExplicitly) {
    // Money in USD with a rate whose SOURCE is INR: rejected, even though both
    // currencies are valid — the pair, not just the currencies, must match.
    const Money usd(CurrencyCode::USD, 10001);
    const Money inr(CurrencyCode::INR, 10000);
    EXPECT_THROW(static_cast<void>(agota::detail::supplied_rate_convert(
                     usd, ExchangeRate(CurrencyCode::INR, CurrencyCode::USD, 1, 83),
                     RoundingMode::kNearestTiesEven)),
                 std::invalid_argument);
    EXPECT_THROW(static_cast<void>(agota::detail::supplied_rate_convert(
                     inr, usd_inr_rate(), RoundingMode::kNearestTiesEven)),
                 std::invalid_argument);
    // Matching pairs work in both directions.
    EXPECT_NO_THROW(static_cast<void>(agota::detail::supplied_rate_convert(
        inr, ExchangeRate(CurrencyCode::INR, CurrencyCode::USD, 1, 83),
        RoundingMode::kNearestTiesEven)));
}

TEST(CurrencyConversion, InvalidInputsFailExplicitly) {
    const Money source(CurrencyCode::USD, 10001);
    // Overflow: max source amount at 10^15/1 is unrepresentable in int64.
    EXPECT_THROW(static_cast<void>(agota::detail::supplied_rate_convert(
                     Money(CurrencyCode::USD, kMax),
                     ExchangeRate(CurrencyCode::USD, CurrencyCode::INR, 1000000000000000LL, 1),
                     RoundingMode::kNearestTiesEven)),
                 std::overflow_error);
    // Record-level metadata validation.
    EXPECT_THROW(CurrencyConversion(source, usd_inr_rate(), std::string("rbi-fbil-daily"), kQuote,
                                    kEarlier, RoundingMode::kNearestTiesEven),
                 std::invalid_argument);
    EXPECT_THROW(CurrencyConversion(source, usd_inr_rate(), std::string(""), kQuote, kAvailable,
                                    RoundingMode::kNearestTiesEven),
                 std::invalid_argument);
    EXPECT_THROW(CurrencyConversion(source, usd_inr_rate(), std::string("has space"), kQuote,
                                    kAvailable, RoundingMode::kNearestTiesEven),
                 std::invalid_argument);
}

TEST(CurrencyConversion, InvalidRoundingModeIsRejectedEverywhere) {
    const Money source(CurrencyCode::USD, 10001);
    const auto invalid_mode = static_cast<RoundingMode>(255);
    EXPECT_THROW(static_cast<void>(
                     agota::detail::supplied_rate_convert(source, usd_inr_rate(), invalid_mode)),
                 std::domain_error);
    // Zero amounts do not bypass mode validation (no early return exists).
    EXPECT_THROW(static_cast<void>(agota::detail::supplied_rate_convert(
                     Money::zero(CurrencyCode::USD), usd_inr_rate(), invalid_mode)),
                 std::domain_error);
    EXPECT_THROW(CurrencyConversion(source, usd_inr_rate(), std::string("rbi-fbil-daily"), kQuote,
                                    kAvailable, invalid_mode),
                 std::domain_error);
}

TEST(CurrencyConversion, CopySemanticsPreserveTheRecord) {
    CurrencyConversion original = make_record(Money(CurrencyCode::USD, 10001));
    // "Move" is a copy (copy operations are declared; moves are suppressed), so
    // the source record stays a complete, reproducible audited record.
    CurrencyConversion copied = std::move(original);
    EXPECT_EQ(original.source_money(), Money(CurrencyCode::USD, 10001));
    EXPECT_EQ(original.rate_source(), "rbi-fbil-daily");
    EXPECT_EQ(copied.converted_money(), Money(CurrencyCode::INR, 831333));
    EXPECT_EQ(agota::detail::supplied_rate_convert(copied.source_money(), copied.rate(),
                                                   copied.rounding_mode()),
              copied.converted_money());
}

TEST(CurrencyConversion, SignSymmetryProperties) {
    // Ties-even conversion is sign-symmetric; floor/ceil mirror each other.
    std::mt19937_64 rng(20270102ULL);
    for (int i = 0; i < 100; ++i) {
        const std::int64_t units = static_cast<std::int64_t>(rng() % 1000001ULL) - 500000;
        if (units == 0) {
            continue;
        }
        const Money positive(CurrencyCode::USD, units < 0 ? -units : units);
        const Money negative(CurrencyCode::USD, -positive.minor_units());
        EXPECT_EQ(agota::detail::supplied_rate_convert(negative, usd_inr_rate(),
                                                       RoundingMode::kNearestTiesEven),
                  agota::detail::supplied_rate_convert(positive, usd_inr_rate(),
                                                       RoundingMode::kNearestTiesEven)
                      .negate());
        EXPECT_EQ(
            agota::detail::supplied_rate_convert(negative, usd_inr_rate(), RoundingMode::kFloor),
            agota::detail::supplied_rate_convert(positive, usd_inr_rate(), RoundingMode::kCeiling)
                .negate());
    }
}

TEST(CurrencyConversion, AssignmentIsDeletedForExceptionSafety) {
    // Regression (review R10): a record is copy-constructible but NOT
    // assignable — default copy assignment is not exception-safe for an
    // audited record (a failed string allocation could leave mixed old/new
    // state), and records have no assignment use case.
    static_assert(std::is_copy_constructible_v<CurrencyConversion>);
    static_assert(!std::is_copy_assignable_v<CurrencyConversion>);
    static_assert(!std::is_move_assignable_v<CurrencyConversion>);
    SUCCEED();
}

TEST(CurrencyConversion, CompileTimeGuards) {
    // Floating-point, unsigned and bool rate arguments are rejected at compile
    // time; signed integers of any standard width are accepted.
    static_assert(
        !std::is_constructible_v<ExchangeRate, CurrencyCode, CurrencyCode, double, std::int64_t>);
    static_assert(
        !std::is_constructible_v<ExchangeRate, CurrencyCode, CurrencyCode, float, std::int64_t>);
    static_assert(!std::is_constructible_v<ExchangeRate, CurrencyCode, CurrencyCode, std::uint64_t,
                                           std::int64_t>);
    static_assert(
        !std::is_constructible_v<ExchangeRate, CurrencyCode, CurrencyCode, bool, std::int64_t>);
    static_assert(
        std::is_constructible_v<ExchangeRate, CurrencyCode, CurrencyCode, int, std::int64_t>);
    // Timestamp rejects floating-point construction; explicit signed integers only.
    static_assert(!std::is_constructible_v<Timestamp, float>);
    static_assert(!std::is_constructible_v<Timestamp, double>);
    static_assert(!std::is_constructible_v<Timestamp, long double>);
    static_assert(!std::is_convertible_v<std::int64_t, Timestamp>);
    SUCCEED();
}
