#pragma once

// Explicit currency conversion (P02). ExchangeRate is a validated, currency-
// pair-aware rate: it carries its source and target currencies independently,
// so a rate intended for one direction can never be silently applied to the
// opposite pair. CurrencyConversion preserves every input needed to reproduce
// the calculation: source Money, the pair-aware rate, rate source, rate
// timestamp, availability timestamp and rounding mode. Production conversions
// must go through CurrencyConversion records (journaled from P05); convert()
// is the pure supplied-rate operation a record reproduces. Rate sourcing and
// freshness policy is P11, journaling is P05.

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

// Validated positive rational rate for one explicit currency pair. Direction
// convention: numerator/denominator = target-currency units per source-currency
// unit (e.g. 83.125 INR per USD = 83125/1000 for the pair USD -> INR). Reversed
// or same-currency pairs are rejected at construction.
class ExchangeRate {
public:
    template <FinancialInteger N, FinancialInteger D>
    ExchangeRate(CurrencyCode source, CurrencyCode target, N numerator, D denominator)
        : source_(require_valid_currency(source)),
          target_(require_valid_currency(target)),
          numerator_(static_cast<std::int64_t>(numerator)),
          denominator_(static_cast<std::int64_t>(denominator)) {
        if (source_ == target_) {
            throw std::invalid_argument(
                "exchange rate requires distinct source and target currencies");
        }
        if (numerator_ < 1 || numerator_ > kMaxRateTerm || denominator_ < 1 ||
            denominator_ > kMaxRateTerm) {
            throw std::invalid_argument(
                "exchange rate must be a positive rational with terms in [1, 10^15]");
        }
    }

    // Floating-point rate arguments are rejected at compile time (they would
    // narrow silently); rates are positive integer rationals.
    template <std::floating_point N>
    ExchangeRate(CurrencyCode, CurrencyCode, N, std::int64_t) = delete;
    template <std::floating_point D>
    ExchangeRate(CurrencyCode, CurrencyCode, std::int64_t, D) = delete;

    [[nodiscard]] auto source() const -> CurrencyCode { return source_; }
    [[nodiscard]] auto target() const -> CurrencyCode { return target_; }
    [[nodiscard]] auto numerator() const -> std::int64_t { return numerator_; }
    [[nodiscard]] auto denominator() const -> std::int64_t { return denominator_; }

    friend auto operator==(const ExchangeRate&, const ExchangeRate&) -> bool = default;

private:
    CurrencyCode source_;
    CurrencyCode target_;
    std::int64_t numerator_;
    std::int64_t denominator_;
};

class CurrencyConversion {
public:
    // Validates everything up front and computes the converted Money exactly
    // once: the Money's currency must equal the rate's source currency and the
    // result is expressed in the rate's target currency. Throws
    // std::invalid_argument for mismatched pairs or inconsistent metadata,
    // std::domain_error for invalid enum values, std::overflow_error for
    // unrepresentable results.
    CurrencyConversion(Money source, ExchangeRate rate, std::string rate_source,
                       Timestamp rate_timestamp, Timestamp rate_available_from,
                       RoundingMode rounding);

    // Copy-constructible but NOT assignable (review R10): default copy
    // assignment is not exception-safe for an audited record — a failed
    // rate-source string allocation could leave the destination with new
    // financial values and old metadata. Records have no assignment use case:
    // re-record instead of re-assigning. Copies are cheap and keep the
    // no-moved-from-state invariant.
    CurrencyConversion(const CurrencyConversion&) = default;
    auto operator=(const CurrencyConversion&) -> CurrencyConversion& = delete;

    [[nodiscard]] auto source_money() const -> const Money& { return source_; }
    [[nodiscard]] auto converted_money() const -> const Money& { return converted_; }
    [[nodiscard]] auto rate() const -> const ExchangeRate& { return rate_; }
    [[nodiscard]] auto from_currency() const -> CurrencyCode { return rate_.source(); }
    [[nodiscard]] auto to_currency() const -> CurrencyCode { return rate_.target(); }
    [[nodiscard]] auto rate_numerator() const -> std::int64_t { return rate_.numerator(); }
    [[nodiscard]] auto rate_denominator() const -> std::int64_t { return rate_.denominator(); }
    [[nodiscard]] auto rate_source() const -> const std::string& { return rate_source_; }
    [[nodiscard]] auto rate_timestamp() const -> Timestamp { return rate_timestamp_; }
    [[nodiscard]] auto rate_available_from() const -> Timestamp { return rate_available_from_; }
    [[nodiscard]] auto rounding_mode() const -> RoundingMode { return rounding_; }

private:
    Money source_;
    Money converted_;
    ExchangeRate rate_;
    std::string rate_source_;
    Timestamp rate_timestamp_;
    Timestamp rate_available_from_;
    RoundingMode rounding_;
};

namespace detail {

// Internal raw supplied-rate conversion (Money -> Money):
//   target_units = round(source_units * num/den * 10^target_scale / 10^source_scale)
// evaluated on a 128-bit wide intermediate and rounded exactly once; the Money
// currency must match the rate's source currency. This is the operation a
// CurrencyConversion record uses and reproduces — the public conversion path
// is the auditable record, not this helper.
[[nodiscard]] auto supplied_rate_convert(const Money& source, const ExchangeRate& rate,
                                         RoundingMode rounding) -> Money;

}  // namespace detail

}  // namespace agota
