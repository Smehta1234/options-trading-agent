#include "engine_core/domain/currency.hpp"

#include <stdexcept>

namespace agota {

auto parse_currency(const std::string_view code) -> CurrencyCode {
    if (code == "INR") {
        return CurrencyCode::INR;
    }
    if (code == "USD") {
        return CurrencyCode::USD;
    }
    throw std::invalid_argument("unsupported currency code");
}

auto to_string(const CurrencyCode currency) -> std::string_view {
    switch (currency) {
        case CurrencyCode::INR:
            return "INR";
        case CurrencyCode::USD:
            return "USD";
    }
    throw std::invalid_argument("unknown currency code");
}

}  // namespace agota
