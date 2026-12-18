native
======

The Native Library is intended to provide first class libraries for C++11. The
code here is designed from the ground up with C++11 so that we can make smarter
choices and tradeoffs to provide code that will stand the test of time.

Requirements
------------

Compiler that supports C++11.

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
