// Cross-language round-trip tool (P03 integration smoke).
//
// Subcommands (used by tests/py/test_cross_language.py):
//   roundtrip <in-dir> <out-dir>
//     Parses every *.bin in <in-dir>, validates each envelope, re-serializes it
//     byte-for-byte into <out-dir>, then additionally writes four C++-authored
//     envelopes (tick, checkpoint, proposal, conversion record) so Python must
//     parse data constructed natively on the C++ side. Any parse or validation
//     failure exits non-zero without writing output.
//   expect-reject <file> <rule>
//     Parses <file>, requires validation to fail, requires the given rule to be
//     reported. Exit 0 exactly when both hold.
//
// Exit codes: 0 success; 1 expectation/usage failure; 2 parse failure;
// 3 validation failure.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "agota/contracts/validation.hpp"

namespace {

namespace v1 = ::agota::contracts::v1;
namespace fs = std::filesystem;

bool read_bytes(const fs::path& path, std::string* out) {
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if (!stream) {
        return false;
    }
    const auto size = stream.tellg();
    stream.seekg(0);
    out->resize(static_cast<std::size_t>(size));
    stream.read(out->data(), size);
    return true;
}

bool write_bytes(const fs::path& path, const std::string& bytes) {
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        return false;
    }
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(stream);
}

std::string first_rule(const agota::contracts::ValidationResult& result) {
    return result.issues().empty() ? std::string() : result.issues().front().rule;
}

// C++-authored fixtures for the reverse direction (C++ serializes -> Python
// parses). Values mirror the committed goldens' semantics.
std::vector<std::pair<std::string, v1::Envelope>> authored_envelopes() {
    std::vector<std::pair<std::string, v1::Envelope>> out;

    v1::Envelope tick;
    tick.set_schema_version(1);
    tick.set_message_id("cpp-authored-tick");
    tick.set_delivery_class(v1::DELIVERY_CLASS_TELEMETRY);
    tick.set_payload_type(v1::PAYLOAD_TYPE_MARKET_TICK);
    tick.mutable_emitted_at()->set_epoch_nanoseconds(1798121730000000000);
    tick.set_sequence(77);
    v1::MarketTick& market_tick = *tick.mutable_market_tick();
    market_tick.mutable_instrument()->set_value("MSFT");
    market_tick.mutable_venue()->set_market(v1::MARKET_US);
    market_tick.mutable_venue()->set_exchange(v1::EXCHANGE_NASDAQ);
    market_tick.mutable_price()->set_currency(v1::CURRENCY_CODE_USD);
    market_tick.mutable_price()->set_units(512750000);  // $512.750000
    market_tick.mutable_last_quantity()->set_units(250000000);
    market_tick.mutable_event_time()->set_epoch_nanoseconds(1798121730000000000);
    out.emplace_back("cpp_authored_tick", tick);

    v1::Envelope checkpoint;
    checkpoint.set_schema_version(1);
    checkpoint.set_message_id("cpp-authored-checkpoint");
    checkpoint.set_delivery_class(v1::DELIVERY_CLASS_DURABLE);
    checkpoint.set_payload_type(v1::PAYLOAD_TYPE_EQUITY_CHECKPOINT);
    checkpoint.mutable_emitted_at()->set_epoch_nanoseconds(1798177200000000000);
    checkpoint.set_sequence(1014);
    v1::EquityCheckpoint& equity = *checkpoint.mutable_equity_checkpoint();
    equity.mutable_checkpoint_id()->set_value("ckpt-cpp-authored");
    equity.set_level(v1::CHECKPOINT_LEVEL_GLOBAL_DAILY);
    equity.mutable_as_of()->set_epoch_nanoseconds(1798177200000000000);
    equity.mutable_equity()->set_currency(v1::CURRENCY_CODE_INR);
    equity.mutable_equity()->set_minor_units(100279500);
    equity.mutable_corrections()->set_currency(v1::CURRENCY_CODE_INR);
    equity.mutable_corrections()->set_minor_units(12000);
    equity.mutable_previous_equity()->set_currency(v1::CURRENCY_CODE_INR);
    equity.mutable_previous_equity()->set_minor_units(100030000);
    equity.set_reward_config_hash("rewardconfig-v3-ff00aa");
    out.emplace_back("cpp_authored_checkpoint", checkpoint);

    v1::Envelope proposal;
    proposal.set_schema_version(1);
    proposal.set_message_id("cpp-authored-proposal");
    proposal.set_delivery_class(v1::DELIVERY_CLASS_CRITICAL);
    proposal.set_payload_type(v1::PAYLOAD_TYPE_TRADE_PROPOSAL);
    proposal.mutable_emitted_at()->set_epoch_nanoseconds(1798169400000000000);
    proposal.set_sequence(1);
    proposal.mutable_correlation_id()->set_value("corr-cpp-authored");
    proposal.mutable_expires_at()->set_epoch_nanoseconds(1798169400000000000 + 300000000000LL);
    v1::TradeProposal& trade = *proposal.mutable_trade_proposal();
    trade.mutable_proposal_id()->set_value("prop-cpp-authored");
    trade.mutable_decision_id()->set_value("dec-cpp-authored");
    trade.set_originating_agent("india-agent");
    trade.mutable_venue()->set_market(v1::MARKET_INDIA);
    trade.mutable_venue()->set_exchange(v1::EXCHANGE_NSE);
    trade.mutable_instrument()->set_value("TCS");
    trade.set_action(v1::ORDER_ACTION_SELL);
    trade.mutable_quantity()->set_units(25000000);
    trade.mutable_proposed_price()->set_currency(v1::CURRENCY_CODE_INR);
    trade.mutable_proposed_price()->set_units(3500250000);
    trade.mutable_decision_time()->set_epoch_nanoseconds(1798169400000000000);
    trade.mutable_expires_at()->set_epoch_nanoseconds(1798169400000000000 + 60000000000LL);
    trade.set_estimated_risk_bps(180);
    trade.set_confidence_micro(640000);
    out.emplace_back("cpp_authored_proposal", proposal);

    v1::Envelope conversion;
    conversion.set_schema_version(1);
    conversion.set_message_id("cpp-authored-conversion");
    conversion.set_delivery_class(v1::DELIVERY_CLASS_DURABLE);
    conversion.set_payload_type(v1::PAYLOAD_TYPE_CURRENCY_CONVERSION_EVENT);
    conversion.mutable_emitted_at()->set_epoch_nanoseconds(1798177200000000000);
    conversion.set_sequence(1025);
    v1::CurrencyConversionRecord& record =
        *conversion.mutable_currency_conversion_event()->mutable_record();
    record.mutable_source_amount()->set_currency(v1::CURRENCY_CODE_USD);
    record.mutable_source_amount()->set_minor_units(10001000);
    record.mutable_converted_amount()->set_currency(v1::CURRENCY_CODE_INR);
    record.mutable_converted_amount()->set_minor_units(831333);
    record.mutable_rate()->set_source(v1::CURRENCY_CODE_USD);
    record.mutable_rate()->set_target(v1::CURRENCY_CODE_INR);
    record.mutable_rate()->set_numerator(665);
    record.mutable_rate()->set_denominator(8);
    record.set_rounding_mode(v1::ROUNDING_MODE_NEAREST_TIES_EVEN);
    record.set_rate_source("pinned-daily-usdinr");
    record.mutable_rate_timestamp()->set_epoch_nanoseconds(1798177200000000000);
    record.mutable_available_from()->set_epoch_nanoseconds(1798177200000000000 + 1000000000);
    out.emplace_back("cpp_authored_conversion", conversion);

    return out;
}

int run_roundtrip(const fs::path& in_dir, const fs::path& out_dir) {
    if (!fs::is_directory(in_dir)) {
        std::cerr << "input directory does not exist: " << in_dir << "\n";
        return 1;
    }
    std::error_code ec;
    fs::create_directories(out_dir, ec);
    if (ec) {
        std::cerr << "cannot create output directory: " << out_dir << "\n";
        return 1;
    }

    std::vector<fs::path> inputs;
    for (const fs::directory_entry& entry : fs::directory_iterator(in_dir)) {
        if (entry.path().extension() == ".bin") {
            inputs.push_back(entry.path());
        }
    }
    if (inputs.empty()) {
        std::cerr << "no .bin fixtures found in " << in_dir << "\n";
        return 1;
    }

    for (const fs::path& path : inputs) {
        std::string bytes;
        if (!read_bytes(path, &bytes)) {
            std::cerr << "cannot read " << path << "\n";
            return 1;
        }
        v1::Envelope envelope;
        if (!envelope.ParseFromString(bytes)) {
            std::cerr << "parse failed: " << path.filename().string() << "\n";
            return 2;
        }
        const agota::contracts::ValidationResult result =
            agota::contracts::validate_envelope(envelope);
        if (!result.ok()) {
            std::cerr << "validation failed for " << path.filename().string()
                      << " (rule: " << first_rule(result) << ")\n";
            return 3;
        }
        std::string reserialized;
        if (!envelope.SerializeToString(&reserialized)) {
            std::cerr << "serialization failed: " << path.filename().string() << "\n";
            return 1;
        }
        if (!write_bytes(out_dir / path.filename(), reserialized)) {
            std::cerr << "cannot write " << (out_dir / path.filename()) << "\n";
            return 1;
        }
    }

    for (const auto& [name, envelope] : authored_envelopes()) {
        const agota::contracts::ValidationResult result =
            agota::contracts::validate_envelope(envelope);
        if (!result.ok()) {
            std::cerr << "authored envelope invalid: " << name << " (rule: " << first_rule(result)
                      << ")\n";
            return 3;
        }
        std::string bytes;
        if (!envelope.SerializeToString(&bytes)) {
            std::cerr << "serialization failed: " << name << "\n";
            return 1;
        }
        if (!write_bytes(out_dir / (name + ".bin"), bytes)) {
            std::cerr << "cannot write authored envelope " << name << "\n";
            return 1;
        }
    }

    std::cout << "roundtrip ok: " << inputs.size() << " parsed+validated, "
              << authored_envelopes().size() << " authored\n";
    return 0;
}

int run_expect_reject(const fs::path& file, const std::string& rule) {
    std::string bytes;
    if (!read_bytes(file, &bytes)) {
        std::cerr << "cannot read " << file << "\n";
        return 1;
    }
    v1::Envelope envelope;
    if (!envelope.ParseFromString(bytes)) {
        std::cerr << "unexpected parse failure for " << file << "\n";
        return 2;
    }
    const agota::contracts::ValidationResult result = agota::contracts::validate_envelope(envelope);
    if (result.ok()) {
        std::cerr << "expected rejection but validation passed: " << file << "\n";
        return 1;
    }
    for (const agota::contracts::ValidationIssue& issue : result.issues()) {
        if (issue.rule == rule) {
            std::cout << "rejected as expected: " << file << " (" << rule << ")\n";
            return 0;
        }
    }
    std::cerr << "rejection rule mismatch: expected " << rule << ", got " << first_rule(result)
              << "\n";
    return 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: agota_contracts_xlang roundtrip <in-dir> <out-dir>\n"
                  << "       agota_contracts_xlang expect-reject <file> <rule>\n";
        return 1;
    }
    const std::string command = argv[1];
    if (command == "roundtrip" && argc == 4) {
        return run_roundtrip(argv[2], argv[3]);
    }
    if (command == "expect-reject" && argc == 4) {
        return run_expect_reject(argv[2], argv[3]);
    }
    std::cerr << "unknown arguments\n";
    return 1;
}
