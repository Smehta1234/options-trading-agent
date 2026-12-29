#pragma once

// UTC Unix-epoch instant at nanosecond precision (P02). A pure value type:
// no system-clock reads, no timezone logic, no scheduling — real and
// simulated clocks belong to P04. Precision is preserved exactly (int64
// nanoseconds cover roughly +/-292 years around 1970).

#include <compare>
#include <concepts>
#include <cstdint>

#include "engine_core/domain/checked_arithmetic.hpp"

namespace agota {

class Timestamp {
public:
    // Signed integer nanoseconds; unsigned, bool, floating-point and 128-bit
    // arguments are rejected at compile time (FinancialInteger).
    template <FinancialInteger T>
    explicit constexpr Timestamp(T epoch_nanoseconds) : epoch_nanoseconds_(epoch_nanoseconds) {}

    // Floating-point construction is rejected at compile time (the constrained
    // template keeps integer literals unambiguous).
    template <std::floating_point T>
    Timestamp(T) = delete;

    [[nodiscard]] auto epoch_nanoseconds() const -> std::int64_t { return epoch_nanoseconds_; }

    friend auto operator==(const Timestamp&, const Timestamp&) -> bool = default;
    friend auto operator<=>(const Timestamp&, const Timestamp&) -> std::strong_ordering = default;

private:
    std::int64_t epoch_nanoseconds_;
};

}  // namespace agota
