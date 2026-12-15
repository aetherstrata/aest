# Noise and random numbers {#math_procedural}

Perlin and simplex noise, and random vectors.

## Noise

@math{perlin} and @math{simplex} give smooth noise, about [-1, 1], at a
position of 2 to 4 components; `perlin(position, period)` repeats every
`period` along each axis, so it tiles a texture. They follow GLM, which
ports Stefan Gustavson's and Ashima Arts' webgl-noise, operation for
operation: a position gives the same value here, in GLM and in a GLSL shader
built on webgl-noise, to the bit when the floating-point flags match (fused
multiply-adds, as `-march=x86-64-v3` allows, can change the last bits).

```cpp
using namespace aest::math;

const float height = perlin(Vec2<float>{x, y} * 0.05F);                   // terrain
const float tile   = perlin(Vec2<float>{u, v} * 8.F, Vec2{8.F, 8.F});  // seamless 8x8 tile
const float cloud  = simplex(Vec3<float>{x, y, time} * 0.1F);             // animated
```

`examples/terrain.cpp` adds octaves of @math{perlin} into an ASCII map and
scatters trees on it. Its interactive version, `examples/visual/terrain.cpp`
(`-DAEST_BUILD_VISUAL_EXAMPLES=ON`), draws the map shaded by its slopes,
shows what each octave adds under the mouse, and makes the map seamless with
the periodic @math{perlin}.

## Random

The random functions take the generator as their last argument, such as a
`std::mt19937`; aest::math::RandomBitGenerator accepts those whose every
output bit is random. They convert its bits with their own arithmetic, not
the `std` distributions, whose algorithms differ between standard
libraries: one seed gives the same values with every compiler.

Each draw is a free function, and a small aggregate that keeps its
parameters and draws when called with the generator, as the splines keep
their control points (see @ref math_geometry):

| Function | Type | Draws |
|----------|------|-------|
| linear_rand(min, max, g) | aest::math::LinearRandom | uniform in [min, max) for floating-point numbers, [min, max] for integers; scalars or vectors |
| gauss_rand(mean, deviation, g) | aest::math::GaussRandom | normal, by Marsaglia's polar method; scalars or vectors |
| circular_rand(radius, g) | aest::math::CircularRandom | uniform on a circle |
| spherical_rand(radius, g) | aest::math::SphericalRandom | uniform on a sphere |
| disk_rand(radius, g) | aest::math::DiskRandom | uniform in a disk |
| ball_rand(radius, g) | aest::math::BallRandom | uniform in a ball |

```cpp
std::mt19937 generator(seed);
const Vec3 velocity = ball_rand(2.F, generator);
const Vec4 color    = linear_rand(Vec4{0.F}, Vec4{1.F}, generator);

const LinearRandom die{1, 6};                  // LinearRandom<std::int32_t>
const std::int32_t roll = die(generator);      // linear_rand(1, 6, generator)
```

The types take scalars or aest::math::Vector, as aest::math::PlainValue
describes, and aest::math::GaussRandom only floating-point ones, as
aest::math::PlainFloat describes; the functions also take swizzles.
@math{linear_rand}, @math{disk_rand} and @math{ball_rand}, and the calls of
their types, are `constexpr` with a `constexpr` generator.
