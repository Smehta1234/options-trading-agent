#pragma once

// Strongly typed share quantity (P02): non-negative int64 fixed point at six
// decimal places, supporting whole and fractional amounts. Fractional
// representation exists for future accounting and corporate actions; it does
// NOT authorize fractional-share trading. A Quantity is deliberately not
// constructible from, or comparable to, Money or Price.

#include <compare>
#include <concepts>
#include <cstdint>
#include <stdexcept>

#include "engine_core/domain/checked_arithmetic.hpp"

namespace agota {

class Quantity {
public:
    static constexpr int kScalePow10 = 6;  // six decimal places

    explicit Quantity(std::int64_t units) : units_(units) {
        if (units < 0) {
            throw std::domain_error("quantity cannot be negative");
        }
    }

    // Floating-point financial construction is rejected at compile time (the
    // constrained template keeps integer literals unambiguous).
    template <std::floating_point T>
    Quantity(T) = delete;

    [[nodiscard]] auto units() const -> std::int64_t { return units_; }
    [[nodiscard]] auto is_zero() const -> bool { return units_ == 0; }

    [[nodiscard]] auto add(const Quantity& rhs) const -> Quantity {
        return Quantity(checked_add(units_, rhs.units_));
    }

    // Checked subtraction that can never produce a negative quantity.
    [[nodiscard]] auto subtract(const Quantity& rhs) const -> Quantity {
        if (units_ < rhs.units_) {
            throw std::domain_error("quantity subtraction would go negative");
        }
        return Quantity(units_ - rhs.units_);
    }

    // Deterministic, locale-independent rendering: "2.000000".
    [[nodiscard]] auto to_string() const -> std::string;

    friend auto operator==(const Quantity&, const Quantity&) -> bool = default;
    friend auto operator<=>(const Quantity&, const Quantity&) -> std::strong_ordering = default;

private:
    std::int64_t units_;
};

}  // namespace agota
