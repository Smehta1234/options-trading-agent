# Sanitizer profiles (target-scoped via the engine_sanitizers interface library).
# AddressSanitizer and ThreadSanitizer are mutually exclusive; use separate build
# presets (see CMakePresets.json: "sanitize" vs "tsan").
add_library(engine_sanitizers INTERFACE)

option(AGOTA_ENABLE_SANITIZER_ADDRESS "Enable AddressSanitizer" OFF)
option(AGOTA_ENABLE_SANITIZER_UNDEFINED "Enable UndefinedBehaviorSanitizer" OFF)
option(AGOTA_ENABLE_SANITIZER_THREAD "Enable ThreadSanitizer" OFF)

if(AGOTA_ENABLE_SANITIZER_ADDRESS AND AGOTA_ENABLE_SANITIZER_THREAD)
  message(FATAL_ERROR "AddressSanitizer and ThreadSanitizer are mutually exclusive; use separate build directories")
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  if(AGOTA_ENABLE_SANITIZER_ADDRESS)
    target_compile_options(engine_sanitizers INTERFACE
      -fsanitize=address -fno-omit-frame-pointer -fno-common)
    target_link_options(engine_sanitizers INTERFACE -fsanitize=address)
  endif()
  if(AGOTA_ENABLE_SANITIZER_UNDEFINED)
    # -fno-sanitize-recover=undefined makes UB abort so CTest failures are visible in CI.
    target_compile_options(engine_sanitizers INTERFACE
      -fsanitize=undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(engine_sanitizers INTERFACE -fsanitize=undefined)
  endif()
  if(AGOTA_ENABLE_SANITIZER_THREAD)
    target_compile_options(engine_sanitizers INTERFACE
      -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(engine_sanitizers INTERFACE -fsanitize=thread)
  endif()
else()
  if(AGOTA_ENABLE_SANITIZER_ADDRESS OR AGOTA_ENABLE_SANITIZER_UNDEFINED OR AGOTA_ENABLE_SANITIZER_THREAD)
    message(WARNING "Sanitizers configured but compiler '${CMAKE_CXX_COMPILER_ID}' is not supported by this module")
  endif()
endif()
