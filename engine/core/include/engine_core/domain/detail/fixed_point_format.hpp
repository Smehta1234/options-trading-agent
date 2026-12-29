#pragma once

// Internal shared decimal formatting for fixed-point domain types (P02).
// Locale-independent by construction: digits are emitted manually, never via
// streams, put_money or locale facets.

#include <cstdint>
#include <string>
#include <string_view>

namespace agota::detail {

// Renders minor units at 10^-scale_pow10, prefixed like "USD -5.00" (or, with
// an empty prefix, like "2.000000"). Supports scale 0 for future zero-decimal
// currencies (no decimal point is emitted).
[[nodiscard]] inline auto format_fixed(std::int64_t units, int scale_pow10, std::string_view prefix)
    -> std::string {
    const bool negative = units < 0;
    // Magnitude via unsigned arithmetic: safe for INT64_MIN.
    const std::uint64_t magnitude =
        negative ? (0ULL - static_cast<std::uint64_t>(units)) : static_cast<std::uint64_t>(units);

    std::uint64_t divisor = 1;
    for (int i = 0; i < scale_pow10; ++i) {
        divisor *= 10;
    }
    const std::uint64_t whole = magnitude / divisor;
    const std::uint64_t fraction = magnitude % divisor;

    std::string out;
    if (!prefix.empty()) {
        out.append(prefix);
        out.append(negative ? " -" : " ");
    } else if (negative) {
        out.append("-");
    }
    out.append(std::to_string(whole));
    if (scale_pow10 > 0) {
        std::string digits = std::to_string(fraction);
        if (digits.size() < static_cast<std::size_t>(scale_pow10)) {
            digits.insert(0, static_cast<std::size_t>(scale_pow10) - digits.size(), '0');
        }
        out.append(".");
        out.append(digits);
    }
    return out;
}

}  // namespace agota::detail
