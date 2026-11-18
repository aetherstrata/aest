# aest.math

GLSL-style vectors and matrices, column-major like GLM, under the
`aest::math` namespace. Everything that needs no `<cmath>` is `constexpr`.

```cpp
import aest.math;

using aest::math::Mat4;
using aest::math::Vec3;
using aest::math::Vec4;

constexpr Mat4<float> translate = Mat4<float>::from_rows({1, 0, 0, 5}, {0, 1, 0, 6}, {0, 0, 1, 7}, {0, 0, 0, 1});
constexpr Vec4<float> point     = translate * Vec4<float>{Vec3<float>{1, 2, 3}, 1}; // {6, 8, 10, 1}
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

| Path          | Content                                               |
|---------------|-------------------------------------------------------|
| `src/`        | Primary interface `lib.ixx` and partitions (`.cppm`)  |
| `tests/`      | Catch2 unit tests                                     |
| `examples/`   | Usage examples (`-DAEST_BUILD_EXAMPLES=ON`)           |
| `benchmarks/` | Benchmarks against GLM (`-DAEST_BUILD_BENCHMARKS=ON`) |
| `docs/`       | Additional Doxygen pages                              |
