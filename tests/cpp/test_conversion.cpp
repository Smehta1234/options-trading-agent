// Golden + failure + property tests for the explicit CurrencyConversion record.
// Golden values were computed with an exact integer/Fraction reference, never
// with the code under test (see PR description).

#include "engine_core/domain/conversion.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>

namespace {

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();

using agota::CurrencyCode;
using agota::CurrencyConversion;
using agota::Money;
using agota::RoundingMode;
using agota::Timestamp;

constexpr Timestamp kQuote(1700000000000000000LL);      // some fixed quote time
constexpr Timestamp kAvailable(1700000600000000000LL);  // available later (valid)
constexpr Timestamp kEarlier(1600000000000000000LL);

auto make_record(Money source) -> CurrencyConversion {
    return CurrencyConversion(source, CurrencyCode::INR, 83125, 1000, std::string("rbi-fbil-daily"),
                              kQuote, kAvailable, RoundingMode::kNearestTiesEven);
}

}  // namespace

TEST(CurrencyConversion, DirectiveGoldenVector) {
    // USD 100.01 at 83.125 INR/USD, nearest-ties-even -> INR 8,313.33
    // (831333 paise; independently computed).
    const Money converted =
        CurrencyConversion::convert(Money(CurrencyCode::USD, 10001), CurrencyCode::INR, 83125, 1000,
                                    RoundingMode::kNearestTiesEven);
    EXPECT_EQ(converted, Money(CurrencyCode::INR, 831333));
    EXPECT_EQ(converted.to_string(), "INR 8313.33");
}

TEST(CurrencyConversion, RoundingModesOnExactHalves) {
    // USD 100.01 at 3.5 INR/USD: exactly 35003.5 paise.
    const Money source(CurrencyCode::USD, 10001);
    EXPECT_EQ(CurrencyConversion::convert(source, CurrencyCode::INR, 7, 2,
                                          RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, 35004));  // tie -> even
    EXPECT_EQ(
        CurrencyConversion::convert(source, CurrencyCode::INR, 7, 2, RoundingMode::kTowardZero),
        Money(CurrencyCode::INR, 35003));
    EXPECT_EQ(CurrencyConversion::convert(source, CurrencyCode::INR, 7, 2, RoundingMode::kFloor),
              Money(CurrencyCode::INR, 35003));
    EXPECT_EQ(CurrencyConversion::convert(source, CurrencyCode::INR, 7, 2, RoundingMode::kCeiling),
              Money(CurrencyCode::INR, 35004));
    // Negative source: ties-to-even is sign-symmetric (independently computed).
    const Money negative(CurrencyCode::USD, -10001);
    EXPECT_EQ(CurrencyConversion::convert(negative, CurrencyCode::INR, 7, 2,
                                          RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, -35004));
    EXPECT_EQ(
        CurrencyConversion::convert(negative, CurrencyCode::INR, 7, 2, RoundingMode::kTowardZero),
        Money(CurrencyCode::INR, -35003));
    EXPECT_EQ(CurrencyConversion::convert(negative, CurrencyCode::INR, 7, 2, RoundingMode::kFloor),
              Money(CurrencyCode::INR, -35004));
    EXPECT_EQ(
        CurrencyConversion::convert(negative, CurrencyCode::INR, 7, 2, RoundingMode::kCeiling),
        Money(CurrencyCode::INR, -35003));
}

TEST(CurrencyConversion, RateDirectionAndEquivalence) {
    const Money source(CurrencyCode::USD, 10001);
    // Identity rate (2/2 = 1): result equals source amount in the target currency.
    EXPECT_EQ(CurrencyConversion::convert(source, CurrencyCode::INR, 2, 2,
                                          RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, 10001));
    // Direction convention: numerator/denominator = target units per source unit.
    // An inverted rate (1 INR per 83 USD) yields a tiny INR amount (independently
    // computed: 10001/83 = 120.49... -> 120 paise).
    EXPECT_EQ(CurrencyConversion::convert(source, CurrencyCode::INR, 1, 83,
                                          RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, 120));
    // Equivalent rationals produce identical results (83125/1000 == 665/8).
    EXPECT_EQ(CurrencyConversion::convert(source, CurrencyCode::INR, 83125, 1000,
                                          RoundingMode::kNearestTiesEven),
              CurrencyConversion::convert(source, CurrencyCode::INR, 665, 8,
                                          RoundingMode::kNearestTiesEven));
}

TEST(CurrencyConversion, RecordPreservesEverythingNeededToReproduce) {
    const CurrencyConversion record = make_record(Money(CurrencyCode::USD, 10001));
    EXPECT_EQ(record.source_money(), Money(CurrencyCode::USD, 10001));
    EXPECT_EQ(record.converted_money(), Money(CurrencyCode::INR, 831333));
    EXPECT_EQ(record.from_currency(), CurrencyCode::USD);
    EXPECT_EQ(record.to_currency(), CurrencyCode::INR);
    EXPECT_EQ(record.rate_numerator(), 83125);
    EXPECT_EQ(record.rate_denominator(), 1000);
    EXPECT_EQ(record.rate_source(), "rbi-fbil-daily");
    EXPECT_EQ(record.rate_timestamp(), kQuote);
    EXPECT_EQ(record.rate_available_from(), kAvailable);
    EXPECT_EQ(record.rounding_mode(), RoundingMode::kNearestTiesEven);
    // Reproduction: re-running the pure operation on the preserved inputs gives
    // the preserved result exactly.
    EXPECT_EQ(CurrencyConversion::convert(record.source_money(), record.to_currency(),
                                          record.rate_numerator(), record.rate_denominator(),
                                          record.rounding_mode()),
              record.converted_money());
}

TEST(CurrencyConversion, InvalidInputsFailExplicitly) {
    const Money source(CurrencyCode::USD, 10001);
    // Invalid rates.
    EXPECT_THROW(static_cast<void>(CurrencyConversion::convert(source, CurrencyCode::INR, 0, 1000,
                                                               RoundingMode::kNearestTiesEven)),
                 std::invalid_argument);
    EXPECT_THROW(static_cast<void>(CurrencyConversion::convert(source, CurrencyCode::INR, 83125, 0,
                                                               RoundingMode::kNearestTiesEven)),
                 std::invalid_argument);
    EXPECT_THROW(static_cast<void>(CurrencyConversion::convert(
                     source, CurrencyCode::INR, -83125, 1000, RoundingMode::kNearestTiesEven)),
                 std::invalid_argument);
    EXPECT_THROW(
        static_cast<void>(CurrencyConversion::convert(
            source, CurrencyCode::INR, agota::kMaxRateTerm + 1, 1, RoundingMode::kNearestTiesEven)),
        std::invalid_argument);
    EXPECT_THROW(
        static_cast<void>(CurrencyConversion::convert(
            source, CurrencyCode::INR, 1, agota::kMaxRateTerm + 1, RoundingMode::kNearestTiesEven)),
        std::invalid_argument);
    // Same-currency pairs are rejected.
    EXPECT_THROW(static_cast<void>(CurrencyConversion::convert(
                     source, CurrencyCode::USD, 83125, 1000, RoundingMode::kNearestTiesEven)),
                 std::invalid_argument);
    // Overflow: max source amount at 10^15/1 is unrepresentable in int64.
    EXPECT_THROW(static_cast<void>(CurrencyConversion::convert(
                     Money(CurrencyCode::USD, kMax), CurrencyCode::INR, 1000000000000000LL, 1,
                     RoundingMode::kNearestTiesEven)),
                 std::overflow_error);
    // Record-level metadata validation.
    EXPECT_THROW(CurrencyConversion(Money(CurrencyCode::USD, 10001), CurrencyCode::INR, 83125, 1000,
                                    std::string("rbi-fbil-daily"), kQuote, kEarlier,
                                    RoundingMode::kNearestTiesEven),
                 std::invalid_argument);
    EXPECT_THROW(
        CurrencyConversion(Money(CurrencyCode::USD, 10001), CurrencyCode::INR, 83125, 1000,
                           std::string(""), kQuote, kAvailable, RoundingMode::kNearestTiesEven),
        std::invalid_argument);
    EXPECT_THROW(CurrencyConversion(Money(CurrencyCode::USD, 10001), CurrencyCode::INR, 83125, 1000,
                                    std::string("has space"), kQuote, kAvailable,
                                    RoundingMode::kNearestTiesEven),
                 std::invalid_argument);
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
        EXPECT_EQ(CurrencyConversion::convert(negative, CurrencyCode::INR, 83125, 1000,
                                              RoundingMode::kNearestTiesEven),
                  CurrencyConversion::convert(positive, CurrencyCode::INR, 83125, 1000,
                                              RoundingMode::kNearestTiesEven)
                      .negate());
        EXPECT_EQ(CurrencyConversion::convert(negative, CurrencyCode::INR, 83125, 1000,
                                              RoundingMode::kFloor),
                  CurrencyConversion::convert(positive, CurrencyCode::INR, 83125, 1000,
                                              RoundingMode::kCeiling)
                      .negate());
    }
}

