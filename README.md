native
======

The Native Library provides first-class modern C++ utilities for strings, JSON,
hashing, and UTF. It is designed as a small, header-only library that favors
clear tradeoffs and long-term maintainability.

Requirements
------------

A C++ compiler. The CMake `native::native` target currently requires C++11
(`cxx_std_11`); unit tests need a C++14-capable toolchain for GoogleTest.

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

Benchmarks under `benchmarks/` still use Boost.Timer and are not yet wired into CMake.

Docs
----
- [native::istring](docs/Strings.md)
- [native::json](docs/JSON.md)
