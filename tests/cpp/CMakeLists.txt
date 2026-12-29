# Unit tests (GoogleTest) + integration-style smoke tests (CTest).
add_executable(engine_core_tests
  test_version.cpp
  test_checked_arithmetic.cpp
  test_money.cpp
  test_price_quantity.cpp
  test_conversion.cpp
  test_timestamp_identifiers.cpp
)
target_compile_features(engine_core_tests PRIVATE cxx_std_20)
target_link_libraries(engine_core_tests PRIVATE engine_core GTest::gtest_main)
target_link_libraries(engine_core_tests PRIVATE engine_warnings engine_sanitizers)

include(GoogleTest)
gtest_discover_tests(engine_core_tests)

# Integration smoke test: the application executable runs and exits successfully.
add_test(NAME engine_app_smoke COMMAND engine_app)
