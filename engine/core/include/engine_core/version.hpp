#pragma once

#include <string_view>

namespace agota {

inline constexpr int kVersionMajor = 0;
inline constexpr int kVersionMinor = 1;
inline constexpr int kVersionPatch = 0;

std::string_view version_string();

}  // namespace agota
