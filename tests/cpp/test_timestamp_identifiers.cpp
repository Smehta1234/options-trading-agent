// Tests for Timestamp and the tag-typed opaque identifiers.

#include "engine_core/domain/identifiers.hpp"
#include "engine_core/domain/timestamp.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

using agota::CorrelationId;
using agota::DecisionId;
using agota::EventId;
using agota::FillId;
using agota::InstrumentId;
using agota::OrderId;
using agota::ProposalId;
using agota::Timestamp;

constexpr std::int64_t kMaxNs = std::numeric_limits<std::int64_t>::max();

}  // namespace

TEST(Timestamp, ValueSemantics) {
    constexpr Timestamp t(1700000000000000000LL);
    EXPECT_EQ(t.epoch_nanoseconds(), 1700000000000000000LL);
    constexpr Timestamp same(1700000000000000000LL);
    constexpr Timestamp later(1700000000000000001LL);
    EXPECT_EQ(t, same);
    EXPECT_NE(t, later);
    EXPECT_TRUE(t < later);
    EXPECT_TRUE(later > t);
    EXPECT_TRUE(t <= same);
    // Negative epochs (pre-1970) and extremes are stored exactly.
    EXPECT_EQ(Timestamp(-1).epoch_nanoseconds(), -1);
    EXPECT_EQ(Timestamp(kMaxNs).epoch_nanoseconds(), kMaxNs);
}

TEST(Timestamp, CompileTimeGuards) {
    static_assert(!std::is_convertible_v<std::int64_t, Timestamp>);
    static_assert(std::is_trivially_copyable_v<Timestamp>);
    SUCCEED();
}

TEST(Identifiers, AllSevenTypesParseAndPreserveValue) {
    EXPECT_EQ(InstrumentId::parse("NSE:RELIANCE").value(), "NSE:RELIANCE");
    EXPECT_EQ(OrderId::parse("ORD-123456").value(), "ORD-123456");
    EXPECT_EQ(DecisionId::parse("D-1").value(), "D-1");
    EXPECT_EQ(EventId::parse("E-1").value(), "E-1");
    EXPECT_EQ(ProposalId::parse("P-1").value(), "P-1");
    EXPECT_EQ(CorrelationId::parse("C-abc-123").value(), "C-abc-123");
    EXPECT_EQ(FillId::parse("F-1").value(), "F-1");
    // Punctuation and most printable ASCII are valid opaque content.
    EXPECT_EQ(OrderId::parse("a!#$%^&*()[]{};,<>/|~`'\"").value(), "a!#$%^&*()[]{};,<>/|~`'\"");
}

TEST(Identifiers, ValidationRejectsInvalidRepresentations) {
    EXPECT_THROW(static_cast<void>(OrderId::parse("")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(OrderId::parse("has space")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(OrderId::parse("leading space")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(OrderId::parse("trailing ")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(OrderId::parse("line\nbreak")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(OrderId::parse("tab\tstop")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(OrderId::parse(std::string(1, static_cast<char>(0x80)))),
                 std::invalid_argument);
    // Boundary: exactly 64 printable characters are accepted, 65 are not.
    const std::string max_length(64, 'x');
    EXPECT_EQ(OrderId::parse(max_length).value(), max_length);
    EXPECT_THROW(static_cast<void>(OrderId::parse(max_length + "y")), std::invalid_argument);
}

TEST(Identifiers, EqualityOrderingAndDeterminism) {
    const OrderId a = OrderId::parse("ORD-1");
    const OrderId b = OrderId::parse("ORD-1");
    const OrderId c = OrderId::parse("ORD-2");
    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
    EXPECT_TRUE(a < c);
    EXPECT_TRUE(c > a);
    // Parsing is deterministic: same input, same identifier.
    EXPECT_EQ(OrderId::parse("ORD-1"), a);
}

TEST(Identifiers, DistinctTypesAreNotInterchangeable) {
    static_assert(!std::is_same_v<InstrumentId, OrderId>);
    static_assert(!std::is_same_v<OrderId, FillId>);
    static_assert(!std::is_convertible_v<OrderId, InstrumentId>);
    static_assert(!std::is_convertible_v<InstrumentId, OrderId>);
    static_assert(!std::is_constructible_v<InstrumentId, OrderId>);
    static_assert(!std::is_constructible_v<FillId, DecisionId>);
    SUCCEED();
}
