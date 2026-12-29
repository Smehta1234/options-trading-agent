cmake_minimum_required(VERSION 3.25)

project(agota
  VERSION 0.1.0
  DESCRIPTION "Autonomous global stock trading agent - C++ engine"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Sanitizers)
# FetchContent is shared: googletest (below, when tests are on) and protobuf
# (contracts/, always).
include(FetchContent)

# Single version source: project(VERSION) generates the C++ version header.
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/engine/core/include/engine_core/version.hpp.in"
  "${CMAKE_BINARY_DIR}/generated/engine_core/version.hpp"
  @ONLY
)

option(AGOTA_BUILD_TESTS "Build tests" ON)
option(AGOTA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors for first-party targets" ON)

if(AGOTA_BUILD_TESTS)
  # Pinned third-party dependency (verify tags before upgrading).
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    # Immutable commit for release v1.17.0 (verified via git ls-remote).
    GIT_TAG 52eb8108c5bdec04579160ae17225d66034bd723
  )
  # Do not impose first-party warning policies on third-party dependencies.
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
  enable_testing()
endif()

add_subdirectory(engine)
add_subdirectory(contracts)

if(AGOTA_BUILD_TESTS)
  add_subdirectory(tests/cpp)
endif()
