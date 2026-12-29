#pragma once

// Explicit currency conversion record (P02). Preserves every input needed to
// reproduce the calculation: source Money, target currency, the supplied
// positive rational rate expressed as target-currency units per
// source-currency unit (e.g. 83.125 INR per USD = 83125/1000), rate source,
// rate timestamp, availability timestamp and rounding mode. Pure supplied-rate
// arithmetic only: rate sourcing/freshness policy is P11, journaling is P05.

#include <compare>
#include <concepts>
#include <cstdint>
#include <string>

#include "engine_core/domain/checked_arithmetic.hpp"
#include "engine_core/domain/currency.hpp"
#include "engine_core/domain/money.hpp"
#include "engine_core/domain/timestamp.hpp"

namespace agota {

// Bound on each rate term (numerator and denominator). Keeps wide intermediates
// far inside 128 bits; every real FX rate quoted to sane precision fits easily.
inline constexpr std::int64_t kMaxRateTerm = 1'000'000'000'000'000;  // 10^15

class CurrencyConversion {
public:
    // Validates everything up front and computes the converted Money exactly
    // once. Throws std::invalid_argument for invalid rates, same-currency pairs
    // or inconsistent metadata; std::overflow_error for unrepresentable results.
    CurrencyConversion(Money source, CurrencyCode target, std::int64_t rate_numerator,
                       std::int64_t rate_denominator, std::string rate_source,
                       Timestamp rate_timestamp, Timestamp rate_available_from,
                       RoundingMode rounding);

    // Floating-point rate arguments are rejected at compile time (they would
    // narrow silently); rates are positive integer rationals. The constrained
    // templates only participate in overload resolution for floating-point
    // arguments, so integer arguments stay unambiguous.
    template <std::floating_point Rate>
    CurrencyConversion(Money, CurrencyCode, Rate, std::int64_t, std::string, Timestamp, Timestamp,
                       RoundingMode) = delete;
    template <std::floating_point Rate>
    CurrencyConversion(Money, CurrencyCode, std::int64_t, Rate, std::string, Timestamp, Timestamp,
                       RoundingMode) = delete;

    [[nodiscard]] auto source_money() const -> const Money& { return source_; }
    [[nodiscard]] auto converted_money() const -> const Money& { return converted_; }
    [[nodiscard]] auto from_currency() const -> CurrencyCode { return source_.currency(); }
    [[nodiscard]] auto to_currency() const -> CurrencyCode { return to_currency_; }
    [[nodiscard]] auto rate_numerator() const -> std::int64_t { return rate_numerator_; }
    [[nodiscard]] auto rate_denominator() const -> std::int64_t { return rate_denominator_; }
    [[nodiscard]] auto rate_source() const -> const std::string& { return rate_source_; }
    [[nodiscard]] auto rate_timestamp() const -> Timestamp { return rate_timestamp_; }
    [[nodiscard]] auto rate_available_from() const -> Timestamp { return rate_available_from_; }
    [[nodiscard]] auto rounding_mode() const -> RoundingMode { return rounding_; }

    // The pure supplied-rate conversion the record performs:
    //   target_units = round(source_units * num/den * 10^target_scale / 10^source_scale)
    // evaluated on a 128-bit wide intermediate and rounded exactly once.
    [[nodiscard]] static auto convert(const Money& source, CurrencyCode target,
                                      std::int64_t rate_numerator, std::int64_t rate_denominator,
                                      RoundingMode rounding) -> Money;

    // Floating-point rate arguments are rejected at compile time.
    template <std::floating_point Rate>
    static auto convert(const Money&, CurrencyCode, Rate, std::int64_t, RoundingMode) = delete;
    template <std::floating_point Rate>
    static auto convert(const Money&, CurrencyCode, std::int64_t, Rate, RoundingMode) = delete;

private:
    Money source_;
    Money converted_;
    CurrencyCode to_currency_;
    std::int64_t rate_numerator_;
    std::int64_t rate_denominator_;
    std::string rate_source_;
    Timestamp rate_timestamp_;
    Timestamp rate_available_from_;
    RoundingMode rounding_;
};

}  // namespace agota
