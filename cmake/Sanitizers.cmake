# Sanitizer profiles (target-scoped via the engine_sanitizers interface library).
# AddressSanitizer and ThreadSanitizer are mutually exclusive; use separate build
# presets (see CMakePresets.json: "sanitize" vs "tsan").
#
# If a sanitizer is explicitly requested but unsupported, configuration FAILS rather
# than silently producing an uninstrumented build.
add_library(engine_sanitizers INTERFACE)

option(AGOTA_ENABLE_SANITIZER_ADDRESS "Enable AddressSanitizer" OFF)
option(AGOTA_ENABLE_SANITIZER_UNDEFINED "Enable UndefinedBehaviorSanitizer" OFF)
option(AGOTA_ENABLE_SANITIZER_THREAD "Enable ThreadSanitizer" OFF)

if(AGOTA_ENABLE_SANITIZER_ADDRESS AND AGOTA_ENABLE_SANITIZER_THREAD)
  message(FATAL_ERROR "AddressSanitizer and ThreadSanitizer are mutually exclusive; use separate build directories")
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  include(CheckCXXSourceCompiles)

  if(AGOTA_ENABLE_SANITIZER_ADDRESS)
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=address -fno-omit-frame-pointer -fno-common")
    check_cxx_source_compiles("int main(){return 0;}" AGOTA_ASAN_SUPPORTED)
    unset(CMAKE_REQUIRED_FLAGS)
    if(NOT AGOTA_ASAN_SUPPORTED)
      message(FATAL_ERROR
        "AddressSanitizer requested but not supported by ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
    endif()
    target_compile_options(engine_sanitizers INTERFACE
      -fsanitize=address -fno-omit-frame-pointer -fno-common)
    target_link_options(engine_sanitizers INTERFACE -fsanitize=address)
  endif()

  if(AGOTA_ENABLE_SANITIZER_UNDEFINED)
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer")
    check_cxx_source_compiles("int main(){return 0;}" AGOTA_UBSAN_SUPPORTED)
    unset(CMAKE_REQUIRED_FLAGS)
    if(NOT AGOTA_UBSAN_SUPPORTED)
      message(FATAL_ERROR
        "UndefinedBehaviorSanitizer requested but not supported by ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
    endif()
    # -fno-sanitize-recover=undefined makes UB abort so CTest failures are visible in CI.
    target_compile_options(engine_sanitizers INTERFACE
      -fsanitize=undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(engine_sanitizers INTERFACE -fsanitize=undefined)
  endif()

  if(AGOTA_ENABLE_SANITIZER_THREAD)
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=thread -fno-omit-frame-pointer")
    check_cxx_source_compiles("int main(){return 0;}" AGOTA_TSAN_SUPPORTED)
    unset(CMAKE_REQUIRED_FLAGS)
    if(NOT AGOTA_TSAN_SUPPORTED)
      message(FATAL_ERROR
        "ThreadSanitizer requested but not supported by ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
    endif()
    target_compile_options(engine_sanitizers INTERFACE
      -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(engine_sanitizers INTERFACE -fsanitize=thread)
  endif()
else()
  if(AGOTA_ENABLE_SANITIZER_ADDRESS OR AGOTA_ENABLE_SANITIZER_UNDEFINED OR AGOTA_ENABLE_SANITIZER_THREAD)
    message(FATAL_ERROR
      "Sanitizer requested but compiler '${CMAKE_CXX_COMPILER_ID}' is not supported by this module; refusing to configure an uninstrumented build")
  endif()
endif()
