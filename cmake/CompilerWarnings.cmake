# First-party compiler warning policy (target-scoped; never applied to third-party
# dependencies, which are built with their own settings).
add_library(engine_warnings INTERFACE)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  set(AGOTA_WARNING_FLAGS
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wsign-conversion
    -Wshadow
    -Wnon-virtual-dtor
    -Wold-style-cast
    -Wcast-align
    -Woverloaded-virtual
    -Wdouble-promotion
    -Wformat=2
  )
  if(AGOTA_WARNINGS_AS_ERRORS)
    list(APPEND AGOTA_WARNING_FLAGS -Werror)
  endif()
  target_compile_options(engine_warnings INTERFACE ${AGOTA_WARNING_FLAGS})
elseif(MSVC)
  set(AGOTA_WARNING_FLAGS /W4 /permissive-)
  if(AGOTA_WARNINGS_AS_ERRORS)
    list(APPEND AGOTA_WARNING_FLAGS /WX)
  endif()
  target_compile_options(engine_warnings INTERFACE ${AGOTA_WARNING_FLAGS})
else()
  message(WARNING "Unsupported compiler '${CMAKE_CXX_COMPILER_ID}': warning policy not applied")
endif()
