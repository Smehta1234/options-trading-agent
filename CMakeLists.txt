cmake_minimum_required(VERSION 3.25)

project(agota
  VERSION 0.1.0
  DESCRIPTION "Autonomous options trading agent - C++ engine"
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

option(AGOTA_BUILD_TESTS "Build tests" ON)
option(AGOTA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors for first-party targets" ON)

if(AGOTA_BUILD_TESTS)
  include(FetchContent)
  # Pinned third-party dependency (verify tags before upgrading).
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
  )
  # Do not impose first-party warning policies on third-party dependencies.
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
  enable_testing()
endif()

add_subdirectory(engine)

if(AGOTA_BUILD_TESTS)
  add_subdirectory(tests/cpp)
endif()
