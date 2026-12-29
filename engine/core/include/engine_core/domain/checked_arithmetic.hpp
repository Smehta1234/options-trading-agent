#pragma once

// Checked integer arithmetic and the shared rounding policy for all domain
// value types (P02).
//
// Project-wide error mapping (documented in docs/DEVELOPMENT.md):
//   std::invalid_argument — malformed input (bad strings, mixed-currency
//                           ordering, invalid conversion pair/metadata).
//   std::domain_error     — value outside a type's domain (negative
//                           Price/Quantity, quantity underflow, non-positive
//                           divisor, unknown currency or rounding-mode enum,
//                           out-of-range scale).
//   std::overflow_error   — arithmetic result not representable in int64.
//
// No signed-integer operation here can invoke undefined behaviour: every
// potentially overflowing operation runs on a 128-bit wide intermediate or is
// guarded by compiler overflow builtins before the operation happens. A failed
// operation throws; it never returns a misleading zero or partial result.
//
// Type protection: public numeric inputs accept only signed integers no wider
// than int64 (FinancialInteger); the internal wide arithmetic lives in
// namespace detail and accepts only WideInt or such integers (WideOperand), so
// floating-point, bool and unsigned arguments are compile-time errors, and
// scale values are range-checked in their own type before any narrowing.

#include <concepts>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace agota {

// The only integer types accepted by public financial APIs: signed and no
// wider than int64. Rejected at compile time: unsigned integers (a value like
// uint64max would wrap to -1 in a signed field), bool, floating point, and
// 128-bit types (silent narrowing). Smaller signed types widen exactly.
template <typename T>
concept FinancialInteger = std::signed_integral<T> && (sizeof(T) <= sizeof(std::int64_t));

// The one rounding policy for every precision-losing domain operation. The
// mode is always an explicit argument; accounting examples use kNearestTiesEven
// and risk calculations may pick conservative directional modes.
enum class RoundingMode : std::uint8_t {
    kTowardZero,      // truncate toward zero
    kFloor,           // toward negative infinity
    kCeiling,         // toward positive infinity
    kNearestTiesEven  // nearest; exact halves round to the even neighbour
};

// Single centralized mode validity check: values outside the defined enum
// range (reachable only via a cast) are rejected everywhere a mode is accepted,
// including exact-value and early-return paths.
[[nodiscard]] constexpr auto rounding_mode_is_valid(RoundingMode mode) -> bool {
    switch (mode) {
        case RoundingMode::kTowardZero:
        case RoundingMode::kFloor:
        case RoundingMode::kCeiling:
        case RoundingMode::kNearestTiesEven:
            return true;
    }
    return false;
}

[[nodiscard]] constexpr auto require_valid_rounding_mode(RoundingMode mode) -> RoundingMode {
    if (!rounding_mode_is_valid(mode)) {
        throw std::domain_error("unknown rounding mode");
    }
    return mode;
}

namespace detail {

// 128-bit wide intermediate. `__extension__` suppresses -Wpedantic for this
// documented GNU/Clang extension. Portability: supported on the project
// toolchains (Apple Clang on macOS arm64; GCC/Clang on Linux x86-64/arm64);
// not portable to MSVC. All 128-bit usage is isolated to this header.
__extension__ typedef __int128 WideInt;

static_assert(sizeof(WideInt) == 16, "wide intermediate must be 128-bit");

inline constexpr WideInt kWideMax = static_cast<WideInt>(2) * ((WideInt{1} << 126) - 1) + 1;
inline constexpr WideInt kWideMin = -kWideMax - 1;

// Operand types of the internal wide arithmetic: WideInt itself, or a signed
// integer that widens exactly. Floating-point (silent truncation; a value like
// 1e100 is undefined behaviour on conversion), bool and unsigned are
// compile-time errors here too.
template <typename T>
concept WideOperand = std::same_as<T, WideInt> || FinancialInteger<T>;

// Largest supported power-of-ten scale/exponent (10^38 is the widest power of
// ten that fits WideInt with headroom for intermediates).
inline constexpr int kMaxScalePow10 = 38;

// Validate a caller-provided scale in its own type BEFORE narrowing to int;
// throws std::domain_error outside [0, kMaxScalePow10].
template <FinancialInteger S>
[[nodiscard]] inline auto scale_to_int(S scale) -> int {
    const std::int64_t widened = static_cast<std::int64_t>(scale);
    if (widened < 0 || widened > kMaxScalePow10) {
        throw std::domain_error("scale out of range");
    }
    return static_cast<int>(widened);
}

// Exact product of two integer values; cannot overflow WideInt (|a*b| <=
// 2^126 for int64 inputs).
template <FinancialInteger A, FinancialInteger B>
[[nodiscard]] inline auto wide_mul(A a, B b) -> WideInt {
    return static_cast<WideInt>(a) * static_cast<WideInt>(b);
}

// 10^exponent for 0 <= exponent <= 38; anything else throws std::domain_error.
template <FinancialInteger E>
[[nodiscard]] inline auto pow10_wide(E exponent) -> WideInt {
    const int k = scale_to_int(exponent);
    WideInt result = 1;
    for (int i = 0; i < k; ++i) {
        result *= 10;
    }
    return result;
}

// Multiply a wide value by 10^exponent with exact overflow detection (no UB).
template <WideOperand V, FinancialInteger E>
[[nodiscard]] inline auto checked_scale_up_wide(V value, E exponent) -> WideInt {
    const int k = scale_to_int(exponent);
    const WideInt v = static_cast<WideInt>(value);
    if (k == 0 || v == 0) {
        return v;
    }
    const WideInt factor = pow10_wide(k);
    if (v > kWideMax / factor || v < kWideMin / factor) {
        throw std::overflow_error("wide scale-up overflow");
    }
    return v * factor;
}

// Narrow a wide value to int64; throws std::overflow_error if unrepresentable.
[[nodiscard]] inline auto checked_narrow(WideInt value) -> std::int64_t {
    const auto max = static_cast<WideInt>(std::numeric_limits<std::int64_t>::max());
    const auto min = static_cast<WideInt>(std::numeric_limits<std::int64_t>::min());
    if (value > max || value < min) {
        throw std::overflow_error("result not representable in int64");
    }
    return static_cast<std::int64_t>(value);
}

// Divide num by den with the selected rounding mode. One rounding point for
// every precision-losing domain operation; den must be positive. Safe across
// the entire wide domain: the ties-even comparison never doubles the remainder
// (remainder * 2 would overflow 128 bits near +/-2^127).
template <WideOperand N, WideOperand D>
[[nodiscard]] inline auto round_div_wide(N num, D den, RoundingMode mode) -> WideInt {
    static_cast<void>(require_valid_rounding_mode(mode));
    const WideInt n = static_cast<WideInt>(num);
    const WideInt d = static_cast<WideInt>(den);
    if (d <= 0) {
        throw std::domain_error("round_div_wide: divisor must be positive");
    }
    WideInt quotient = n / d;  // C++ integer division truncates toward zero
    const WideInt remainder = n % d;
    switch (mode) {
        case RoundingMode::kTowardZero:
            break;
        case RoundingMode::kFloor:
            if (remainder != 0 && n < 0) {
                --quotient;
            }
            break;
        case RoundingMode::kCeiling:
            if (remainder != 0 && n > 0) {
                ++quotient;
            }
            break;
        case RoundingMode::kNearestTiesEven: {
            // Compare |remainder| against den - |remainder| instead of doubling
            // the remainder: remainder * 2 can overflow 128 bits when |den| is
            // near 2^127. |remainder| < den (den > 0), so |remainder| >= 0 and
            // den - |remainder| >= 1 — no overflow on either side. Ties round
            // to the even neighbour, symmetrically for either sign.
            const WideInt magnitude = remainder < 0 ? -remainder : remainder;
            const WideInt complement = d - magnitude;
            if (magnitude > complement || (magnitude == complement && (quotient & 1) != 0)) {
                if (remainder > 0) {
                    ++quotient;
                } else {
                    --quotient;
                }
            }
            break;
        }
    }
    return quotient;
}

// Rescale a fixed-point value from 10^-from_scale to 10^-to_scale units,
// rounding exactly once when narrowing. Validates the rounding mode on every
// path (including the exact same-scale early return) and both scales in their
// own type before narrowing. Throws on overflow or invalid scales.
template <WideOperand V, FinancialInteger F, FinancialInteger T>
[[nodiscard]] inline auto rescale_pow10_wide(V value, F from_scale, T to_scale, RoundingMode mode)
    -> WideInt {
    static_cast<void>(require_valid_rounding_mode(mode));
    const int from = scale_to_int(from_scale);
    const int to = scale_to_int(to_scale);
    const WideInt v = static_cast<WideInt>(value);
    if (to > from) {
        return checked_scale_up_wide(v, to - from);
    }
    if (to < from) {
        return round_div_wide(v, pow10_wide(from - to), mode);
    }
    return v;
}

}  // namespace detail

template <FinancialInteger A, FinancialInteger B>
[[nodiscard]] inline auto checked_add(A a, B b) -> std::int64_t {
    std::int64_t result = 0;
    if (__builtin_add_overflow(static_cast<std::int64_t>(a), static_cast<std::int64_t>(b),
                               &result)) {
        throw std::overflow_error("checked_add: int64 overflow");
    }
    return result;
}

template <FinancialInteger A, FinancialInteger B>
[[nodiscard]] inline auto checked_sub(A a, B b) -> std::int64_t {
    std::int64_t result = 0;
    if (__builtin_sub_overflow(static_cast<std::int64_t>(a), static_cast<std::int64_t>(b),
                               &result)) {
        throw std::overflow_error("checked_sub: int64 overflow");
    }
    return result;
}

template <FinancialInteger T>
[[nodiscard]] inline auto checked_neg(T a) -> std::int64_t {
    std::int64_t result = 0;
    if (__builtin_sub_overflow(std::int64_t{0}, static_cast<std::int64_t>(a), &result)) {
        throw std::overflow_error("checked_neg: int64 overflow");
    }
    return result;
}

template <FinancialInteger A, FinancialInteger B>
[[nodiscard]] inline auto checked_mul(A a, B b) -> std::int64_t {
    std::int64_t result = 0;
    if (__builtin_mul_overflow(static_cast<std::int64_t>(a), static_cast<std::int64_t>(b),
                               &result)) {
        throw std::overflow_error("checked_mul: int64 overflow");
    }
    return result;
}

// int64 convenience wrapper over the wide divide; throws std::overflow_error
// if the rounded result is unrepresentable.
template <FinancialInteger N, FinancialInteger D>
[[nodiscard]] inline auto round_div(N num, D den, RoundingMode mode) -> std::int64_t {
    return detail::checked_narrow(detail::round_div_wide(static_cast<detail::WideInt>(num),
                                                         static_cast<detail::WideInt>(den), mode));
}

// int64 convenience wrapper around detail::rescale_pow10_wide.
template <FinancialInteger V, FinancialInteger F, FinancialInteger T>
[[nodiscard]] inline auto rescale_pow10(V value, F from_scale, T to_scale, RoundingMode mode)
    -> std::int64_t {
    return detail::checked_narrow(detail::rescale_pow10_wide(static_cast<detail::WideInt>(value),
                                                             from_scale, to_scale, mode));
}

}  // namespace agota
