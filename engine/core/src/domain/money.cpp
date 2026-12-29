#include "engine_core/domain/money.hpp"

#include "engine_core/domain/detail/fixed_point_format.hpp"

namespace agota {

auto Money::to_string() const -> std::string {
    return detail::format_fixed(minor_units_, minor_unit_scale_pow10(currency_),
                                agota::to_string(currency_));
}

}  // namespace agota
