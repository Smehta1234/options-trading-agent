#pragma once

// Currency identity and per-currency monetary scale (P02). The tables below are
// the single central definition: adding a currency means one enum value plus
// one row per table, and no financial arithmetic changes (all arithmetic is
// same-currency and reads the scale from here).

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace agota {

enum class CurrencyCode : std::uint8_t {
    INR,
    USD,
};

inline constexpr int kCurrencyCount = 2;

// Exact uppercase ISO-style code ("INR", "USD"). Anything else — empty,
// lowercase, unknown — throws std::invalid_argument. No unknown currency ever
// maps to a default.
[[nodiscard]] auto parse_currency(std::string_view code) -> CurrencyCode;

[[nodiscard]] auto to_string(CurrencyCode currency) -> std::string_view;

// Decimal digits in the currency's minor unit (INR paise, USD cents: both 2).
[[nodiscard]] constexpr auto minor_unit_scale_pow10(CurrencyCode currency) -> int {
    constexpr int kScales[kCurrencyCount] = {2, 2};  // indexed by underlying enum value
    return kScales[static_cast<std::size_t>(currency)];
}

}  // namespace agota
