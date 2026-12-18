# AGENTS.md — naquin/native

Guidance for coding agents working on this repository.

## Project overview

`native` is a **header-only C++11 library** providing first-class string, JSON, hash, and UTF utilities under `include/native/`.

- Default branch: `develop`
- Library root: `include/native/`
- Vendored dependency: `include/native/detail/double-conversion/` (Google double-conversion, vendored in-tree)
- No runtime library to link — consumers only need the `include/` path (or the `native::native` CMake target)

Keep C++11 as the library baseline unless a later modernization PR explicitly raises it.

## Build, test, and configure

Requires CMake ≥ 3.16 and a C++14-capable compiler for the unit tests (GoogleTest). The library interface itself remains C++11.

```bash
# Configure (Debug preset; also: release, default)
cmake --preset debug

# Build
cmake --build --preset debug

# Run unit tests via CTest
ctest --preset debug
# Or from the build tree:
# ctest --test-dir build/debug --output-on-failure
```

Useful CMake options:

| Option | Default (top-level) | Default (as subproject) | Purpose |
|--------|---------------------|-------------------------|---------|
| `NATIVE_BUILD_TESTS` | `ON` | `OFF` | Build unit tests (GoogleTest via FetchContent) |
| `NATIVE_BUILD_BENCHMARKS` | `OFF` | `OFF` | Reserved; benchmarks are not yet CMake-integrated |

Consumers can add this repo with `add_subdirectory` / FetchContent and link `native::native`.

## Repository layout

```
include/native/          # Public headers (and detail/)
include/native/detail/double-conversion/  # Vendored double-conversion
test/                    # GoogleTest unit tests
benchmarks/              # Microbenchmarks (Boost.Timer today; Google Benchmark later)
docs/                    # Design notes (Strings, JSON)
CMakeLists.txt           # Header-only INTERFACE library + optional tests
CMakePresets.json        # debug / release / default presets
```

## Coding & PR guidelines

- Target pull requests at **`develop`**.
- Keep PRs **small and focused** (one concern per PR: build system, bug fix, C++ upgrade, benchmark migration, etc.).
- Prefer fixing bugs with a **regression test** under `test/` when practical.
- Do not invent or expand scope into library refactors, C++17 upgrades, or Google Benchmark migration unless that is the PR’s explicit goal.
- Unit tests must build and run with **GoogleTest + the standard library only** (no Boost in `test/`).
- Benchmarks under `benchmarks/` still depend on Boost.Timer; leave them alone unless migrating them.
- Match existing style (see `.clang-format`); keep headers self-contained and header-only friendly.
