#include "engine_core/version.hpp"

#include <gtest/gtest.h>

#include <string>

TEST(Version, ComponentsArePositive) {
  EXPECT_GE(agota::kVersionMajor, 0);
  EXPECT_GE(agota::kVersionMinor, 0);
  EXPECT_GE(agota::kVersionPatch, 0);
}

TEST(Version, StringIsDerivedFromComponents) {
  // The version string must stay in lock-step with the numeric components; all
  // values come from the generated header (root CMakeLists project VERSION).
  const std::string expected = std::to_string(agota::kVersionMajor) + "." +
                               std::to_string(agota::kVersionMinor) + "." +
                               std::to_string(agota::kVersionPatch);
  EXPECT_EQ(agota::version_string(), expected);
  EXPECT_EQ(agota::kVersionString, expected);
}
