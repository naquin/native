# native

Header-only **C++17** utilities for immutable strings, JSON, hashing, and UTF-8.
Consumers only need the `include/` path (or the CMake `native::native`
INTERFACE target) — there is no runtime library to link.

## Features

| Area | Highlights |
|------|------------|
| Strings | `native::istring`, `string_slice`, `string_builder`; SSO + shared buffers; cached / compile-time hashes via `istring::literal`; predicates (`starts_with` / `ends_with` / `contains`), trim, `removeprefix` / `removesuffix`, `replace`, `join`, `split` with `maxsplit`; ASCII `to_lower` / `to_upper` (UTF-8-safe) |
| `string_view` | Construction, assignment, comparisons, and `view()` / `operator std::string_view()` on string types; length-aware APIs accept non-NUL-terminated sub-views |
| `filesystem::path` | C++17+ (`NATIVE_HAS_FILESYSTEM`): `istring(path)`, `to_path()`, explicit `path` conversion, and `path / istring` (or `string_slice`) concatenation |
| C++20/23 (optional) | Feature-test-guarded `std::format` / `<=>` for `istring` & `string_slice`; transparent `std::hash`; `utf8_codepoint_view` as `std::ranges::view` / `borrowed_range` — C++17 baseline unchanged |
| JSON | `json::parse` / `dump`, DOM `json::any` on `std::variant`, SAX `json::parser` + `handler` |
| Other | Hash helpers (`native/hash.h`), UTF-8 encode/decode + `utf8_codepoints` view (`native/utf.h`) |

Design notes: [Strings](docs/Strings.md), [JSON](docs/JSON.md).

## Requirements

- CMake ≥ 3.16
- A C++17 compiler (the `native::native` target declares `cxx_std_17`)

Unit tests use GoogleTest; optional microbenchmarks use Google Benchmark. Both
are fetched via CMake FetchContent when enabled. No Boost.

## Consume with CMake

### FetchContent / `add_subdirectory`

```cmake
include(FetchContent)
FetchContent_Declare(
  native
  GIT_REPOSITORY https://github.com/naquin/native.git
  GIT_TAG        v0.2.0  # or main / a commit SHA
)
FetchContent_MakeAvailable(native)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE native::native)
```

When used as a subproject, tests and install rules default to **OFF**.

### Install + `find_package`

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DNATIVE_BUILD_TESTS=OFF -DNATIVE_INSTALL=ON
cmake --install build --prefix /path/to/prefix
```

Then in a separate project:

```cmake
cmake_minimum_required(VERSION 3.16)
project(app LANGUAGES CXX)

find_package(native CONFIG REQUIRED)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE native::native)
```

Configure the consumer with `-DCMAKE_PREFIX_PATH=/path/to/prefix` (or install
into a prefix CMake already searches).

A minimal standalone smoke project lives at
[`test/packaging/consumer/`](test/packaging/consumer/) and is exercised in CI.

### Include-path only

```bash
c++ -std=c++17 -I/path/to/native/include app.cpp -o app
```

```cpp
#include "native/istring.h"
#include "native/json.h"
```

## Quick example

```cpp
#include "native/istring.h"
#include "native/json.h"

#include <iostream>
#include <string_view>

int main() {
  using namespace native;

  std::string_view sv = "hello";
  istring s(sv);
  std::cout << s.view() << "\n";

  auto value = json::parse(R"({"foo": 42, "bar": "ok"})");
  std::cout << value["foo"].int_value() << "\n";
  value.dump(std::cout);
}
```

## Build, test, and presets

```bash
# Configure / build / test (Debug)
cmake --preset debug
cmake --build --preset debug
ctest --preset debug

# Release
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Useful options (defaults shown for a **top-level** build):

| Option | Default (top-level) | Default (subproject) | Purpose |
|--------|---------------------|----------------------|---------|
| `NATIVE_BUILD_TESTS` | `ON` | `OFF` | Unit tests (GoogleTest via FetchContent) |
| `NATIVE_BUILD_BENCHMARKS` | `OFF` | `OFF` | Microbenchmarks (Google Benchmark); see `benchmarks` preset |
| `NATIVE_CHECK_HEADERS` | `OFF` | `OFF` | Standalone compile of each public header |
| `NATIVE_INSTALL` | `ON` | `OFF` | `install()` / `find_package` package files |

### Standalone header checks

```bash
cmake -S . -B build-headers -G Ninja \
  -DNATIVE_BUILD_TESTS=OFF -DNATIVE_CHECK_HEADERS=ON
cmake --build build-headers --target native_header_checks
```

### Sanitizers

```bash
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan && ctest --preset asan-ubsan
cmake --preset tsan      && cmake --build --preset tsan      && ctest --preset tsan
```

### Benchmarks

```bash
cmake --preset benchmarks
cmake --build --preset benchmarks
./build/benchmarks/native_benchmarks --benchmark_min_time=1x
```

Optional third-party comparison suites (default OFF):

| Option | Define | Include path variable |
|--------|--------|------------------------|
| `NATIVE_BENCHMARK_JSON11` | `JSON11` | `NATIVE_JSON11_INCLUDE_DIR` |
| `NATIVE_BENCHMARK_RAPIDJSON` | `RAPID_JSON` | `NATIVE_RAPIDJSON_INCLUDE_DIR` |

## Versioning

Semantic Versioning tags: `vMAJOR.MINOR.PATCH`. The C++11-era baseline is
`v0.1.0`; this tree is **0.2.0** (C++17 modernization). Tagging and GitHub
releases are cut from `main` after merge — not from feature branches.

See [AGENTS.md](AGENTS.md) for AgileFlow branching, coding standards, and agent
guidance.
