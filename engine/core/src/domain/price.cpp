#include "engine_core/domain/price.hpp"

#include "engine_core/domain/detail/fixed_point_format.hpp"

namespace agota {

auto Price::to_string() const -> std::string {
    return detail::format_fixed(units_, kScalePow10, agota::to_string(currency_));
}

auto notional(const Price& price, const Quantity& quantity, const RoundingMode rounding) -> Money {
    const detail::WideInt product = detail::wide_mul(price.units(), quantity.units());
    const std::int64_t money_units = detail::checked_narrow(
        detail::rescale_pow10_wide(product, Price::kScalePow10 + Quantity::kScalePow10,
                                   minor_unit_scale_pow10(price.currency()), rounding));
    return Money(price.currency(), money_units);
}

}  // namespace agota
