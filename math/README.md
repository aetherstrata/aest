# aest.math

Fixed-size vectors, matrices and compile-time linear algebra, under the
`aest::math` namespace.

```cpp
#include <array>

import aest.math;

using aest::math::Matrix;
using aest::math::Vector;

constexpr Matrix<double, 3, 3> scale = {{{2, 0, 0}, {0, 4, 0}, {0, 0, 8}}};
constexpr Vector<double, 3> point    = aest::math::multiply(scale, {1, 1, 1}); // {2, 4, 8}
constexpr auto unscale               = aest::math::inverse(scale);
```

## Usage

With vcpkg (see the [root README](../README.md) for registry setup):

```json
{ "dependencies": ["aest-math"] }
```

```cmake
find_package(aest-math CONFIG REQUIRED)
target_link_libraries(app PRIVATE aest::math)
```

## Layout

| Path        | Content                                              |
|-------------|------------------------------------------------------|
| `src/`      | Primary interface `lib.ixx` and partitions (`.cppm`) |
| `tests/`    | Catch2 unit tests                                    |
| `examples/` | Usage examples (`-DAEST_BUILD_EXAMPLES=ON`)          |
| `docs/`     | Additional Doxygen pages                             |
