# C++ engine targets (first-party policy applied here, never to third-party code).
add_library(engine_core STATIC
  core/src/version.cpp
  core/src/domain/currency.cpp
  core/src/domain/money.cpp
  core/src/domain/price.cpp
  core/src/domain/conversion.cpp
)
target_compile_features(engine_core PUBLIC cxx_std_20)
target_include_directories(engine_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/core/include
  ${CMAKE_BINARY_DIR}/generated
)
target_link_libraries(engine_core PUBLIC engine_warnings engine_sanitizers)

add_executable(engine_app
  app/main.cpp
)
target_compile_features(engine_app PRIVATE cxx_std_20)
target_link_libraries(engine_app PRIVATE engine_core)
target_link_libraries(engine_app PRIVATE engine_warnings engine_sanitizers)
