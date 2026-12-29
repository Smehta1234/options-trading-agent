// Shared helpers for the contract test suites (golden manifest access).
#ifndef AGOTA_CONTRACTS_TESTS_TEST_SUPPORT_HPP_
#define AGOTA_CONTRACTS_TESTS_TEST_SUPPORT_HPP_

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "agota/contracts/validation.hpp"

namespace agota::contracts::testing {

struct ManifestRow {
    std::string name;
    int delivery_class = 0;
    int payload_type = 0;
    bool expect_parse = true;
    bool expect_valid = true;
    std::string reject_rule;
};

[[nodiscard]] inline std::filesystem::path goldens_dir() {
    return std::filesystem::path(AGOTA_GOLDENS_DIR);
}

[[nodiscard]] inline std::vector<ManifestRow> read_manifest() {
    std::ifstream stream(goldens_dir() / "manifest.csv");
    std::vector<ManifestRow> rows;
    std::string line;
    std::getline(stream, line);  // header
    while (std::getline(stream, line)) {
        if (line.empty()) {
            continue;
        }
        ManifestRow row;
        const auto comma = [&line](std::size_t from) { return line.find(',', from); };
        std::size_t pos = 0;
        std::size_t next = comma(pos);
        row.name = line.substr(pos, next - pos);
        pos = next + 1;
        next = comma(pos);
        row.delivery_class = std::stoi(line.substr(pos, next - pos));
        pos = next + 1;
        next = comma(pos);
        row.payload_type = std::stoi(line.substr(pos, next - pos));
        pos = next + 1;
        next = comma(pos);
        row.expect_parse = line.substr(pos, next - pos) == "1";
        pos = next + 1;
        next = comma(pos);
        row.expect_valid = line.substr(pos, next - pos) == "1";
        pos = next + 1;
        row.reject_rule = line.substr(pos);
        rows.push_back(std::move(row));
    }
    return rows;
}

[[nodiscard]] inline std::string read_fixture(const std::string& name) {
    std::ifstream stream(goldens_dir() / (name + ".bin"), std::ios::binary | std::ios::ate);
    const auto size = stream.tellg();
    stream.seekg(0);
    std::string bytes;
    bytes.resize(static_cast<std::size_t>(size));
    stream.read(bytes.data(), size);
    return bytes;
}

// Returns true when a rule with this exact id was reported.
[[nodiscard]] inline bool has_rule(const ValidationResult& result, std::string_view rule) {
    for (const ValidationIssue& issue : result.issues()) {
        if (issue.rule == rule) {
            return true;
        }
    }
    return false;
}

}  // namespace agota::contracts::testing

#endif  // AGOTA_CONTRACTS_TESTS_TEST_SUPPORT_HPP_
