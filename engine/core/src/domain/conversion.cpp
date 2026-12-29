#include "engine_core/domain/conversion.hpp"

#include <stdexcept>

#include "engine_core/domain/identifiers.hpp"

namespace agota {

namespace {

auto require_valid_rate(const std::int64_t rate_numerator, const std::int64_t rate_denominator)
    -> void {
    if (rate_numerator < 1 || rate_numerator > kMaxRateTerm || rate_denominator < 1 ||
        rate_denominator > kMaxRateTerm) {
        throw std::invalid_argument(
            "conversion rate must be a positive rational with terms in [1, 10^15]");
    }
}

auto require_distinct_currencies(const CurrencyCode from, const CurrencyCode to) -> void {
    if (from == to) {
        throw std::invalid_argument("conversion requires distinct source and target currencies");
    }
}

}  // namespace

auto CurrencyConversion::convert(const Money& source, const CurrencyCode target,
                                 const std::int64_t rate_numerator,
                                 const std::int64_t rate_denominator, const RoundingMode rounding)
    -> Money {
    require_valid_rate(rate_numerator, rate_denominator);
    require_distinct_currencies(source.currency(), target);

    // target_units = source_units * (num/den) * 10^target_scale / 10^source_scale.
    // Bounds (both scales <= 4 enforced below, rate terms <= 10^15): the
    // numerator stays <= ~9.3e37, inside 128-bit range.
    const int target_scale = minor_unit_scale_pow10(target);
    const int source_scale = minor_unit_scale_pow10(source.currency());
    constexpr int kMaxSupportedScale = 4;
    if (target_scale > kMaxSupportedScale || source_scale > kMaxSupportedScale) {
        throw std::domain_error("currency minor-unit scale too large for conversion intermediates");
    }
    const detail::WideInt numerator =
        detail::wide_mul(source.minor_units(), rate_numerator) * detail::pow10_wide(target_scale);
    const detail::WideInt denominator =
        static_cast<detail::WideInt>(rate_denominator) * detail::pow10_wide(source_scale);
    const std::int64_t converted_units =
        detail::checked_narrow(round_div_wide(numerator, denominator, rounding));
    return Money(target, converted_units);
}

CurrencyConversion::CurrencyConversion(const Money source, const CurrencyCode target,
                                       const std::int64_t rate_numerator,
                                       const std::int64_t rate_denominator, std::string rate_source,
                                       const Timestamp rate_timestamp,
                                       const Timestamp rate_available_from,
                                       const RoundingMode rounding)
    : source_(source),
      converted_(convert(source, target, rate_numerator, rate_denominator, rounding)),
      to_currency_(target),
      rate_numerator_(rate_numerator),
      rate_denominator_(rate_denominator),
      rate_source_(detail::validate_opaque_id(rate_source)),
      rate_timestamp_(rate_timestamp),
      rate_available_from_(rate_available_from),
      rounding_(rounding) {
    if (rate_available_from_ < rate_timestamp_) {
        throw std::invalid_argument("rate availability timestamp precedes the rate timestamp");
    }
}

}  // namespace agota
