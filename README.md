# aest

A collection of C++26 utility libraries, distributed as C++ modules.

Every library lives under the `aest::<lib>` namespace and is exposed as the
module `aest.<lib>`. The umbrella module `aest` re-exports all of them.

| Library                    | Module        | CMake target   | vcpkg port    |
|----------------------------|---------------|----------------|---------------|
| [math](libs/math/README.md)     | `aest.math`   | `aest::math`   | `aest-math`   |
| [colors](libs/colors/README.md) | `aest.colors` | `aest::colors` | `aest-colors` |
| *(all of the above)*       | `aest`        | `aest::aest`   | `aest`        |

## Requirements

C++ modules need a recent toolchain:

- CMake ≥ 4.5 with the Ninja generator (Ninja ≥ 1.11), which builds the
  `std` module
- GCC ≥ 15, Clang ≥ 18.1.2 (with `clang-scan-deps`) or MSVC ≥ 17.10, with
  the module files of the standard library (`libstdc++.modules.json` or
  `libc++.modules.json`; Ubuntu before 26.04 ships broken ones)

Supported platforms are Linux and Windows. The libraries are static only.

The libraries use the standard library through `import std;`. Your code does
the same: `import std;` before `import aest;`, after any `#include`.

## Usage

This repository is a vcpkg git registry. Add it to your
`vcpkg-configuration.json`:

```json
{
  "registries": [
    {
      "kind": "git",
      "repository": "https://github.com/aetherstrata/aest",
      "baseline": "<commit of this repository>",
      "packages": ["aest", "aest-*"]
    }
  ]
}
```

The registry still serves release 0.1.0, a C++20 build without
`import std;`. The next release waits until vcpkg builds ports with CMake
4.5, which `import std;` needs.

Then depend on the whole collection (`"aest"`) or on single libraries
(`"aest-colors"`) in your `vcpkg.json`:

```cmake
find_package(aest CONFIG REQUIRED)
target_link_libraries(app PRIVATE aest::aest)
```

```cpp
import std;
import aest;

std::string hex = aest::colors::hex_string(aest::colors::from_hex(0x008080)); // "#008080"
```

## Building

vcpkg is a submodule, bootstrapped automatically on the first configure;
set `VCPKG_ROOT` to use another vcpkg checkout instead.

```sh
git clone --recursive --shallow-submodules https://github.com/aetherstrata/aest
cmake --preset linux-gcc            # or linux-clang, windows-msvc
cmake --build --preset linux-gcc-debug
ctest --preset linux-gcc-debug
```

| Option                       | Default    | Effect                                              |
|------------------------------|------------|-----------------------------------------------------|
| `AEST_LIBS`                  | all        | Libraries to build                                  |
| `AEST_BUILD_META`            | `ON`       | Build the umbrella `aest` module                    |
| `AEST_BUILD_TESTS`           | top-level  | Build the Catch2 unit tests                         |
| `AEST_BUILD_EXAMPLES`        | `OFF`      | Build the examples                                  |
| `AEST_BUILD_VISUAL_EXAMPLES` | `OFF`      | Build the interactive examples (Dear ImGui, GLFW)   |
| `AEST_BUILD_BENCHMARKS`      | `OFF`      | Build the Google Benchmark benchmarks               |
| `AEST_BUILD_DOCS`            | `OFF`      | Add the `aest_docs` Doxygen target                  |
| `AEST_WARNINGS_AS_ERRORS`    | `OFF`      | Treat warnings as errors (on in CI)                 |
| `AEST_USE_VCPKG`             | `ON`       | Use vcpkg for dependencies                          |
| `AEST_COVERAGE`              | `OFF`      | Instrument libraries and tests for code coverage    |

On Linux, vcpkg builds GLFW's X11 libraries from source for the visual
examples, which needs `autoconf`, `autoconf-archive`, `automake` and
`libtool` from the system package manager.

### Coverage

`scripts/coverage.sh gcc` or `scripts/coverage.sh clang` builds the
`linux-<compiler>-coverage` preset, runs the tests and writes an HTML report
to `build/linux-<compiler>-coverage/coverage/index.html`. GCC needs `gcovr`;
Clang needs the `llvm-profdata` and `llvm-cov` of its own version.

In CLion, enable a coverage preset and use *Run with Coverage* on a test
configuration. On Windows, the `windows-msvc-coverage` preset links with
`/PROFILE`, as the coverage tools of Visual Studio and
`Microsoft.CodeCoverage.Console` need.

Calls evaluated at compile time, such as those in a `static_assert`, do not
count as covered, and templates that are never instantiated do not appear.

---

Licensed under the [MIT License](LICENSE.md).
