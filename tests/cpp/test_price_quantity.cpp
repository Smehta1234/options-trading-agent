// Golden + boundary + property tests for Price, Quantity and the checked
// notional calculation. Golden values were computed with an exact
// integer/Fraction reference, never with the code under test.

#include "engine_core/domain/price.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>

#include "engine_core/domain/quantity.hpp"

namespace {

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();

using agota::CurrencyCode;
using agota::Money;
using agota::Price;
using agota::Quantity;
using agota::RoundingMode;

}  // namespace

TEST(Price, FormattingAndConstruction) {
    EXPECT_EQ(Price(CurrencyCode::USD, 150125000).to_string(), "USD 150.125000");
    EXPECT_EQ(Price(CurrencyCode::INR, 100250000).to_string(), "INR 100.250000");
    EXPECT_EQ(Price(CurrencyCode::USD, 1).to_string(), "USD 0.000001");
    // Zero is a valid valuation placeholder, distinct from a valid trade price.
    EXPECT_EQ(Price(CurrencyCode::USD, 0).to_string(), "USD 0.000000");
    EXPECT_TRUE(Price(CurrencyCode::USD, 0).is_zero());
    EXPECT_THROW(Price(CurrencyCode::USD, -1), std::domain_error);
    EXPECT_EQ(Price::kScalePow10, 6);
}

TEST(Price, InvalidCurrencyIsRejectedAtConstruction) {
    const auto invalid = static_cast<CurrencyCode>(255);
    EXPECT_THROW(Price(invalid, 100), std::domain_error);
    EXPECT_THROW(Price(invalid, 0), std::domain_error);
}

TEST(Notional, UnsignedAndBoolInputsAreRejectedAtCompileTime) {
    static_assert(!std::is_constructible_v<Price, CurrencyCode, unsigned int>);
    static_assert(!std::is_constructible_v<Price, CurrencyCode, std::uint64_t>);
    static_assert(!std::is_constructible_v<Price, CurrencyCode, bool>);
    static_assert(!std::is_constructible_v<Quantity, unsigned int>);
    static_assert(!std::is_constructible_v<Quantity, std::uint64_t>);
    static_assert(!std::is_constructible_v<Quantity, bool>);
    static_assert(std::is_constructible_v<Quantity, int>);
    static_assert(std::is_constructible_v<Quantity, std::int64_t>);
    SUCCEED();
}

TEST(Price, Comparisons) {
    const Price a(CurrencyCode::USD, 100);
    const Price b(CurrencyCode::USD, 200);
    EXPECT_TRUE(a < b);
    EXPECT_TRUE(a == Price(CurrencyCode::USD, 100));
    EXPECT_FALSE(a == Price(CurrencyCode::INR, 100));  // currency identity matters
    EXPECT_THROW(static_cast<void>(a <=> Price(CurrencyCode::INR, 100)), std::invalid_argument);
}

TEST(Quantity, ConstructionAndArithmetic) {
    EXPECT_TRUE(Quantity(0).is_zero());
    EXPECT_THROW(Quantity(-1), std::domain_error);
    EXPECT_EQ(Quantity::kScalePow10, 6);

    // Fractional quantities supported for accounting (not fractional trading).
    EXPECT_EQ(Quantity(1500000).add(Quantity(2500000)), Quantity(4000000));
    EXPECT_EQ(Quantity(2500000).subtract(Quantity(1500000)), Quantity(1000000));
    EXPECT_THROW(static_cast<void>(Quantity(1500000).subtract(Quantity(2500000))),
                 std::domain_error);
    EXPECT_THROW(static_cast<void>(Quantity(kMax).add(Quantity(1))), std::overflow_error);
    EXPECT_EQ(Quantity(5).add(Quantity(7)), Quantity(12));
}

TEST(Quantity, Comparisons) {
    EXPECT_TRUE(Quantity(1) < Quantity(2));
    EXPECT_TRUE(Quantity(2) > Quantity(1));
    EXPECT_TRUE(Quantity(3) == Quantity(3));
}

TEST(Notional, DirectiveGoldenVectors) {
    // Price USD 150.125 x quantity 2 = USD 300.25 (directive example).
    EXPECT_EQ(notional(Price(CurrencyCode::USD, 150125000), Quantity(2000000),
                       RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::USD, 30025));
    // Fractional quantity: 150.125 x 0.5 = 75.0625 -> 75.06 (ties to even).
    EXPECT_EQ(notional(Price(CurrencyCode::USD, 150125000), Quantity(500000),
                       RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::USD, 7506));
    // Currency is preserved (INR price, money result in INR).
    EXPECT_EQ(notional(Price(CurrencyCode::INR, 100250000), Quantity(2000000),
                       RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::INR, 20050));
    // Zero quantity -> zero money, same currency.
    EXPECT_EQ(
        notional(Price(CurrencyCode::USD, 150125000), Quantity(0), RoundingMode::kNearestTiesEven),
        Money::zero(CurrencyCode::USD));
}

TEST(Notional, RoundingOnlyAtTheOutputBoundary) {
    // 1.000005 x 10 = 10.00005 -> exactly 1000.5 minor units: a true tie.
    const Price price(CurrencyCode::USD, 1000005);
    const Quantity quantity(10000000);
    EXPECT_EQ(notional(price, quantity, RoundingMode::kTowardZero), Money(CurrencyCode::USD, 1000));
    EXPECT_EQ(notional(price, quantity, RoundingMode::kFloor), Money(CurrencyCode::USD, 1000));
    EXPECT_EQ(notional(price, quantity, RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::USD, 1000));  // tie -> even (1000)
    EXPECT_EQ(notional(price, quantity, RoundingMode::kCeiling), Money(CurrencyCode::USD, 1001));
    // Smallest possible product: 1e-12 rounds to zero or one cent by mode.
    EXPECT_EQ(notional(Price(CurrencyCode::USD, 1), Quantity(1), RoundingMode::kNearestTiesEven),
              Money::zero(CurrencyCode::USD));
    EXPECT_EQ(notional(Price(CurrencyCode::USD, 1), Quantity(1), RoundingMode::kCeiling),
              Money(CurrencyCode::USD, 1));
}

TEST(Notional, OverflowSafeIntermediates) {
    // price USD 9,000,000.000000 x 1,000,000.000000 shares: the 64-bit product
    // (9e24) would overflow, but the exact notional USD 9,000,000,000.00 fits.
    EXPECT_EQ(notional(Price(CurrencyCode::USD, 9000000000000LL), Quantity(1000000000000LL),
                       RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::USD, 900000000000000LL));
    // Extreme units on both sides: 9223372036854775807 x 1e9 / 1e10 leaves a
    // 0.7 minor-unit remainder (not a tie); nearest/ceiling round up,
    // toward-zero truncates (independently computed).
    EXPECT_EQ(notional(Price(CurrencyCode::USD, kMax), Quantity(1000000000),
                       RoundingMode::kNearestTiesEven),
              Money(CurrencyCode::USD, 922337203685477581));
    EXPECT_EQ(
        notional(Price(CurrencyCode::USD, kMax), Quantity(1000000000), RoundingMode::kTowardZero),
        Money(CurrencyCode::USD, 922337203685477580));
}

TEST(Notional, FinalResultOverflowIsDetectedExplicitly) {
    // price x quantity at int64 extremes: the exact notional is ~8.5e27 minor
    // units, unrepresentable in int64 (independently computed) — every mode
    // must throw, never return a wrapped or truncated value.
    const Price max_price(CurrencyCode::USD, kMax);
    const Quantity max_quantity(kMax);
    EXPECT_THROW(
        static_cast<void>(notional(max_price, max_quantity, RoundingMode::kNearestTiesEven)),
        std::overflow_error);
    EXPECT_THROW(static_cast<void>(notional(max_price, max_quantity, RoundingMode::kTowardZero)),
                 std::overflow_error);
    EXPECT_THROW(static_cast<void>(notional(max_price, max_quantity, RoundingMode::kFloor)),
                 std::overflow_error);
    EXPECT_THROW(static_cast<void>(notional(max_price, max_quantity, RoundingMode::kCeiling)),
                 std::overflow_error);
}

TEST(Notional, FloatingPointConstructionIsRejectedAtCompileTime) {
    static_assert(!std::is_constructible_v<Price, CurrencyCode, double>);
    static_assert(!std::is_constructible_v<Price, CurrencyCode, float>);
    static_assert(!std::is_constructible_v<Quantity, double>);
    static_assert(!std::is_constructible_v<Quantity, float>);
    static_assert(!std::is_constructible_v<Quantity, Money>);
    static_assert(!std::is_constructible_v<Price, Quantity>);
    SUCCEED();
}

TEST(NotionalProperties, CommutativeAndDeterministicInSafeRange) {
    auto run = []() {
        std::mt19937_64 rng(20270101ULL);
        std::int64_t checksum = 0;
        for (int i = 0; i < 200; ++i) {
            const std::int64_t p = static_cast<std::int64_t>(rng() % 10000001ULL);
            const std::int64_t q = static_cast<std::int64_t>(rng() % 10000001ULL);
            const Money direct =
                notional(Price(CurrencyCode::USD, p), Quantity(q), RoundingMode::kNearestTiesEven);
            // Multiplication is commutative, so swapping operands must not
            // change the rounded result.
            EXPECT_EQ(direct, notional(Price(CurrencyCode::USD, q), Quantity(p),
                                       RoundingMode::kNearestTiesEven));
            EXPECT_EQ(direct.currency(), CurrencyCode::USD);
            EXPECT_GE(direct.minor_units(), 0);  // non-negative in -> non-negative out
            checksum += direct.minor_units() % 100;
        }
        return checksum;
    };
    const std::int64_t first = run();
    EXPECT_EQ(first, run());  // identical seed -> identical results
}
