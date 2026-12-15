# Hashing and formatting {#math_interop}

The `std::hash` and `std::formatter` specializations.

## Hashing

`std::hash` takes vectors, matrices and quaternions, so they key
`std::unordered_map` and `std::unordered_set`, as grid cells or tiles do:

```cpp
using namespace aest::math;

std::unordered_map<Vec2<std::int32_t>, Chunk> chunks;
chunks[Vec2<std::int32_t>{3, -1}] = generate(3, -1);
```

Each element is hashed with `std::hash` of its type and the hashes are
combined in order, so equal values hash alike, `0.0` and `-0.0` included,
and permuted components hash apart. Like `std::hash`, the values depend on
the standard library.

## Formatting

`std::format` and `std::print` write vectors, points, directions, normals,
swizzles, matrices, quaternions and dual quaternions, with no extra import. The
components go in parentheses, and the format spec applies to each one:

```cpp
std::println("{}", Vec3{1.F, 2.5F, -3.F});  // (1, 2.5, -3)
std::println("{:.2f}", point(p) | model);      // (1.00, 2.00, 3.00)
std::println("{:x}", Vec2<std::uint8_t>{255, 16}); // (ff, 10)
std::println("{}", Quat<float>::identity());             // (1, 0, 0, 0): w first, as the constructor
```

A dual quaternion writes its two parts as quaternions,
`((1, 0, 0, 0), (0, 1, 0, 0))`, and a matrix its columns, as GLM's
`to_string` does: `((1, 0), (0, 1))`.
