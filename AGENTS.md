# AGENTS.md

Monorepo of C++26 utility libraries shipped as C++ modules. Each top-level
folder other than `aest/`, `cmake/`, `ports/`, `versions/`, `scripts/`, `vcpkg/`,
`tests/` is one library, laid out per pitchfork (`src/`, `tests/`,
`examples/`, `docs/`, optionally `benchmarks/`). `aest/` is the umbrella library.

## Library naming

For library `<lib>`, every layer uses the same name:

| Layer             | Name                                        |
|-------------------|---------------------------------------------|
| namespace         | `aest::<lib>`                               |
| module            | `aest.<lib>` (partitions: `aest.<lib>:<p>`) |
| CMake target      | `aest_<lib>`, alias/export `aest::<lib>`    |
| CMake package     | `aest-<lib>`                                |
| vcpkg port        | `aest-<lib>`                                |
| main interface    | `<lib>/src/lib.ixx`                         |
| module partitions | `<lib>/src/[<folder>/]<p>.cppm`             |

The umbrella is named plain `aest` at every layer and only re-exports.

## Code conventions

- Public API is modules only. A library gets an `include/` folder solely for
  macros that cannot be expressed in a module, nested as
  `include/aest/<lib>/*.hpp` so include paths stay unique; `aest_add_library`
  picks it up automatically. `src/` may group partitions into topic folders
  (`math/src/core/`); module names come from the `export module`
  declaration, not the file path, so moving a file renames nothing.
- The standard library comes from `import std;`, never from `#include`:
  module units put it after `export module aest.<lib>;`, with no global module
  fragment unless a third-party header needs one. Other translation units
  `#include` their third-party headers first, then `import std;`, then the
  `aest` modules. CMake 4.5 builds the `std` module itself; it needs no
  option.
- Number types: fixed-width `std::` aliases from `<cstdint>` (`std::uint8_t`,
  `std::int64_t`), never plain `int`/`long long` or unqualified `uint8_t`.
  `float`/`double` stay: Clang and MSVC lack `std::float32_t`.
- Numeric conversions are implicit wherever the value always survives:
  integral promotions, widening signed to signed or unsigned to unsigned,
  `float` to `double`. Where a conversion must be spelled out, prefer
  list-initialization (`std::int64_t{count}`, `Vec2<std::size_t>{cell}`),
  which rejects narrowing at compile time; `static_cast` is for the
  conversions list-initialization refuses.
- `constexpr` marks only functions that evaluate at compile time on GCC,
  Clang and MSVC. `<cmath>` is constexpr in C++26 (`std::fabs`, `std::pow`,
  `std::sqrt`), but not yet on every one of them: write the math inline
  where compile time matters, and leave functions that call `<cmath>` at
  run time. Each function has one code path, without
  `std::is_constant_evaluated()` branches.
- Functions that are not `constexpr` are `inline`, member functions
  defined in a class included: a module interface makes neither inline
  implicitly, and GCC then calls them out of line, at up to twice the
  time of the same code inlined.
- Members are `[[nodiscard]]` when discarding their result is a bug
  (accessors, queries, factories such as `identity()`), and `noexcept`
  when they cannot throw, as `aest.colors` marks
  `[[nodiscard]] constexpr float red() const noexcept`.
- Tests live in `namespace aest::<lib>::tests`, so they name the library
  unqualified, without `using` declarations; file-local helpers go in an
  anonymous namespace inside it, so equal names in two test files do not
  clash in the shared test executable.
- Libraries are static: `export` does not imply `dllexport`, so a shared
  Windows build would need an export-macro header.
- Doxygen with `/**` comments: every entity, private and static members
  included, documents `@brief` plus each `@tparam`/`@param`/`@return`. Every
  `@param` names its direction: `@param[in]`, `@param[out]` or
  `@param[in,out]`. Data members and the named colors use a trailing `///<`.
  Files start with a `@copyright` one-liner with the license, `@author`,
  `@file` + `@brief`. Docs build with warnings as errors in CI.

### Identifier naming

- `PascalCase`: types, concepts, template parameters and source files
  (`ColorBase`, `ColorType`, `Converter.cppm`). Each partition lives in the
  file named after it (`:converter` → `Converter.cppm`); the primary
  interface unit is always `lib.ixx`.
- `SCREAMING_SNAKE_CASE`: constants, i.e. `constexpr` variables at
  namespace or class scope (`SRGB_GAMMA`). Exception: the named colors in
  `colors/src/NamedColors.cppm` are camelCase, mirroring CSS (`midnightBlue`).
- `camelCase`: variables, function-local `constexpr` ones included, and
  function parameters (`redDiff`, `fullTurn`); non-public non-static data
  members add a leading underscore (`_ch1`, `_elements`), public ones do
  not (`origin`, `direction` of `aest::math::Ray`).
- `snake_case`: functions, namespaces, module and partition names, folders.

## Build and test

vcpkg comes from the `vcpkg/` submodule (`git submodule update --init`), or
from `$VCPKG_ROOT` when set (`cmake/VcpkgToolchain.cmake`); a bundled copy such
as Visual Studio's also works, since the `baseline` in
`vcpkg-configuration.json` pins the ports. Presets are multi-config: configure `linux-gcc` / `linux-clang` / `windows-msvc`,
then build/test `<preset>-debug` or `<preset>-release`.

Work is done when all of these hold, as CI checks them:

- Each preset you can run configures with `-DAEST_WARNINGS_AS_ERRORS=ON
  -DAEST_BUILD_EXAMPLES=ON -DAEST_BUILD_BENCHMARKS=ON`, builds, and passes
  its tests. CI only builds the benchmarks; run them by hand in Release,
  e.g. `build/linux-gcc/math/benchmarks/Release/aest_math_benchmarks`.
- `scripts/format.sh --check` is clean (clang-format 23+; run
  `scripts/format.sh` to fix).
- `scripts/build-docs.sh --strict` reports no Doxygen warnings, whenever doc
  comments or `docs/` pages changed.

`scripts/coverage.sh <gcc|clang>` reports the test coverage of the
libraries' `src/` folders through the `linux-<compiler>-coverage` presets;
CI uploads the Clang report. Coverage is informational: no threshold gates CI.

`tests/package/` is a consumer project that installs the ports through
vcpkg overlays and builds `import aest;`. Run it after touching CMake
install logic or `ports/`:

```sh
AEST_SOURCE_DIR=$PWD VCPKG_KEEP_ENV_VARS=AEST_SOURCE_DIR \
cmake -S tests/package -B build/package -G Ninja \
  -DVCPKG_INSTALL_OPTIONS=--no-binarycaching
cmake --build build/package && ctest --test-dir build/package
```

It is on hold, as is the CI `ports` job: vcpkg builds ports with its own
CMake, still 4.4, and `import std;` needs 4.5. Publish no release until the
vcpkg submodule bundles CMake 4.5; then re-enable the job.

## Adding a library

Done when every step below is applied and both the preset build and the
`tests/package` consumer pass.

1. Create `<lib>/` with `CMakeLists.txt` (`aest_add_library`,
   `add_subdirectory(tests)`, `aest_add_examples`), `README.md`,
   `src/lib.ixx`, `tests/`, `examples/`, `docs/`, mirror
   `colors/`.
2. Append `<lib>` to `AEST_ALL_LIBS` in the root `CMakeLists.txt`, after any
   library it depends on; declare those as `DEPENDS aest::<dep>`.
3. Add `export import aest.<lib>;` to `aest/src/aest.ixx`.
4. Create `ports/aest-<lib>/` from `ports/aest-colors/`, changing the name,
   description and `-DAEST_LIBS=<lib>`; add `aest-<dep>` dependencies.
5. Add `aest-<lib>` to `ports/aest/vcpkg.json` dependencies.
6. Use the new library in `tests/package/main.cpp` and list it in the root
   `README.md` table.

## Commits

Commit messages follow [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/):
`<type>(<scope>): <summary>`, imperative and lowercase, e.g.
`feat(colors): add mix()` or `ci: build Debug and Release in one job`.

- Types: `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`,
  `build`, `ci`, `chore`, `revert`.
- Scope: the library (`colors`), or the area (`ports`, `versions`,
  `cmake`, `scripts`); omit it for changes across the repo.
- A breaking API change adds `!` after the scope and a `BREAKING CHANGE:`
  footer; it also needs the version bump below.

## Versions and the registry

The repo doubles as a vcpkg git registry (`ports/` + `versions/`). Version
lives in `project(VERSION)` and in each `ports/*/vcpkg.json`; keep them
equal. Publishing is `scripts/update-registry.sh <version>` on a clean tree:
it sets `<version>` everywhere and commits it as the release, rewrites the
ports' `REF` to that commit, regenerates `versions/`, each as a commit,
and tags the release `v<version>`. Then push `main` and the tag. The microsoft/vcpkg
ports are pinned by the `baseline` in `vcpkg-configuration.json` and 
`tests/package/vcpkg-configuration.json`; it must equal the `vcpkg/` submodule 
commit, since the shallow submodule holds no other commit. Move all three together:
`git -C vcpkg fetch --depth 1 origin <commit> && git -C vcpkg checkout <commit>`, 
then set both baselines to `<commit>`.
