#pragma once

// Currency-aware equity price (P02): non-negative int64 fixed point at six
// decimal places. Zero is representable as a valuation placeholder but never
// implies a zero-priced trade is valid (order-price validation is deferred to
// the instrument/risk layers). No arithmetic: the only price computation is
// notional(), rounded once into Money.

#include <compare>
#include <concepts>
#include <cstdint>
#include <stdexcept>
#include <string>

#include "engine_core/domain/currency.hpp"
#include "engine_core/domain/money.hpp"
#include "engine_core/domain/quantity.hpp"

namespace agota {

class Price {
public:
    static constexpr int kScalePow10 = 6;  // six decimal places

    // Signed integer units; unsigned, bool, floating-point and 128-bit
    // arguments are rejected at compile time (FinancialInteger), invalid
    // currency values at runtime (require_valid_currency).
    template <FinancialInteger T>
    Price(CurrencyCode currency, T units)
        : currency_(require_valid_currency(currency)), units_(units) {
        if (units_ < 0) {
            throw std::domain_error("price cannot be negative");
        }
    }

    // Floating-point financial construction is rejected at compile time (the
    // constrained template keeps integer literals unambiguous).
    template <std::floating_point T>
    Price(CurrencyCode, T) = delete;

    [[nodiscard]] auto currency() const -> CurrencyCode { return currency_; }
    [[nodiscard]] auto units() const -> std::int64_t { return units_; }
    [[nodiscard]] auto is_zero() const -> bool { return units_ == 0; }

    // Deterministic, locale-independent rendering: "USD 150.125000".
    [[nodiscard]] auto to_string() const -> std::string;

    // Equality compares the (currency, amount) pair; ordering across different
    // currencies throws (same rule as Money).
    friend auto operator==(const Price&, const Price&) -> bool = default;

    friend auto operator<=>(const Price& lhs, const Price& rhs) -> std::strong_ordering {
        if (lhs.currency_ != rhs.currency_) {
            throw std::invalid_argument("cannot order prices in different currencies");
        }
        return lhs.units_ <=> rhs.units_;
    }

private:
    CurrencyCode currency_;
    std::int64_t units_;
};

// Trade notional: exact fixed-point price x quantity, rounded once (with the
// explicitly selected mode) into the price's currency. Overflow-safe including
// intermediate products that exceed 64 bits: the multiplication runs on a
// 128-bit wide intermediate, so a representable final amount is returned
// correctly even when a plain int64 product would have overflowed.
[[nodiscard]] auto notional(const Price& price, const Quantity& quantity, RoundingMode rounding)
    -> Money;

}  // namespace agota
