// Golden + boundary + property tests for Money and CurrencyCode. Golden values
// were computed with an exact integer/Fraction reference, never with the code
// under test (see PR description).

#include "engine_core/domain/money.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>

#include "engine_core/domain/price.hpp"
#include "engine_core/domain/quantity.hpp"

namespace {

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();

using agota::CurrencyCode;
using agota::Money;

}  // namespace

TEST(CurrencyCode, InvalidEnumValuesAreRejectedCentrally) {
    const auto invalid = static_cast<CurrencyCode>(255);
    EXPECT_FALSE(agota::currency_is_valid(invalid));
    EXPECT_TRUE(agota::currency_is_valid(CurrencyCode::INR));
    EXPECT_THROW(static_cast<void>(agota::minor_unit_scale_pow10(invalid)), std::domain_error);
    // Valid lookups remain compile-time evaluable.
    static_assert(agota::minor_unit_scale_pow10(CurrencyCode::INR) == 2);
    static_assert(agota::minor_unit_scale_pow10(CurrencyCode::USD) == 2);
}

TEST(CurrencyCode, ParsesExactSupportedCodesOnly) {
    EXPECT_EQ(agota::parse_currency("INR"), CurrencyCode::INR);
    EXPECT_EQ(agota::parse_currency("USD"), CurrencyCode::USD);
    EXPECT_EQ(agota::to_string(CurrencyCode::INR), "INR");
    EXPECT_EQ(agota::to_string(CurrencyCode::USD), "USD");
    EXPECT_THROW(static_cast<void>(agota::parse_currency("EUR")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(agota::parse_currency("inr")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(agota::parse_currency("")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(agota::parse_currency("INR ")), std::invalid_argument);
    // Scales are defined centrally: two decimals for both INR and USD.
    EXPECT_EQ(agota::minor_unit_scale_pow10(CurrencyCode::INR), 2);
    EXPECT_EQ(agota::minor_unit_scale_pow10(CurrencyCode::USD), 2);
}

TEST(Money, GoldenArithmetic) {
    // INR 100.25 + INR 50.75 = INR 151.00 (directive golden).
    const Money a(CurrencyCode::INR, 10025);
    const Money b(CurrencyCode::INR, 5075);
    EXPECT_EQ(a.add(b), Money(CurrencyCode::INR, 15100));
    EXPECT_EQ(a.add(b).to_string(), "INR 151.00");
    // USD 10.00 - USD 15.00 = USD -5.00 (directive golden).
    const Money c(CurrencyCode::USD, 1000);
    const Money d(CurrencyCode::USD, 1500);
    EXPECT_EQ(c.subtract(d), Money(CurrencyCode::USD, -500));
    EXPECT_EQ(c.subtract(d).to_string(), "USD -5.00");
    EXPECT_EQ(d.subtract(c), Money(CurrencyCode::USD, 500));
    EXPECT_EQ(Money(CurrencyCode::USD, -500).negate(), Money(CurrencyCode::USD, 500));
    EXPECT_EQ(Money::zero(CurrencyCode::INR), Money(CurrencyCode::INR, 0));
    EXPECT_TRUE(Money::zero(CurrencyCode::INR).is_zero());
    EXPECT_TRUE(Money(CurrencyCode::USD, -1).is_negative());
    EXPECT_TRUE(Money(CurrencyCode::USD, 1).is_positive());
}

TEST(Money, DeterministicLocaleIndependentFormatting) {
    EXPECT_EQ(Money(CurrencyCode::USD, 18245).to_string(), "USD 182.45");
    EXPECT_EQ(Money(CurrencyCode::USD, 0).to_string(), "USD 0.00");
    EXPECT_EQ(Money(CurrencyCode::INR, -1).to_string(), "INR -0.01");
    // INT64_MIN minor units format without UB (magnitude via unsigned math):
    // -9223372036854775808 paise = -92233720368547758.08 INR (independently computed).
    EXPECT_EQ(Money(CurrencyCode::INR, kMin).to_string(), "INR -92233720368547758.08");
    EXPECT_EQ(Money(CurrencyCode::USD, kMax).to_string(), "USD 92233720368547758.07");
}

TEST(Money, MixedCurrencyOperationsFailExplicitly) {
    const Money inr(CurrencyCode::INR, 10025);
    const Money usd(CurrencyCode::USD, 10025);
    EXPECT_THROW(static_cast<void>(inr.add(usd)), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(inr.subtract(usd)), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(inr <=> usd), std::invalid_argument);
    // Equality includes currency identity: USD 100.25 != INR 100.25.
    EXPECT_FALSE(inr == usd);
    EXPECT_TRUE(inr == Money(CurrencyCode::INR, 10025));
}

TEST(Money, Ordering) {
    const Money usd5(CurrencyCode::USD, 500);
    const Money usd6(CurrencyCode::USD, 600);
    EXPECT_TRUE(usd5 < usd6);
    EXPECT_TRUE(Money(CurrencyCode::USD, -1) < Money(CurrencyCode::USD, 0));
    EXPECT_TRUE(Money(CurrencyCode::USD, 1) > Money(CurrencyCode::USD, -600));
}

TEST(Money, OverflowFailsExplicitlyNeverSilently) {
    const Money usd_max(CurrencyCode::USD, kMax);
    const Money usd_min(CurrencyCode::USD, kMin);
    const Money one(CurrencyCode::USD, 1);
    EXPECT_THROW(static_cast<void>(usd_max.add(one)), std::overflow_error);
    EXPECT_THROW(static_cast<void>(usd_min.subtract(one)), std::overflow_error);
    EXPECT_THROW(static_cast<void>(usd_min.negate()), std::overflow_error);
    EXPECT_EQ(usd_max.add(Money::zero(CurrencyCode::USD)), usd_max);
}

TEST(Money, InvalidCurrencyIsRejectedAtConstruction) {
    const auto invalid = static_cast<CurrencyCode>(255);
    EXPECT_THROW(Money(invalid, 100), std::domain_error);
    EXPECT_THROW(static_cast<void>(Money::zero(invalid)), std::domain_error);
    // Arithmetic can never see an invalid currency: nothing constructs one.
    const Money valid(CurrencyCode::USD, 100);
    EXPECT_NO_THROW(static_cast<void>(valid.add(Money(CurrencyCode::USD, 1))));
}

TEST(Money, UnsignedBoolAndWideAmountsAreRejectedAtCompileTime) {
    static_assert(!std::is_constructible_v<Money, CurrencyCode, unsigned int>);
    static_assert(!std::is_constructible_v<Money, CurrencyCode, std::uint64_t>);
    static_assert(!std::is_constructible_v<Money, CurrencyCode, bool>);
    static_assert(!std::is_constructible_v<Money, CurrencyCode, agota::detail::WideInt>);
    static_assert(std::is_constructible_v<Money, CurrencyCode, int>);
    static_assert(std::is_constructible_v<Money, CurrencyCode, std::int64_t>);
    SUCCEED();
}

TEST(Money, SmallerSignedAmountsWidenExactly) {
    EXPECT_EQ(Money(CurrencyCode::USD, std::int8_t{-5}).minor_units(), -5);
    EXPECT_EQ(Money(CurrencyCode::USD, std::int16_t{1234}).minor_units(), 1234);
    EXPECT_EQ(Money(CurrencyCode::USD, std::int32_t{-100000}).minor_units(), -100000);
}

TEST(Money, FloatingPointConstructionIsRejectedAtCompileTime) {
    static_assert(!std::is_constructible_v<Money, CurrencyCode, float>);
    static_assert(!std::is_constructible_v<Money, CurrencyCode, double>);
    static_assert(!std::is_constructible_v<Money, CurrencyCode, long double>);
    static_assert(!std::is_constructible_v<Money, std::int64_t>);  // currency is required
    static_assert(!std::is_constructible_v<Money, agota::Quantity>);
    static_assert(!std::is_constructible_v<Money, agota::Price>);
    SUCCEED();
}

TEST(MoneyProperties, SameCurrencyArithmeticInSafeRange) {
    std::mt19937_64 rng(20261231ULL);
    auto next = [&rng]() -> std::int64_t {
        return static_cast<std::int64_t>(rng() % 200000000000000001ULL) - 100000000000000000LL;
    };
    std::int64_t checksum = 0;
    for (int i = 0; i < 200; ++i) {
        const CurrencyCode currency = (rng() % 2 == 0) ? CurrencyCode::INR : CurrencyCode::USD;
        const Money a(currency, next());
        const Money b(currency, next());
        // Commutativity, reversibility, currency preservation; operands in
        // +/-1e17 keep every intermediate representable.
        EXPECT_EQ(a.add(b), b.add(a));
        EXPECT_EQ(a.add(b).subtract(b), a);
        EXPECT_EQ(a.add(b).currency(), currency);
        EXPECT_EQ(a.subtract(a), Money::zero(currency));
        checksum += a.minor_units() % 1000;
    }
    EXPECT_GT(checksum, -1000 * 200);
}
