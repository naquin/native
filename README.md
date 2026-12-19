native
======

The Native Library provides first-class modern C++ utilities for strings, JSON,
hashing, and UTF. It is designed as a small, header-only library that favors
clear tradeoffs and long-term maintainability.

`istring`, `string_slice`, and `string_builder` interoperate with
`std::string_view` / `std::basic_string_view` (construction, assignment,
comparisons, hashing/search via `is_string_class`, and conversion through
`view()` / `operator std::string_view()`). `json::parse` accepts
`std::string_view`, including non-null-terminated sub-views into larger
buffers. `istring::literal` remains array-only (static lifetime).

Requirements
------------

A C++17 compiler. The CMake `native::native` target requires C++17
(`cxx_std_17`); unit tests and benchmarks build as C++17 as well
(GoogleTest / Google Benchmark).

Install
-------

This library is header-only, so just reference the ./include in the include paths for your project, or consume the CMake `native::native` INTERFACE target.

Build & test
------------

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

GoogleTest is fetched automatically via CMake FetchContent when `NATIVE_BUILD_TESTS` is enabled (default for top-level builds). See `AGENTS.md` for options and layout.

Benchmarks
----------

Microbenchmarks under `benchmarks/` use [Google Benchmark](https://github.com/google/benchmark) (fetched via CMake FetchContent when `NATIVE_BUILD_BENCHMARKS=ON`). They are opt-in so normal test builds stay fast.

```bash
# Release preset with benchmarks enabled
cmake --preset benchmarks
cmake --build --preset benchmarks

# Or configure manually:
# cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
#   -DNATIVE_BUILD_TESTS=OFF -DNATIVE_BUILD_BENCHMARKS=ON

# List registered benchmarks
./build/benchmarks/native_benchmarks --benchmark_list_tests

# Smoke run (one iteration / short time)
./build/benchmarks/native_benchmarks --benchmark_min_time=1x

# Full run
./build/benchmarks/native_benchmarks
```

Optional third-party comparison suites (default OFF):

| Option | Define | Include path variable |
|--------|--------|------------------------|
| `NATIVE_BENCHMARK_JSON11` | `JSON11` | `NATIVE_JSON11_INCLUDE_DIR` |
| `NATIVE_BENCHMARK_RAPIDJSON` | `RAPID_JSON` | `NATIVE_RAPIDJSON_INCLUDE_DIR` |

Docs
----
- [native::istring](docs/Strings.md)
- [native::json](docs/JSON.md)
