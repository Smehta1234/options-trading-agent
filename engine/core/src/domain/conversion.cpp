#include "engine_core/domain/conversion.hpp"

#include <stdexcept>

#include "engine_core/domain/identifiers.hpp"

namespace agota::detail {

auto supplied_rate_convert(const Money& source, const ExchangeRate& rate,
                           const RoundingMode rounding) -> Money {
    if (source.currency() != rate.source()) {
        throw std::invalid_argument("money currency does not match the rate's source currency");
    }
    // target_units = source_units * (num/den) * 10^target_scale / 10^source_scale.
    // Bounds (scales <= 4 below, rate terms <= 10^15 validated by ExchangeRate):
    // the numerator stays <= ~9.3e37, inside 128-bit range.
    const int target_scale = minor_unit_scale_pow10(rate.target());
    const int source_scale = minor_unit_scale_pow10(source.currency());
    constexpr int kMaxSupportedScale = 4;
    if (target_scale > kMaxSupportedScale || source_scale > kMaxSupportedScale) {
        throw std::domain_error("currency minor-unit scale too large for conversion intermediates");
    }
    const WideInt numerator =
        wide_mul(source.minor_units(), rate.numerator()) * pow10_wide(target_scale);
    const WideInt denominator = static_cast<WideInt>(rate.denominator()) * pow10_wide(source_scale);
    const std::int64_t converted_units =
        checked_narrow(round_div_wide(numerator, denominator, rounding));
    return Money(rate.target(), converted_units);
}

}  // namespace agota::detail

namespace agota {

CurrencyConversion::CurrencyConversion(const Money source, const ExchangeRate rate,
                                       std::string rate_source, const Timestamp rate_timestamp,
                                       const Timestamp rate_available_from,
                                       const RoundingMode rounding)
    : source_(source),
      converted_(detail::supplied_rate_convert(source, rate, rounding)),
      rate_(rate),
      rate_source_(detail::validate_opaque_id(rate_source)),
      rate_timestamp_(rate_timestamp),
      rate_available_from_(rate_available_from),
      rounding_(rounding) {
    if (rate_available_from_ < rate_timestamp_) {
        throw std::invalid_argument("rate availability timestamp precedes the rate timestamp");
    }
}

}  // namespace agota
