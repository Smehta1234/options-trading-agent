#pragma once

// Validated opaque identifiers (P02). One template, tag-typed per domain role:
// Id<A> and Id<B> are unrelated types, so unrelated identifiers cannot be
// interchanged accidentally. Validation is structural only (non-empty, bounded
// length, printable ASCII); a ticker alone never uniquely identifies a global
// instrument — instrument resolution happens in the market-data layers. No
// generators, sequences or external dependencies: identifiers arrive from
// outside and are validated on entry.

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace agota {

namespace detail {

// Shared validation for opaque identifier-like text (identifiers, rate-source
// labels): non-empty, at most 64 printable ASCII characters (0x21-0x7E).
inline constexpr std::size_t kMaxOpaqueIdLength = 64;

[[nodiscard]] inline auto validate_opaque_id(std::string_view raw) -> std::string {
    if (raw.empty()) {
        throw std::invalid_argument("identifier must not be empty");
    }
    if (raw.size() > kMaxOpaqueIdLength) {
        throw std::invalid_argument("identifier exceeds 64 characters");
    }
    for (const char character : raw) {
        const auto byte = static_cast<unsigned char>(character);
        if (byte < 0x21 || byte > 0x7E) {
            throw std::invalid_argument("identifier contains a space or non-printable character");
        }
    }
    return std::string(raw);
}

}  // namespace detail

template <typename Tag>
class Id {
public:
    // The only construction path: every Id in existence has passed validation.
    [[nodiscard]] static auto parse(std::string_view raw) -> Id {
        return Id(detail::validate_opaque_id(raw));
    }

    // Copy-only by design: a moved-from identifier would carry an empty string
    // and break the validation invariant. Declaring the copy operations
    // suppresses implicit moves, so moves are copies and no moved-from state
    // exists.
    Id(const Id&) = default;
    auto operator=(const Id&) -> Id& = default;

    // Deterministic access to the exact validated text.
    [[nodiscard]] auto value() const -> const std::string& { return value_; }

    friend auto operator==(const Id&, const Id&) -> bool = default;
    friend auto operator<=>(const Id&, const Id&) -> std::strong_ordering = default;

private:
    explicit Id(std::string validated) : value_(std::move(validated)) {}

    std::string value_;
};

struct InstrumentIdTag;
struct OrderIdTag;
struct DecisionIdTag;
struct EventIdTag;
struct ProposalIdTag;
struct CorrelationIdTag;
struct FillIdTag;

using InstrumentId = Id<InstrumentIdTag>;
using OrderId = Id<OrderIdTag>;
using DecisionId = Id<DecisionIdTag>;
using EventId = Id<EventIdTag>;
using ProposalId = Id<ProposalIdTag>;
using CorrelationId = Id<CorrelationIdTag>;
using FillId = Id<FillIdTag>;

}  // namespace agota
