# Noise and random numbers {#math_procedural}

Perlin and simplex noise, and random vectors.

## Noise

perlin() and simplex() give smooth noise, about [-1, 1], at a position of
2 to 4 components; `perlin(position, period)` repeats every `period` along
each axis, so it tiles a texture. They follow GLM, which ports Stefan
Gustavson's and Ashima Arts' webgl-noise, operation for operation: a
position gives the same value here, in GLM and in a GLSL shader built on
webgl-noise, to the bit when the floating-point flags match (fused
multiply-adds, as `-march=x86-64-v3` allows, can change the last bits).

```cpp
const float height = perlin(Vec2<float>{x, y} * 0.05f);                   // terrain
const float tile   = perlin(Vec2<float>{u, v} * 8.f, Vec2<float>{8, 8});  // seamless 8x8 tile
const float cloud  = simplex(Vec3<float>{x, y, time} * 0.1f);             // animated
```

## Random

The random functions take the generator as their last argument, such as a
`std::mt19937`; aest::math::RandomBitGenerator accepts those whose every
output bit is random. They convert its bits with their own arithmetic, not
the `std` distributions, whose algorithms differ between standard
libraries: one seed gives the same values with every compiler.

| Function | Draws |
|----------|-------|
| linear_rand(min, max, g) | uniform in [min, max) for floating-point numbers, [min, max] for integers; scalars or vectors |
| gauss_rand(mean, deviation, g) | normal, by Marsaglia's polar method; scalars or vectors |
| circular_rand(radius, g), spherical_rand(radius, g) | uniform on a circle, on a sphere |
| disk_rand(radius, g), ball_rand(radius, g) | uniform in a disk, in a ball |

```cpp
std::mt19937 generator(seed);
const Vec3 velocity = ball_rand(2.f, generator);
const Vec4 color    = linear_rand(Vec4<float>{0}, Vec4<float>{1}, generator);
```

linear_rand(), disk_rand() and ball_rand() are `constexpr` with a
`constexpr` generator.
