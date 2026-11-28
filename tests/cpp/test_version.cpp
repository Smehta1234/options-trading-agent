#include "engine_core/version.hpp"

#include <gtest/gtest.h>

#include <string>

TEST(Version, ReportsPinnedProjectVersion) {
  EXPECT_EQ(agota::kVersionMajor, 0);
  EXPECT_EQ(agota::kVersionMinor, 1);
  EXPECT_EQ(agota::kVersionPatch, 0);
  EXPECT_EQ(agota::version_string(), "0.1.0");
}

TEST(Version, VersionComponentsAreConsistent) {
  // version_string() must stay in lock-step with the numeric components.
  EXPECT_EQ(agota::version_string(),
            "0." + std::to_string(agota::kVersionMinor) + "." + std::to_string(agota::kVersionPatch));
}
