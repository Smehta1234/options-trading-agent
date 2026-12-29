#pragma once

// Fixed-point monetary value (P02): signed int64 minor units plus explicit
// CurrencyCode. INR and USD use two decimal places (paise/cents) per the
// central scale table in currency.hpp. Negative money is permitted (losses,
// liabilities, bookkeeping corrections). Floating-point construction is
// rejected at compile time; mixed-currency arithmetic and ordering fail
// explicitly; equality includes currency identity.

#include <compare>
#include <concepts>
#include <cstdint>
#include <stdexcept>
#include <string>

#include "engine_core/domain/checked_arithmetic.hpp"
#include "engine_core/domain/currency.hpp"

namespace agota {

class Money {
public:
    // Signed integer amount; unsigned, bool, floating-point and 128-bit
    // arguments are rejected at compile time (FinancialInteger), invalid
    // currency values at runtime (require_valid_currency).
    template <FinancialInteger T>
    Money(CurrencyCode currency, T minor_units)
        : currency_(require_valid_currency(currency)), minor_units_(minor_units) {}

    // Floating-point financial construction is rejected at compile time (the
    // constrained template only participates in overload resolution for
    // floating-point arguments, so integer literals stay unambiguous).
    template <std::floating_point T>
    Money(CurrencyCode, T) = delete;

    [[nodiscard]] auto currency() const -> CurrencyCode { return currency_; }
    [[nodiscard]] auto minor_units() const -> std::int64_t { return minor_units_; }

    [[nodiscard]] auto is_zero() const -> bool { return minor_units_ == 0; }
    [[nodiscard]] auto is_positive() const -> bool { return minor_units_ > 0; }
    [[nodiscard]] auto is_negative() const -> bool { return minor_units_ < 0; }

    // Checked same-currency arithmetic. Mixed currencies throw
    // std::invalid_argument; unrepresentable results throw std::overflow_error.
    [[nodiscard]] auto add(const Money& rhs) const -> Money {
        require_same_currency(rhs.currency_);
        return Money(currency_, checked_add(minor_units_, rhs.minor_units_));
    }

    [[nodiscard]] auto subtract(const Money& rhs) const -> Money {
        require_same_currency(rhs.currency_);
        return Money(currency_, checked_sub(minor_units_, rhs.minor_units_));
    }

    [[nodiscard]] auto negate() const -> Money {
        return Money(currency_, checked_neg(minor_units_));
    }

    // Deterministic, locale-independent rendering: "INR 151.00", "USD -5.00".
    [[nodiscard]] auto to_string() const -> std::string;

    [[nodiscard]] static auto zero(CurrencyCode currency) -> Money { return Money(currency, 0); }

    // Equality compares the (currency, amount) pair: USD 5 != INR 5 by identity.
    friend auto operator==(const Money&, const Money&) -> bool = default;

    // Mixed-currency ordering is a financial comparison that must never be
    // silently wrong, so it throws instead of comparing raw minor units.
    friend auto operator<=>(const Money& lhs, const Money& rhs) -> std::strong_ordering {
        if (lhs.currency_ != rhs.currency_) {
            throw std::invalid_argument("cannot order amounts in different currencies");
        }
        return lhs.minor_units_ <=> rhs.minor_units_;
    }

private:
    CurrencyCode currency_;
    std::int64_t minor_units_;

    auto require_same_currency(CurrencyCode other) const -> void {
        if (currency_ != other) {
            throw std::invalid_argument("mixed-currency money operation");
        }
    }
};

}  // namespace agota
