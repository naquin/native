cmake_minimum_required(VERSION 3.16)

project(native
  VERSION 0.1.0
  DESCRIPTION "Header-only C++11 libraries (strings, JSON, hash, UTF)"
  LANGUAGES CXX
)

# -----------------------------------------------------------------------------
# Options
# -----------------------------------------------------------------------------

# Build tests by default only when this is the top-level project.
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
  set(_NATIVE_BUILD_TESTS_DEFAULT ON)
else()
  set(_NATIVE_BUILD_TESTS_DEFAULT OFF)
endif()

option(NATIVE_BUILD_TESTS "Build unit tests" ${_NATIVE_BUILD_TESTS_DEFAULT})
option(NATIVE_BUILD_BENCHMARKS "Build benchmarks (not yet integrated)" OFF)

# -----------------------------------------------------------------------------
# Header-only library
# -----------------------------------------------------------------------------

add_library(native INTERFACE)
add_library(native::native ALIAS native)

target_include_directories(native INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# Keep C++11 as the library baseline for this PR.
target_compile_features(native INTERFACE cxx_std_11)

# -----------------------------------------------------------------------------
# Unit tests (GoogleTest via FetchContent)
# -----------------------------------------------------------------------------

if(NATIVE_BUILD_TESTS)
  enable_testing()
  include(FetchContent)

  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  FetchContent_MakeAvailable(googletest)

  set(NATIVE_TEST_SOURCES
    test/main.cpp
    test/hash_test.cpp
    test/json_any_test.cpp
    test/json_parser_test.cpp
    test/json_writer_test.cpp
    test/slice_test.cpp
    test/string_builder_test.cpp
    test/string_test.cpp
  )

  add_executable(native_tests ${NATIVE_TEST_SOURCES})
  target_include_directories(native_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/test
  )
  target_link_libraries(native_tests PRIVATE
    native::native
    GTest::gtest
  )

  # GoogleTest 1.15 requires C++14 to compile against its headers; the library
  # itself remains C++11 via native::native.
  target_compile_features(native_tests PRIVATE cxx_std_14)

  include(GoogleTest)
  gtest_discover_tests(native_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    DISCOVERY_TIMEOUT 60
  )
endif()

# -----------------------------------------------------------------------------
# Benchmarks (placeholder — migration to Google Benchmark is a later PR)
# -----------------------------------------------------------------------------

if(NATIVE_BUILD_BENCHMARKS)
  message(STATUS
    "NATIVE_BUILD_BENCHMARKS is ON, but benchmarks are not yet wired into "
    "CMake (still use Boost.Timer). Migration is planned for a later PR."
  )
endif()
