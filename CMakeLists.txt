cmake_minimum_required(VERSION 3.16)

project(native
  VERSION 0.3.0
  DESCRIPTION "Header-only C++17 libraries (strings, JSON, hash, UTF)"
  LANGUAGES CXX
)

include(GNUInstallDirs)

# -----------------------------------------------------------------------------
# Options
# -----------------------------------------------------------------------------

# Defaults that only apply when this is the top-level project (CMake < 3.21
# does not define PROJECT_IS_TOP_LEVEL).
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
  set(_NATIVE_BUILD_TESTS_DEFAULT ON)
  set(_NATIVE_INSTALL_DEFAULT ON)
else()
  set(_NATIVE_BUILD_TESTS_DEFAULT OFF)
  set(_NATIVE_INSTALL_DEFAULT OFF)
endif()

option(NATIVE_BUILD_TESTS "Build unit tests" ${_NATIVE_BUILD_TESTS_DEFAULT})
# Benchmarks stay opt-in so normal test builds stay fast; CI enables them
# explicitly (see the benchmarks job / -DNATIVE_BUILD_BENCHMARKS=ON).
option(NATIVE_BUILD_BENCHMARKS "Build microbenchmarks (Google Benchmark)" OFF)
option(NATIVE_BENCHMARK_JSON11
  "Enable optional json11 comparison benchmarks" OFF)
option(NATIVE_BENCHMARK_RAPIDJSON
  "Enable optional RapidJSON comparison benchmarks" OFF)
option(NATIVE_CHECK_HEADERS
  "Build standalone compile checks for public headers" OFF)
option(NATIVE_WERROR
  "Treat warnings as errors for first-party compiled targets" OFF)
option(NATIVE_INSTALL "Generate install/export package targets"
  ${_NATIVE_INSTALL_DEFAULT})

# -----------------------------------------------------------------------------
# Header-only library
# -----------------------------------------------------------------------------

add_library(native INTERFACE)
add_library(native::native ALIAS native)

target_include_directories(native INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# C++17 is the library baseline (modernization Step 6).
target_compile_features(native INTERFACE cxx_std_17)

# Strict warnings for first-party compiled targets only (tests, header checks,
# benchmarks). Never attach these to the INTERFACE native::native target so
# consumers and fetched third-party deps are unaffected.
function(native_enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
    if(NATIVE_WERROR)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra)
    if(NATIVE_WERROR)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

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
    test/concurrency_test.cpp
    test/cxx20_features_test.cpp
    test/filesystem_test.cpp
    test/hash_test.cpp
    test/json_any_test.cpp
    test/json_parser_test.cpp
    test/json_writer_test.cpp
    test/slice_test.cpp
    test/string_builder_test.cpp
    test/string_ops_test.cpp
    test/string_test.cpp
    test/string_view_test.cpp
    test/utf_case_ranges_test.cpp
  )

  find_package(Threads REQUIRED)

  add_executable(native_tests ${NATIVE_TEST_SOURCES})
  target_include_directories(native_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/test
  )
  target_link_libraries(native_tests PRIVATE
    native::native
    GTest::gtest
    Threads::Threads
  )

  # Inherit C++17 from native::native; keep an explicit feature for clarity.
  target_compile_features(native_tests PRIVATE cxx_std_17)
  native_enable_warnings(native_tests)

  include(GoogleTest)
  gtest_discover_tests(native_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    DISCOVERY_TIMEOUT 60
  )
endif()

# -----------------------------------------------------------------------------
# Standalone public-header compile checks
# -----------------------------------------------------------------------------

if(NATIVE_CHECK_HEADERS)
  set(_native_public_headers
    include/native/config.h
    include/native/hash.h
    include/native/istring.h
    include/native/json.h
    include/native/string_base.h
    include/native/string_builder.h
    include/native/string_common.h
    include/native/string_conversion.h
    include/native/string_operators.h
    include/native/string_slice.h
    include/native/utf.h
    include/native/json/any.h
    include/native/json/conversion.h
    include/native/json/exceptions.h
    include/native/json/handler.h
    include/native/json/input_streams.h
    include/native/json/parser.h
    include/native/json/types.h
    include/native/json/writer.h
  )

  set(_native_header_check_dir "${CMAKE_CURRENT_BINARY_DIR}/header-checks")
  file(MAKE_DIRECTORY "${_native_header_check_dir}")

  set(_native_header_check_targets)
  foreach(_header IN LISTS _native_public_headers)
    get_filename_component(_name "${_header}" NAME_WE)
    get_filename_component(_dir "${_header}" DIRECTORY)
    string(REPLACE "include/" "" _include_path "${_header}")
    string(REPLACE "/" "_" _target_suffix "${_include_path}")
    string(REPLACE "." "_" _target_suffix "${_target_suffix}")

    set(_src "${_native_header_check_dir}/check_${_target_suffix}.cpp")
    file(WRITE "${_src}" "#include \"${_include_path}\"\n")

    add_library(native_header_${_target_suffix} OBJECT "${_src}")
    target_link_libraries(native_header_${_target_suffix} PRIVATE native::native)
    target_compile_features(native_header_${_target_suffix} PRIVATE cxx_std_17)
    native_enable_warnings(native_header_${_target_suffix})
    list(APPEND _native_header_check_targets native_header_${_target_suffix})
  endforeach()

  add_custom_target(native_header_checks DEPENDS ${_native_header_check_targets})
endif()

# -----------------------------------------------------------------------------
# Benchmarks (Google Benchmark via FetchContent)
# -----------------------------------------------------------------------------

if(NATIVE_BUILD_BENCHMARKS)
  include(FetchContent)

  set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

  FetchContent_Declare(
    googlebenchmark
    URL https://github.com/google/benchmark/archive/refs/tags/v1.9.1.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  FetchContent_MakeAvailable(googlebenchmark)

  set(NATIVE_BENCHMARK_SOURCES
    benchmarks/string_benchmarks.cpp
    benchmarks/string_builder_benchmarks.cpp
    benchmarks/json_any_benchmark.cpp
    benchmarks/json_parser_benchmark.cpp
  )

  find_package(Threads REQUIRED)

  add_executable(native_benchmarks ${NATIVE_BENCHMARK_SOURCES})
  target_include_directories(native_benchmarks PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/benchmarks
  )
  target_link_libraries(native_benchmarks PRIVATE
    native::native
    benchmark::benchmark
    benchmark::benchmark_main
    Threads::Threads
  )

  # Inherit C++17 from native::native; keep an explicit feature for clarity.
  target_compile_features(native_benchmarks PRIVATE cxx_std_17)
  native_enable_warnings(native_benchmarks)

  # Absolute path so sample.json is found regardless of cwd.
  target_compile_definitions(native_benchmarks PRIVATE
    "NATIVE_BENCHMARK_SAMPLE_JSON=\"${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/sample.json\""
  )

  if(NATIVE_BENCHMARK_JSON11)
    target_compile_definitions(native_benchmarks PRIVATE JSON11)
    if(NATIVE_JSON11_INCLUDE_DIR)
      target_include_directories(native_benchmarks PRIVATE
        ${NATIVE_JSON11_INCLUDE_DIR})
    endif()
  endif()

  if(NATIVE_BENCHMARK_RAPIDJSON)
    target_compile_definitions(native_benchmarks PRIVATE RAPID_JSON)
    if(NATIVE_RAPIDJSON_INCLUDE_DIR)
      target_include_directories(native_benchmarks PRIVATE
        ${NATIVE_RAPIDJSON_INCLUDE_DIR})
    endif()
  endif()
endif()

# -----------------------------------------------------------------------------
# Install / find_package packaging (header-only)
# -----------------------------------------------------------------------------

if(NATIVE_INSTALL)
  include(CMakePackageConfigHelpers)

  install(TARGETS native
    EXPORT nativeTargets
  )

  install(DIRECTORY include/native
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  )

  set(_NATIVE_CMAKE_INSTALL_DIR
    ${CMAKE_INSTALL_LIBDIR}/cmake/native)

  install(EXPORT nativeTargets
    FILE nativeTargets.cmake
    NAMESPACE native::
    DESTINATION ${_NATIVE_CMAKE_INSTALL_DIR}
  )

  configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/nativeConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/nativeConfig.cmake
    INSTALL_DESTINATION ${_NATIVE_CMAKE_INSTALL_DIR}
  )

  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/nativeConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
  )

  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/nativeConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/nativeConfigVersion.cmake
    DESTINATION ${_NATIVE_CMAKE_INSTALL_DIR}
  )
endif()
