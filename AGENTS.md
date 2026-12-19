# AGENTS.md — naquin/native

Guidance for coding agents working on this repository.

## Project overview

`native` is a **modern C++17 header-only library** providing first-class string,
JSON, hash, and UTF utilities under `include/native/`.

- Default branch: `main` (the old `develop` branch is deprecated)
- Library root: `include/native/`
- Vendored dependency: `include/native/detail/double-conversion/` (Google double-conversion, vendored in-tree)
- No runtime library to link — consumers only need the `include/` path (or the `native::native` CMake target)
- Package version: **0.2.0** (`project(... VERSION 0.2.0)`); installable via `NATIVE_INSTALL` / `find_package(native CONFIG)`

**Keep the library strictly header-only.** Do not add `.cpp` translation units, compiled library targets, or other non-header sources under `include/`. The only places that may contain compiled sources are `test/` and `benchmarks/`.

The CMake `native::native` INTERFACE target declares `cxx_std_17` as its compile feature.

## Build, test, and configure

Requires CMake ≥ 3.16 and a C++17-capable compiler (library, unit tests, and benchmarks).

```bash
# Configure (Debug preset; also: release, default, asan-ubsan, tsan, benchmarks)
cmake --preset debug

# Build
cmake --build --preset debug

# Run unit tests via CTest
ctest --preset debug
# Or from the build tree:
# ctest --test-dir build/debug --output-on-failure

# Optional microbenchmarks (Release; FetchContent Google Benchmark)
cmake --preset benchmarks
cmake --build --preset benchmarks
./build/benchmarks/native_benchmarks --benchmark_min_time=1x

# Install + find_package consumer smoke (see test/packaging/consumer/)
cmake -S . -B build-pkg -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DNATIVE_BUILD_TESTS=OFF -DNATIVE_INSTALL=ON
cmake --install build-pkg --prefix /tmp/native-prefix
cmake -S test/packaging/consumer -B build-consumer -G Ninja \
  -DCMAKE_PREFIX_PATH=/tmp/native-prefix
cmake --build build-consumer && ./build-consumer/native_consumer_smoke
```

Useful CMake options:

| Option | Default (top-level) | Default (as subproject) | Purpose |
|--------|---------------------|-------------------------|---------|
| `NATIVE_BUILD_TESTS` | `ON` | `OFF` | Build unit tests (GoogleTest via FetchContent) |
| `NATIVE_BUILD_BENCHMARKS` | `OFF` | `OFF` | Build microbenchmarks (Google Benchmark via FetchContent); use the `benchmarks` preset or CI job |
| `NATIVE_CHECK_HEADERS` | `OFF` | `OFF` | Standalone compile checks for each public header |
| `NATIVE_INSTALL` | `ON` | `OFF` | Generate `install()` / package config for `find_package(native CONFIG)` |

Consumers can add this repo with `add_subdirectory` / FetchContent, or install
and use `find_package(native CONFIG REQUIRED)`, then link `native::native`.

## Repository layout

```
include/native/          # Public headers (and detail/)
include/native/detail/double-conversion/  # Vendored double-conversion
cmake/                   # Package config templates (nativeConfig.cmake.in)
test/                    # GoogleTest unit tests
test/packaging/consumer/ # Standalone find_package smoke project (CI)
benchmarks/              # Microbenchmarks (Google Benchmark; opt-in via NATIVE_BUILD_BENCHMARKS)
docs/                    # Design notes (Strings, JSON)
CMakeLists.txt           # Header-only INTERFACE library + optional tests/install
CMakePresets.json        # debug / release / sanitizer / benchmarks presets
```

## Branching & releases ([AgileFlow](https://medium.com/@mike.naquin/agileflow-4034af0b59fd))

This repository follows **AgileFlow**.

### Single primary branch

- **`main`** is the only primary integration branch. The old `develop` branch is deprecated.
- Target all pull requests against **`main`**.

### Feature branches

- Branch `feature/<name>` off `main`.
- Open a PR into `main`.
- Rebase (or squash-and-rebase) into `main` to keep a clean linear history — **avoid merge commits**.

### Patch branches

Only when a released version needs a fix:

1. Branch `patch/<version>` from that version’s release tag.
2. PR/rebase the fix into `main` first.
3. PR/rebase the same fix into the patch branch.
4. Tag the patch release from the patch branch.

### Releases & versioning

- Use [Semantic Versioning](https://semver.org/) tags: `vMAJOR.MINOR.PATCH`.
- The original C++11 baseline is tagged **`v0.1.0`**.
- Package/`project()` version in-tree is **0.2.0** (C++17 modernization complete).
- **Do not create git tags or GitHub releases from feature branches** — tag `v0.2.0` on `main` after the packaging PR merges.

## Coding & PR guidelines

- Target pull requests at **`main`**.
- Keep PRs **small and focused** (one concern per PR: build system, bug fix, C++ upgrade, benchmark migration, etc.).
- Prefer fixing bugs with a **regression test** under `test/` when practical.
- Do not invent or expand scope beyond the PR’s explicit goal.
- Keep the library **strictly header-only**; compiled code belongs only in `test/` and `benchmarks/`.
- Unit tests must build and run with **GoogleTest + the standard library only**.
- Benchmarks under `benchmarks/` use **Google Benchmark** only (no Boost); keep them opt-in via `NATIVE_BUILD_BENCHMARKS`.
- Follow **K&R bracing** (opening `{` on the same line as the declaration or control statement). This is configured in `.clang-format` via `BreakBeforeBraces: Attach`. Match the rest of the style there; keep headers self-contained and header-only friendly.
- Use **`#pragma once`** as the include guard for all first-party headers under `include/native/` (except vendored `detail/double-conversion/`), `test/`, and `benchmarks/`. Do not introduce new `#ifndef` / `#define` / `#endif` header guards.
- Keep first-party sources clang-format clean. CI runs pinned `clang-format-18` on `ubuntu-24.04` with `--dry-run --Werror` on first-party files; exclude `include/native/detail/double-conversion/`. Format locally with clang-format 18 to match CI.
- First-party compiled targets (`native_tests`, `native_header_checks`, `native_benchmarks`) build with `-Wall -Wextra` (GCC/Clang) or `/W4` (MSVC). Do **not** attach warning flags to the `INTERFACE` `native::native` target.
