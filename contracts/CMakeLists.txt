# P03: shared C++/Python protobuf contracts.
#
# Layout:
#   proto/                 canonical .proto sources (single source of truth)
#   cpp/include, cpp/src   handwritten contract-boundary validation (first-party)
#   cpp/tools              cross-language round-trip tool (integration smoke)
#   cpp/tests              contract tests (GoogleTest)
#   python/agota_contracts handwritten Python validation (first-party)
#   testing/               independent golden-fixture generator + committed fixtures
#
# Generated code is never committed: C++ bindings are generated per build tree,
# Python bindings into a preset-independent path (build/generated-python) so
# pytest/mypy can consume them without a C++ build tree.

include(FetchContent)

# Pinned third-party dependency (official source; verify the tag before upgrading).
# The Python runtime pin in pyproject.toml (protobuf==7.37.1) and this protoc/runtime
# pin MUST stay on the same release line: generated code is validated against the
# runtime version at import time. See docs/DEVELOPMENT.md (Protobuf contracts).
FetchContent_Declare(
  protobuf
  GIT_REPOSITORY https://github.com/protocolbuffers/protobuf.git
  GIT_TAG v37.1
)
set(protobuf_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_CONFORMANCE OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(protobuf_BUILD_LIBUPB OFF CACHE BOOL "" FORCE)
set(protobuf_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(protobuf)

set(AGOTA_PROTO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/proto")
set(AGOTA_GEN_CPP_DIR "${CMAKE_BINARY_DIR}/generated/contracts/cpp")
# Preset-independent Python output path (under the git-ignored build/ directory).
set(AGOTA_GEN_PY_DIR "${CMAKE_SOURCE_DIR}/build/generated-python")

set(AGOTA_PROTO_FILES
  agota/contracts/v1/financial_types.proto
  agota/contracts/v1/telemetry.proto
  agota/contracts/v1/critical.proto
  agota/contracts/v1/events.proto
  agota/contracts/v1/envelope.proto
)

set(AGOTA_GEN_CPP_SRCS)
set(AGOTA_GEN_PY_OUTS)
foreach(_proto ${AGOTA_PROTO_FILES})
  string(REPLACE ".proto" ".pb.cc" _cc "${_proto}")
  string(REPLACE ".proto" ".pb.h" _h "${_proto}")
  string(REPLACE ".proto" "_pb2.py" _py "${_proto}")
  string(REPLACE ".proto" "_pb2.pyi" _pyi "${_proto}")
  list(APPEND AGOTA_GEN_CPP_SRCS "${AGOTA_GEN_CPP_DIR}/${_cc}")
  list(APPEND AGOTA_GEN_PY_OUTS "${AGOTA_GEN_PY_DIR}/${_py}" "${AGOTA_GEN_PY_DIR}/${_pyi}")
  add_custom_command(
    OUTPUT "${AGOTA_GEN_CPP_DIR}/${_cc}" "${AGOTA_GEN_CPP_DIR}/${_h}"
           "${AGOTA_GEN_PY_DIR}/${_py}" "${AGOTA_GEN_PY_DIR}/${_pyi}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${AGOTA_GEN_CPP_DIR}/agota/contracts/v1" "${AGOTA_GEN_PY_DIR}/agota/contracts/v1"
    COMMAND $<TARGET_FILE:protoc>
    ARGS
      "--proto_path=${AGOTA_PROTO_DIR}"
      "--cpp_out=${AGOTA_GEN_CPP_DIR}"
      "--python_out=${AGOTA_GEN_PY_DIR}"
      "--pyi_out=${AGOTA_GEN_PY_DIR}"
      "${_proto}"
    DEPENDS protoc "${AGOTA_PROTO_DIR}/${_proto}"
    COMMENT "Generating C++/Python bindings for ${_proto}"
    VERBATIM
  )
endforeach()

# Python package scaffolding so the generated namespace imports normally.
add_custom_target(agota_contracts_python_init
  COMMAND ${CMAKE_COMMAND} -E make_directory "${AGOTA_GEN_PY_DIR}/agota/contracts/v1"
  COMMAND ${CMAKE_COMMAND} -E touch "${AGOTA_GEN_PY_DIR}/agota/__init__.py"
  COMMAND ${CMAKE_COMMAND} -E touch "${AGOTA_GEN_PY_DIR}/agota/contracts/__init__.py"
  COMMAND ${CMAKE_COMMAND} -E touch "${AGOTA_GEN_PY_DIR}/agota/contracts/v1/__init__.py"
)
add_custom_target(agota_contracts_python
  DEPENDS ${AGOTA_GEN_PY_OUTS} agota_contracts_python_init
  COMMENT "Python contract bindings in ${AGOTA_GEN_PY_DIR}"
)

# Generated C++ bindings: third-party code, excluded from first-party warning
# policy; headers are marked SYSTEM so first-party TUs including them stay clean.
add_library(agota_contracts_generated STATIC ${AGOTA_GEN_CPP_SRCS})
target_include_directories(agota_contracts_generated SYSTEM PUBLIC "${AGOTA_GEN_CPP_DIR}")
target_link_libraries(agota_contracts_generated PUBLIC protobuf::libprotobuf)

# Handwritten contract-boundary validation (first-party warning/sanitizer policy).
add_library(agota_contracts STATIC cpp/src/validation.cpp)
target_compile_features(agota_contracts PUBLIC cxx_std_20)
target_include_directories(agota_contracts PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/cpp/include")
target_link_libraries(agota_contracts PUBLIC agota_contracts_generated)
target_link_libraries(agota_contracts PUBLIC engine_warnings engine_sanitizers)

# Cross-language round-trip tool used by the integration smoke suite.
add_executable(agota_contracts_xlang cpp/tools/xlang_tool.cpp)
target_compile_features(agota_contracts_xlang PRIVATE cxx_std_20)
target_link_libraries(agota_contracts_xlang PRIVATE agota_contracts)
target_link_libraries(agota_contracts_xlang PRIVATE engine_warnings engine_sanitizers)

if(AGOTA_BUILD_TESTS)
  add_executable(contracts_tests
    cpp/tests/test_golden_fixtures.cpp
    cpp/tests/test_envelope_rules.cpp
    cpp/tests/test_message_rules.cpp
  )
  target_compile_features(contracts_tests PRIVATE cxx_std_20)
  target_link_libraries(contracts_tests PRIVATE agota_contracts GTest::gtest_main)
  target_link_libraries(contracts_tests PRIVATE engine_warnings engine_sanitizers)
  target_compile_definitions(contracts_tests PRIVATE
    AGOTA_GOLDENS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/testing/goldens"
  )
  include(GoogleTest)
  gtest_discover_tests(contracts_tests)
endif()
