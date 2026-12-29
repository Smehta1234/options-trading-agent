#pragma once

// Currency identity and per-currency monetary scale (P02). The tables below are
// the single central definition: adding a currency means one enum value plus
// one row per table, and no financial arithmetic changes (all arithmetic is
// same-currency and reads the scale from here).

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace agota {

enum class CurrencyCode : std::uint8_t {
    INR,
    USD,
};

inline constexpr int kCurrencyCount = 2;

// Single centralized validity check. Values outside the defined enum range are
// reachable only via a cast; they are invalid everywhere and never fall back to
// a default currency.
[[nodiscard]] constexpr auto currency_is_valid(CurrencyCode currency) -> bool {
    return static_cast<unsigned>(currency) < static_cast<unsigned>(kCurrencyCount);
}

// Throws std::domain_error for values outside the defined enum range; returns
// the value unchanged otherwise. Every public currency-bearing construction
// boundary calls this.
[[nodiscard]] constexpr auto require_valid_currency(CurrencyCode currency) -> CurrencyCode {
    if (!currency_is_valid(currency)) {
        throw std::domain_error("unknown currency code");
    }
    return currency;
}

// Exact uppercase ISO-style code ("INR", "USD"). Anything else — empty,
// lowercase, unknown — throws std::invalid_argument. No unknown currency ever
// maps to a default.
[[nodiscard]] auto parse_currency(std::string_view code) -> CurrencyCode;

[[nodiscard]] auto to_string(CurrencyCode currency) -> std::string_view;

// Decimal digits in the currency's minor unit (INR paise, USD cents: both 2).
// Safe for any enum value: invalid values throw instead of indexing out of
// bounds. Valid lookups remain compile-time evaluable.
[[nodiscard]] constexpr auto minor_unit_scale_pow10(CurrencyCode currency) -> int {
    if (!currency_is_valid(currency)) {
        throw std::domain_error("unknown currency code");
    }
    constexpr int kScales[kCurrencyCount] = {2, 2};  // indexed by underlying enum value
    return kScales[static_cast<std::size_t>(currency)];
}

}  // namespace agota
