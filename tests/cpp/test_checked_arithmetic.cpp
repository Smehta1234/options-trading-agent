// Golden + boundary + property tests for the shared checked-arithmetic utility.
// All golden values were computed with an exact integer/Fraction reference
// (see PR description); the property reference below uses an independent
// magnitude-based rounding algorithm, not the implementation under test.

#include "engine_core/domain/checked_arithmetic.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>

namespace {

using agota::checked_add;
using agota::checked_mul;
using agota::checked_neg;
using agota::checked_sub;
using agota::rescale_pow10;
using agota::round_div;
using agota::RoundingMode;
using agota::detail::round_div_wide;

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();

struct RoundCase {
    std::int64_t num;
    std::int64_t den;
    std::int64_t toward_zero;
    std::int64_t floor;
    std::int64_t ceiling;
    std::int64_t ties_even;
};

// Computed independently (Python, exact Fractions).
const RoundCase kRoundCases[] = {
    {201, 2, 100, 100, 101, 100},
    {203, 2, 101, 101, 102, 102},
    {100, 1, 100, 100, 100, 100},
    {-201, 2, -100, -101, -100, -100},
    {-203, 2, -101, -102, -101, -102},
    {7, 2, 3, 3, 4, 4},
    {-7, 2, -3, -4, -3, -4},
    {201, 10, 20, 20, 21, 20},
    {-201, 10, -20, -21, -20, -20},
    {35007, 2, 17503, 17503, 17504, 17504},
    {-35007, 2, -17503, -17504, -17503, -17504},
    {1, 3, 0, 0, 1, 0},
    {-1, 3, 0, -1, 0, 0},
};

struct RescaleCase {
    std::int64_t value;
    int from_scale;
    int to_scale;
    std::int64_t toward_zero;
    std::int64_t floor;
    std::int64_t ceiling;
    std::int64_t ties_even;
};

// Computed independently (Python, exact Fractions). USD 1.005 -> 1.00 and
// USD 1.015 -> 1.02 under ties-to-even are the directive's own examples.
const RescaleCase kRescaleCases[] = {
    {1005, 3, 2, 100, 100, 101, 100},
    {1015, 3, 2, 101, 101, 102, 102},
    {-1005, 3, 2, -100, -101, -100, -100},
    {-1015, 3, 2, -101, -102, -101, -102},
    {123456789, 6, 2, 12345, 12345, 12346, 12346},
};

// Independent reference: absolute-value division with explicit sign handling —
// a different algorithm from round_div_wide (truncation + signed adjustment).
auto reference_round_div(std::int64_t num, std::int64_t den, RoundingMode mode) -> std::int64_t {
    const bool negative = num < 0;
    const std::uint64_t magnitude =
        negative ? 0ULL - static_cast<std::uint64_t>(num) : static_cast<std::uint64_t>(num);
    const std::uint64_t d = static_cast<std::uint64_t>(den);
    std::uint64_t whole = magnitude / d;
    const std::uint64_t remainder = magnitude % d;
    std::uint64_t result = whole;
    switch (mode) {
        case RoundingMode::kTowardZero:
            break;
        case RoundingMode::kFloor:
            if (negative && remainder != 0) {
                ++result;
            }
            break;
        case RoundingMode::kCeiling:
            if (!negative && remainder != 0) {
                ++result;
            }
            break;
        case RoundingMode::kNearestTiesEven: {
            const std::uint64_t twice = remainder * 2;
            if (twice > d || (twice == d && whole % 2 != 0)) {
                ++result;
            }
            break;
        }
    }
    const auto signed_result = static_cast<std::int64_t>(result);
    return negative ? -signed_result : signed_result;
}

}  // namespace

TEST(RoundDiv, MatchesIndependentGoldenTable) {
    for (const RoundCase& c : kRoundCases) {
        EXPECT_EQ(round_div(c.num, c.den, RoundingMode::kTowardZero), c.toward_zero);
        EXPECT_EQ(round_div(c.num, c.den, RoundingMode::kFloor), c.floor);
        EXPECT_EQ(round_div(c.num, c.den, RoundingMode::kCeiling), c.ceiling);
        EXPECT_EQ(round_div(c.num, c.den, RoundingMode::kNearestTiesEven), c.ties_even);
    }
}

TEST(RoundDiv, RejectsInvalidDivisors) {
    EXPECT_THROW(static_cast<void>(round_div(1, 0, RoundingMode::kNearestTiesEven)),
                 std::domain_error);
    EXPECT_THROW(static_cast<void>(round_div_wide(1, 0, RoundingMode::kNearestTiesEven)),
                 std::domain_error);
    EXPECT_THROW(static_cast<void>(round_div(1, -1, RoundingMode::kFloor)), std::domain_error);
}

TEST(RescalePow10, MatchesIndependentGoldenTable) {
    for (const RescaleCase& c : kRescaleCases) {
        EXPECT_EQ(rescale_pow10(c.value, c.from_scale, c.to_scale, RoundingMode::kTowardZero),
                  c.toward_zero);
        EXPECT_EQ(rescale_pow10(c.value, c.from_scale, c.to_scale, RoundingMode::kFloor), c.floor);
        EXPECT_EQ(rescale_pow10(c.value, c.from_scale, c.to_scale, RoundingMode::kCeiling),
                  c.ceiling);
        EXPECT_EQ(rescale_pow10(c.value, c.from_scale, c.to_scale, RoundingMode::kNearestTiesEven),
                  c.ties_even);
    }
}

TEST(RescalePow10, UpscaleIsExactUntilOverflow) {
    EXPECT_EQ(rescale_pow10(5, 0, 2, RoundingMode::kNearestTiesEven), 500);
    EXPECT_EQ(rescale_pow10(1, 2, 6, RoundingMode::kNearestTiesEven), 10000);
    EXPECT_EQ(rescale_pow10(kMax / 1000, 0, 2, RoundingMode::kNearestTiesEven), kMax / 1000 * 100);
    EXPECT_THROW(static_cast<void>(rescale_pow10(kMax, 0, 2, RoundingMode::kNearestTiesEven)),
                 std::overflow_error);
    EXPECT_THROW(static_cast<void>(rescale_pow10(1, -1, 2, RoundingMode::kNearestTiesEven)),
                 std::domain_error);
    EXPECT_THROW(static_cast<void>(rescale_pow10(1, 0, 39, RoundingMode::kNearestTiesEven)),
                 std::domain_error);
    EXPECT_EQ(rescale_pow10(-7, 0, 0, RoundingMode::kFloor), -7);
}

TEST(CheckedOps, BoundaryBehaviour) {
    EXPECT_EQ(checked_add(kMax, 0), kMax);
    EXPECT_EQ(checked_add(kMin, 0), kMin);
    EXPECT_THROW(static_cast<void>(checked_add(kMax, 1)), std::overflow_error);
    EXPECT_THROW(static_cast<void>(checked_add(kMin, -1)), std::overflow_error);
    EXPECT_EQ(checked_sub(kMin, 0), kMin);
    EXPECT_THROW(static_cast<void>(checked_sub(kMin, 1)), std::overflow_error);
    EXPECT_THROW(static_cast<void>(checked_sub(kMax, -1)), std::overflow_error);
    EXPECT_THROW(static_cast<void>(checked_sub(0, kMin)), std::overflow_error);
    EXPECT_EQ(checked_neg(kMax), -kMax);
    EXPECT_EQ(checked_neg(0), 0);
    EXPECT_THROW(static_cast<void>(checked_neg(kMin)), std::overflow_error);
    EXPECT_EQ(checked_mul(kMax, 1), kMax);
    EXPECT_EQ(checked_mul(kMin, 1), kMin);
    EXPECT_EQ(checked_mul(-3, -7), 21);
    EXPECT_THROW(static_cast<void>(checked_mul(kMax, 2)), std::overflow_error);
    EXPECT_THROW(static_cast<void>(checked_mul(kMin, -1)), std::overflow_error);
    EXPECT_THROW(static_cast<void>(checked_mul(kMax, kMax)), std::overflow_error);
}

TEST(WideIntermediate, ProductsExceedingInt64StayExact) {
    const auto huge = agota::detail::wide_mul(kMax, kMax);
    EXPECT_EQ(huge, static_cast<agota::detail::WideInt>(kMax) *
                        static_cast<agota::detail::WideInt>(kMax));
    EXPECT_THROW(static_cast<void>(agota::detail::checked_narrow(huge)), std::overflow_error);
    // 1e15 * 1e15 = 1e30 overflows int64 but the scaled result 1e18 fits.
    const auto scaled = agota::detail::round_div_wide(
        agota::detail::wide_mul(1000000000000000LL, 1000000000000000LL), 1000000000000LL,
        RoundingMode::kNearestTiesEven);
    EXPECT_EQ(agota::detail::checked_narrow(scaled), 1000000000000000000LL);
    EXPECT_THROW(static_cast<void>(agota::detail::pow10_wide(39)), std::domain_error);
    EXPECT_THROW(static_cast<void>(agota::detail::pow10_wide(-1)), std::domain_error);
    EXPECT_EQ(agota::detail::checked_narrow(agota::detail::pow10_wide(18)), 1000000000000000000LL);
}

TEST(CheckedArithmeticProperties, MatchIndependentReferenceAndStayDeterministic) {
    auto run = []() {
        std::mt19937_64 rng(20261229ULL);
        auto next = [&rng](std::int64_t lo, std::int64_t hi) -> std::int64_t {
            return lo + static_cast<std::int64_t>(rng() % static_cast<std::uint64_t>(hi - lo + 1));
        };
        std::int64_t checksum = 0;
        for (int i = 0; i < 500; ++i) {
            const std::int64_t num = next(-1000000000000LL, 1000000000000LL);
            const std::int64_t den = next(1LL, 1000000LL);
            for (const RoundingMode mode :
                 {RoundingMode::kTowardZero, RoundingMode::kFloor, RoundingMode::kCeiling,
                  RoundingMode::kNearestTiesEven}) {
                const std::int64_t got = round_div(num, den, mode);
                EXPECT_EQ(got, reference_round_div(num, den, mode));
                // Reconstruction identity: got * den is within one den of num.
                const std::int64_t back = checked_mul(got, den);
                EXPECT_LE(back <= num ? num - back : back - num, den);
                checksum = checked_add(checksum, got);
            }
        }
        return checksum;
    };
    const std::int64_t first = run();
    const std::int64_t second = run();
    EXPECT_EQ(first, second);
}

TEST(CheckedArithmeticProperties, SmallRangeOpsMatchPlainInt64) {
    std::mt19937_64 rng(20261230ULL);
    for (int i = 0; i < 500; ++i) {
        const std::int64_t a = static_cast<std::int64_t>(rng() % 2000000001ULL) - 1000000000LL;
        const std::int64_t b = static_cast<std::int64_t>(rng() % 2000000001ULL) - 1000000000LL;
        EXPECT_EQ(checked_add(a, b), a + b);
        EXPECT_EQ(checked_sub(a, b), a - b);
        EXPECT_EQ(checked_mul(a, b), a * b);
        EXPECT_EQ(checked_add(a, b), checked_add(b, a));
        EXPECT_EQ(checked_sub(checked_add(a, b), b), a);
        EXPECT_EQ(checked_neg(checked_neg(a)), a);
    }
}

TEST(RoundDivWide, ExtremesStayOverflowFreeAndCorrect) {
    using agota::detail::kWideMax;
    using agota::detail::kWideMin;
    // Regression (review R2): remainder * 2 previously overflowed 128 bits on
    // operands like (kWideMax - 1) / kWideMax. Independent goldens: the ratio
    // is just under 1 and above 1/2, so nearest rounds away from zero to +/-1.
    EXPECT_EQ(round_div_wide(kWideMax - 1, kWideMax, RoundingMode::kNearestTiesEven), 1);
    EXPECT_EQ(round_div_wide(-(kWideMax - 1), kWideMax, RoundingMode::kNearestTiesEven), -1);
    EXPECT_EQ(round_div_wide(kWideMax, kWideMax, RoundingMode::kNearestTiesEven), 1);
    EXPECT_EQ(round_div_wide(kWideMin, kWideMax, RoundingMode::kNearestTiesEven), -1);
    // Exact ties at the extremes: quotients 2^126 (odd predecessor) and
    // 2^126 - 2 (even), plus the negative mirrors. Independently computed.
    const agota::detail::WideInt tie_up = kWideMax / 2 + 1;      // 2^126
    const agota::detail::WideInt tie_down = (kWideMax - 2) / 2;  // 2^126 - 2
    EXPECT_EQ(round_div_wide(kWideMax, 2, RoundingMode::kNearestTiesEven), tie_up);
    EXPECT_EQ(round_div_wide(kWideMax - 2, 2, RoundingMode::kNearestTiesEven), tie_down);
    EXPECT_EQ(round_div_wide(kWideMin + 1, 2, RoundingMode::kNearestTiesEven), -tie_up);
    EXPECT_EQ(round_div_wide(kWideMin, 2, RoundingMode::kNearestTiesEven), -tie_up);
    // Directional modes on the widest operands.
    EXPECT_EQ(round_div_wide(kWideMin, kWideMax, RoundingMode::kFloor), -2);
    EXPECT_EQ(round_div_wide(kWideMin, kWideMax, RoundingMode::kCeiling), -1);
    EXPECT_EQ(round_div_wide(kWideMin + 1, 2, RoundingMode::kFloor), -tie_up);
    EXPECT_EQ(round_div_wide(kWideMin + 1, 2, RoundingMode::kCeiling), -kWideMax / 2);
    EXPECT_EQ(round_div_wide(kWideMax, kWideMax, RoundingMode::kTowardZero), 1);
}

namespace {
// Detection helper: is checked_add(A, B) a valid call? (compile-time only)
template <typename A, typename B, typename = void>
struct addable : std::false_type {};
template <typename A, typename B>
struct addable<A, B, std::void_t<decltype(checked_add(std::declval<A>(), std::declval<B>()))>>
    : std::true_type {};
}  // namespace

TEST(FinancialInteger, UnsupportedTypesAreRejectedAtCompileTime) {
    // Unsigned (wrap risk), bool, floating point and 128-bit (narrowing) are
    // rejected; any signed standard-width integer is accepted, including
    // mixed widths in one call.
    static_assert(!addable<std::uint64_t, std::uint64_t>::value);
    static_assert(!addable<unsigned int, int>::value);
    static_assert(!addable<bool, bool>::value);
    static_assert(!addable<double, double>::value);
    static_assert(!addable<agota::detail::WideInt, agota::detail::WideInt>::value);
    static_assert(addable<int, std::int64_t>::value);
    static_assert(addable<std::int8_t, std::int32_t>::value);
    SUCCEED();
}

TEST(RoundingMode, InvalidEnumValuesAreRejectedOnEveryPath) {
    const auto invalid = static_cast<RoundingMode>(255);
    EXPECT_FALSE(agota::rounding_mode_is_valid(invalid));
    EXPECT_TRUE(agota::rounding_mode_is_valid(RoundingMode::kNearestTiesEven));
    EXPECT_THROW(static_cast<void>(round_div(3, 2, invalid)), std::domain_error);
    EXPECT_THROW(static_cast<void>(round_div_wide(3, 2, invalid)), std::domain_error);
    // The exact same-scale rescale has an early return — the mode is still
    // validated there (review R4).
    EXPECT_THROW(static_cast<void>(rescale_pow10(5, 2, 2, invalid)), std::domain_error);
    EXPECT_THROW(static_cast<void>(rescale_pow10(1005, 3, 2, invalid)), std::domain_error);
    EXPECT_THROW(static_cast<void>(agota::detail::rescale_pow10_wide(5, 2, 2, invalid)),
                 std::domain_error);
}

namespace {
// Detection traits (compile-time only) for the R9 type-protection regressions.
template <typename N, typename D, typename = void>
struct wide_div_ok : std::false_type {};
template <typename N, typename D>
struct wide_div_ok<N, D,
                   std::void_t<decltype(agota::detail::round_div_wide(
                       std::declval<N>(), std::declval<D>(), std::declval<RoundingMode>()))>>
    : std::true_type {};

template <typename V, typename F, typename T, typename = void>
struct rescale_ok : std::false_type {};
template <typename V, typename F, typename T>
struct rescale_ok<
    V, F, T,
    std::void_t<decltype(agota::detail::rescale_pow10_wide(
        std::declval<V>(), std::declval<F>(), std::declval<T>(), std::declval<RoundingMode>()))>>
    : std::true_type {};

template <typename E, typename = void>
struct pow10_ok : std::false_type {};
template <typename E>
struct pow10_ok<E, std::void_t<decltype(agota::detail::pow10_wide(std::declval<E>()))>>
    : std::true_type {};
}  // namespace

TEST(WideArithmetic, FloatingPointAndUnsafeInputsAreRejectedAtCompileTime) {
    // Regression (review R9): the wide functions previously took numeric
    // parameters that silently narrowed doubles (round_div_wide(5.9, 2, ...),
    // rescale_pow10(1, 0.9, 2, ...)) and a value like 1e100 was undefined
    // behaviour on conversion. Now only WideInt and exact-widening signed
    // integers compile; scales are validated in their own type first.
    static_assert(!wide_div_ok<double, int>::value);
    static_assert(!wide_div_ok<double, double>::value);
    static_assert(!wide_div_ok<int, unsigned int>::value);
    static_assert(!wide_div_ok<bool, int>::value);
    static_assert(wide_div_ok<int, int>::value);
    static_assert(wide_div_ok<agota::detail::WideInt, std::int64_t>::value);
    static_assert(wide_div_ok<std::int64_t, agota::detail::WideInt>::value);
    static_assert(!rescale_ok<int, double, int>::value);
    static_assert(!rescale_ok<int, unsigned int, int>::value);
    static_assert(rescale_ok<int, int, int>::value);
    static_assert(rescale_ok<std::int64_t, std::int64_t, int>::value);
    static_assert(!pow10_ok<double>::value);
    static_assert(pow10_ok<int>::value);
    SUCCEED();
}

TEST(WideArithmetic, ScalesAreRangeCheckedBeforeNarrowing) {
    // A huge signed scale must throw a domain error from its own int64 value,
    // never be silently truncated into an int first.
    const std::int64_t huge_scale = std::int64_t{1} << 40;
    EXPECT_THROW(static_cast<void>(rescale_pow10(1, huge_scale, 2, RoundingMode::kNearestTiesEven)),
                 std::domain_error);
    EXPECT_THROW(static_cast<void>(rescale_pow10(1, 2, huge_scale, RoundingMode::kNearestTiesEven)),
                 std::domain_error);
    EXPECT_THROW(static_cast<void>(agota::detail::rescale_pow10_wide(
                     1, huge_scale, 2, RoundingMode::kNearestTiesEven)),
                 std::domain_error);
    // The valid bound 38 passes range validation; the int64 result value then
    // overflows and throws overflow_error (distinct, correct failure).
    EXPECT_THROW(static_cast<void>(rescale_pow10(1, 0, 38, RoundingMode::kNearestTiesEven)),
                 std::overflow_error);
    EXPECT_EQ(rescale_pow10(1, 0, 18, RoundingMode::kNearestTiesEven), 1000000000000000000LL);
}
