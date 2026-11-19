# Math {#math}

`aest.math` provides GLSL-style vectors and matrices and the linear algebra
the other libraries build on, in the `aest::math` namespace. It follows
GLM's types and conventions, with the names in snake_case; @subpage math_glm
maps GLM names to aest ones. Everything that needs no `<cmath>` is
`constexpr`, so matrices can be derived at compile time.

## Vectors

aest::math::Vector `<T, Size>` has 1 to 4 components, read and written
through `x()`, `y()`, `z()` and `w()` as its size allows, as `aest.colors`
reads `red()`, or as `v[i]`: `v.x() += 1`. Every component starts at 0. The
aliases name the size and take the element type:

| Alias     | Type           |
|-----------|----------------|
| `Vec2<T>` | `Vector<T, 2>` |
| `Vec3<T>` | `Vector<T, 3>` |
| `Vec4<T>` | `Vector<T, 4>` |

A vector of 1 component has no alias: write `Vector<T, 1>`. Any element
type works: `Vec3<double>`, `Vec3<std::int32_t>`, `Vec2<bool>`.

```cpp
constexpr Vec3<float> position{1, 2, 3};
constexpr Vec4<float> point{position, 1};     // (1, 2, 3, 1)
constexpr Vec3 gray{0.5F};                    // (0.5, 0.5, 0.5)
constexpr Vec3<std::int32_t> cell{position};  // explicit conversion
constexpr Vec2<float> xy{point};              // explicit truncation
```

The constructors follow GLSL: one scalar for every component, all
components, or smaller vectors and scalars that add up to the size.
Conversions to another element type or a smaller size are `explicit`.

@note A bare `Vec3` deduces the element type from the arguments, so
`Vec3 v{1, 2, 3}` is a `Vec3<int>`: write `Vec3<float>` for `float`.

The operators are component-wise and found by argument-dependent lookup:

- `+ - * /` between vectors of the same type, or with a scalar on either
  side; unary `+` and `-`; the compound assignments; `++` and `--`.
- On integer vectors also `%`, `& | ^ << >>`, `~` and their compound forms.
- On boolean vectors `&&` and `||`, evaluating both sides.
- `==` and `!=` compare whole vectors.

The arithmetic operators accept integer and floating-point elements, but
not `bool`; the aest::math::Arithmetic and aest::math::Integer concepts
check them.

A vector is a contiguous range of its components, stored as an array, so
ranged-for, the standard algorithms and `std::span` work on it, in
`constexpr` code too:

```cpp
Vec4<float> v{4, 1, 3, 2};
for (float& c : v)
    c *= 2;            // writes the components
std::ranges::sort(v);  // (2, 4, 6, 8)
const float largest = std::ranges::max(v);
const std::span<const float, 4> view{v.data(), 4};
```

The iterator is a plain pointer, so, as with `std::array`, it must not
outlive the vector.

Structured bindings take a vector apart, as they do a `std::array`; bound
by reference, they write through. Points, directions, normals and
quaternions bind the same way, a quaternion in memory order, `w` last:

```cpp
const auto [x, y, z] = position;
auto& [r, g, b, a] = color;              // a Vec4<float>, written through
a = 1;
const auto [qx, qy, qz, qw] = rotation;
```

## Swizzles

A swizzle reads 2 to 4 components in any order, repeated or not, as GLSL's
`v.zyx`. It is written `swizzle<2, 1, 0>(v)`, or `v.swizzle<2, 1, 0>()` on
a vector. The free function works on any vector-like type, and in generic
code it needs no `.template`.

The namespace aest::math::letters also names the indices as in GLSL:
`X` to `W`, `R` to `A` and `S` to `Q`, so `swizzle<B, G, R>(color)`. They
live apart so that `using namespace aest::math;` brings no single-letter
names along; opt in with `using namespace aest::math::letters;`.

Each letter is an aest::math::ComponentIndex, an index carried in its
type, so the member also takes them as arguments: `v.swizzle(B, G, R)`
is the same swizzle as `v.swizzle<B, G, R>()`. In generic code, where the
type of `v` depends on a template parameter, the member template needs
`v.template swizzle<...>()`; the member with letter arguments does not,
nor does the free `swizzle<B, G, R>(v)`. The examples below use the
letters:

```cpp
constexpr Vec4<float> color{1, 2, 3, 4};
constexpr Vec3 bgr = color.swizzle<B,G,R>();    // (3, 2, 1), a copy
constexpr Vec4 wide = swizzle<X,Y,X,Y>(color);  // (1, 2, 1, 2)

Vec4<float> v{1, 2, 3, 4};
v.swizzle<X,Z>() = Vec2<float>{9, 8};      // v = (9, 2, 8, 4)
swizzle<X, Y>(v) = swizzle<Y,X>(v);        // swap: (2, 9, 8, 4)
v.swizzle<Z,W>() *= 2;                     // (2, 9, 16, 8)
const Vec2 scaled = v.swizzle<X,Y>() * 2;  // views work in every operation
v.swizzle(W, X) = Vec2<float>{0, 1};       // letter arguments: (1, 9, 16, 0)
```

On a non-const vector, a swizzle whose components are all different
returns an aest::math::Swizzle. It is a view that writes through to the
vector and reads as a vector, so it works in every operation and takes
every assignment, compound or not, and `++`/`--`. Anything else returns a
copy: a const vector, a temporary such as `make().swizzle<X,Y>()`, or
repeated components such as `swizzle<X,X>(v)`. To keep the values, copy
a view into a vector: `auto` keeps the view, which must not outlive its
vector.

A view is a range too, in its own order, and writes through:
`for (float& c : v.swizzle<Z, X>()) c = 0;` clears `z` and `x`, and
`std::ranges::fill(v.swizzle<Y, W>(), 1.F)` sets `y` and `w`. Its
iterators point at the vector, so they stay valid after the view is gone.

## Vector-like types

Every vector operation, matrix products included, accepts an
aest::math::Vector or a swizzle view of one, which the
aest::math::VectorLike concept checks. Results are always an
aest::math::Vector. Other vector types are not accepted: convert them
into an aest::math::Vector first.

## Matrices

aest::math::Matrix `<T, Rows, Columns>` has 2 to 4 rows and columns,
stored column-major as in GLSL: `m[c]` is column `c` as a vector, and
`m[c][r]` or `m(r, c)` is the element at row `r` of it. Its bytes are the
columns one after the other, so a matrix copies to a GPU buffer as is.

The aliases name the columns first, as GLM does: `Mat2x3<T>` has 2 columns
and 3 rows, so it is `Matrix<T, 3, 2>`.

| Alias                  | Type              |
|------------------------|-------------------|
| `Mat2<T>`, `Mat2x2<T>` | `Matrix<T, 2, 2>` |
| `Mat3<T>`, `Mat3x3<T>` | `Matrix<T, 3, 3>` |
| `Mat4<T>`, `Mat4x4<T>` | `Matrix<T, 4, 4>` |
| `MatCxR<T>`            | `Matrix<T, R, C>` |

```cpp
constexpr Mat3 identity = Mat3<float>::identity();             // 1 on the diagonal
constexpr Mat3<float> doubled{2};                              // 2 on the diagonal
constexpr Mat2 columns{Vec2<float>{1, 2}, Vec2<float>{3, 4}};  // columns (1, 2), (3, 4)
constexpr Mat2<float> scalars{1, 2, 3, 4};                     // same, listed column-major
constexpr Mat2 rows = Mat2<float>::from_rows({1, 3}, {2, 4});  // same, written as on paper
constexpr Mat4<float> widened{identity};                       // the rest from the identity
```

Vectors are columns: `m * v` transforms `v`, and `a * b` applies `b` first.
`v * m` multiplies a row vector, as in GLSL. Matrices add, subtract and
negate element-wise, and take a scalar on either side of `+ - * /`.

A matrix is a contiguous range of its columns, as `m[c]` indexes them:
`for (Vec4<float>& column : m)` visits each column as a vector, and
`std::span<const Vec4<float>, 4>{m.begin(), 4}` views them.

## Memory layout

Vectors, matrices and quaternions are tightly packed, trivially copyable
and standard-layout, with the bytes of GLM's types: `Vec3<float>` is 12 bytes,
`x, y, z`; a matrix is its columns one after another; a quaternion is
`x, y, z, w`. The standard tools copy them to and from memory, and an
explicit constructor reads a `std::span` of the right size, as stored:

```cpp
std::memcpy(mapped, &model, sizeof model);   // into a GPU buffer
glUniform3fv(location, 1, position.data());  // a vector or quaternion
glUniformMatrix4fv(location, 1, GL_FALSE, reinterpret_cast<const float*>(&model));
const auto bytes = std::as_bytes(std::span{&model, 1});

const Mat4 loaded{std::span<const float, 16>{file.data(), 16}}; // column-major
const Vec3<float> position{node.translation};  // std::array<float, 3>
const Quat<float> rotation{node.rotation};     // x, y, z, w, as glTF
```

The span's size is part of its type, so a wrong size does not compile; a
pointer or a dynamic span becomes one with `std::span<const float, 16>{p,
16}`. The quaternion's span is in memory order, `w` last, unlike its
constructor from components, which takes `w` first.

## Hashing

`std::hash` takes vectors, matrices and quaternions, so they key
`std::unordered_map` and `std::unordered_set`, as grid cells or tiles do:

```cpp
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
std::println("{}", Vec3<float>{1, 2.5f, -3});  // (1, 2.5, -3)
std::println("{:.2f}", point(p) | model);      // (1.00, 2.00, 3.00)
std::println("{:x}", Vec2<std::uint8_t>{255, 16}); // (ff, 10)
std::println("{}", Quat<float>::identity());             // (1, 0, 0, 0): w first, as the constructor
```

A dual quaternion writes its two parts as quaternions,
`((1, 0, 0, 0), (0, 1, 0, 0))`, and a matrix its columns, as GLM's
`to_string` does: `((1, 0), (0, 1))`.

## GLSL functions

The GLSL functions apply component by component to any vector-like
value, and a vector result is always an aest::math::Vector.

A function that does what a `std` one does has its name and its domain,
and takes vectors only: for scalars, call the `std` one. That covers abs(),
min(), max(), clamp(), lerp() (GLSL `mix`), floor(), round(), fma(),
isnan() and the rest of `<cmath>`, and popcount(), rotl(), rotr(),
has_single_bit(), bit_ceil() and bit_floor() of `<bit>`, which take
unsigned elements only, as `<bit>` does. The exponential, trigonometric,
reciprocal and geometric functions take vectors only too.

The functions `std` lacks take scalars as well: sign(), fract(), mod(),
step(), smoothstep(), round_even(), the `bool` mix(), the bit casts,
radians() and degrees(), and the relational, epsilon, integer, bitfield
and rounding functions.

```cpp
constexpr Vec3 c  = clamp(Vec3<float>{-1, 0.5f, 2}, 0, 1);                 // (0, 0.5, 1)
constexpr Vec2 m  = lerp(Vec2<float>{0, 10}, Vec2<float>{10, 20}, 0.25f);  // (2.5, 12.5)
constexpr float e = aest::math::smoothstep(0.f, 1.f, 0.5f);                // 0.5
const Vec2 s      = sin(radians(Vec2<float>{90, 180}));                    // (1, 0)
```

Arguments follow GLSL's genType: floor() and the other floating-point
functions take `float` and `double` elements, abs(), min() and the like
also integers. Where GLSL takes a scalar for a vector argument,
such as the bounds of `clamp(v, 0, 1)` or the edge of `step(0.5f, v)`, any
arithmetic scalar but `bool` works, converted to the element type; a vector
never stands in for a scalar.

| Partition | Functions | `constexpr` |
|-----------|-----------|-------------|
| `:common` | abs, sign, min, max (also of 3 or more values), clamp, lerp, mix, step, smoothstep, isnan, isinf, float_bits_to_int/uint, int/uint_bits_to_float | Yes |
| `:common` | floor, trunc, round, round_even, ceil, fract, mod, modf, fma, frexp, ldexp | No |
| `:exponential` | pow, exp, log, exp2, log2, sqrt, inverse_sqrt | No |
| `:trigonometric` | radians, degrees | Yes |
| `:trigonometric` | sin, cos, tan, asin, acos, atan (also atan(y, x)), sinh, cosh, tanh, asinh, acosh, atanh | No |
| `:geometric` | dot, cross (also 2D, a scalar), length2, distance2, face_forward, reflect | Yes |
| `:geometric` | length, distance, normalize, refract | No |
| `:relational` | less_than(_equal), greater_than(_equal), equal, not_equal, any, all, logical_not | Yes |
| `:epsilon` | epsilon_equal, epsilon_not_equal, next_float, prev_float, float_distance | Yes |
| `:reciprocal` | sec, csc, cot, asec, acsc, acot, sech, csch, coth, asech, acsch, acoth | No |
| `:integer` | uadd_carry, usub_borrow, umul_extended, imul_extended, bitfield_extract, bitfield_insert, bitfield_reverse, popcount, find_lsb, find_msb | Yes |
| `:bitfield` | mask, rotl, rotr, bitfield_fill_one/zero, bitfield_interleave, bitfield_deinterleave | Yes |
| `:round` | has_single_bit, bit_ceil, bit_floor, round_power_of_two, is_multiple, and ceil/floor/round_multiple of integers | Yes |
| `:round` | ceil/floor/round_multiple of floating-point numbers | No |

The functions without `constexpr` call `<cmath>`, which is constexpr in
C++26 but not yet on every supported compiler. `mix` with a `bool` selector picks components, for any
element type: `mix(a, b, Vec3<bool>{true, false, true})`.

The integer functions follow GLSL: find_lsb() and find_msb() return -1
when no bit qualifies, and a signed bitfield_extract() copies the top bit
of the field up. The extended arithmetic returns the low half and writes
the rest to an output argument:

```cpp
Vec2<std::uint32_t> carry;
const Vec2 sum           = uadd_carry(a, b, carry);                         // a + b, mod 2^32
const std::uint64_t code = bitfield_interleave(Vec2<std::uint32_t>{x, y});  // Morton code
```

round_power_of_two() and the multiples round signed values by magnitude
and keep the sign; the multiple must be positive. round_multiple() goes halfway away
from zero, round_power_of_two() to the smaller power.

Calls on vectors find the functions by argument-dependent lookup. Calls
on scalars need the namespace, `aest::math::sign(-1.f)`: scalars have no
associated namespace.

### Vector members

For chaining, aest::math::Vector also has the members `length()`,
`length2()`, `normalize()` and `map(f)`, each calling the free function of
the same name:

```cpp
const Vec3 unit = (target - eye).normalize();
const Vec3 lit = normal.map([](float c) { return c > 0; });
```

aest::math::map() applies a function to each component; the element type
of the result is what the function returns. Swizzle views have no
members: call the free functions on them,
`length(swizzle<X, Y>(v))`.

@note GLM's `v.length()` counts the components; here it is the Euclidean
length, as `length(v)`.

### Comparisons

The C++ `==` and `!=` compare whole vectors and give one `bool`. The GLSL
comparisons work component by component and give a `bool` vector, which
any(), all() and logical_not() (GLSL `not`, a C++ keyword) take:

```cpp
constexpr Vec3 below = less_than(Vec3<float>{1, 5, 2}, Vec3<float>{3}); // (true, false, true)
static_assert(any(below) && !all(below));
```

The plain comparisons take vectors only, as in GLSL. equal() and
not_equal() also take a tolerance, `|x - y| <= epsilon`, or a number of
ULPs, as `std::int32_t`, and then also scalars. epsilon_equal() is GLM's
older form with a strict `<`. A scalar tolerance or ULP count applies to
every component; a vector gives one per component:

```cpp
static_assert(all(equal(Vec2<float>{1, 2}, Vec2<float>{1.1f, 2}, 0.25f)));  // tolerance
static_assert(aest::math::equal(1.f, aest::math::next_float(1.f, 2), 4)); // ULPs
```

next_float() and prev_float() step through the representable numbers, and
float_distance() counts the steps between two of them, across zero too.
Everything here is `constexpr`: the ULP functions read the bits through
`std::bit_cast`.

## Packing

`:packing` turns vectors into the integers GPU formats store, and back.
pack_unorm(), pack_snorm() and pack_half() quantize each component into an
integer of the type you name; `std::bit_cast` turns the vector into a
word, since vectors are tightly packed:

```cpp
const auto bytes      = pack_unorm<std::uint8_t>(Vec4<float>{1, 0.5f, 0, 1}); // Vec4<std::uint8_t>{255, 128, 0, 255}
const auto halves     = pack_half(Vec4<float>{1, 2, 3, 4});    // Vec4<std::uint16_t>
const std::uint64_t w = std::bit_cast<std::uint64_t>(halves);  // RGBA16F
const Vec4 back       = unpack_half(halves);
```

GLSL's own functions pack into one word, the first component in the
lowest bits, and so do GLM's layouts:

| Functions | Word |
|-----------|------|
| pack_unorm4x8, pack_snorm4x8 | 4 bytes in a `std::uint32_t` |
| pack_unorm2x16, pack_snorm2x16, pack_half2x16 | 2 halves of a `std::uint32_t` |
| pack_unorm2x4, pack_unorm2x3_1x2 | `std::uint8_t` |
| pack_unorm4x4, pack_unorm1x5_1x6_1x5, pack_unorm3x5_1x1 | `std::uint16_t` |
| pack_unorm3x10_1x2, pack_snorm3x10_1x2, pack_u3x10_1x2, pack_i3x10_1x2 | 10-10-10-2 bits of a `std::uint32_t` |
| pack_f2x11_1x10 | 11-, 11- and 10-bit unsigned floats, `B10G11R11_UFLOAT` |
| pack_f3x9_e1x5 | 9-bit mantissas and a shared exponent, `E5B9G9R9_UFLOAT` |

Each has its unpack_ counterpart. Quantizing clamps to the normalized
range and rounds halfway away from zero, as GLSL specifies; NaN packs to
0. The floating-point formats round to nearest even. The integer type of
pack_unorm() must have fewer bits than the significand, so `std::uint32_t`
takes `double`. All of them are `constexpr`.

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

## Constants

The constants of GLM's `gtc/constants` are variable templates, `float` by
default: `PI<>`, `PI<double>`, `TWO_PI<>`, `HALF_PI<>`, `E<>`,
`GOLDEN_RATIO<>`, `EPSILON<>` (the machine epsilon) and the others listed
in `:constants`. They are correctly rounded wherever `<numbers>` provides
the value or a power-of-2 multiple of it.

## Matrix functions

| Function | Does | Sizes |
|----------|------|-------|
| aest::math::transpose() | Swap rows and columns | Any |
| aest::math::diagonal() | Square matrix with a vector-like value on its diagonal | Any |
| aest::math::determinant() | Determinant: by cofactors up to 3×3, by Laplace expansion on 2×2 minors for 4×4 | 2×2 to 4×4 |
| aest::math::inverse() | Inverse, through the adjugate; floating-point only | 2×2 to 4×4 |
| aest::math::affine_inverse() | Inverse of an affine transform: the linear part inverted, the translation moved through it | 3×3 (2D), 4×4 (3D) |
| aest::math::inverse_transpose() | `transpose(inverse(m))`, the matrix for normals | 2×2 to 4×4 |
| aest::math::adjugate() | The transpose of the cofactors, defined for singular and integer matrices too | 2×2 to 4×4 |
| aest::math::matrix_cross() | The matrix of the cross product: `matrix_cross(a) * b == cross(a, b)`; `matrix_cross<4>(a)` pads it to 4×4 | 3×3, 4×4 |
| aest::math::outer_product() | `column * row`, element `(i, j)` = `c[i] * r[j]` | Any |
| aest::math::matrix_comp_mult() | Element-wise product; `*` is the matrix product | Any |
| aest::math::row(), aest::math::column() | Read a row or column, or return a copy with one replaced | Any |
| aest::math::equal(), aest::math::not_equal() | Compare column by column, exactly, within a tolerance or a number of ULPs, giving one `bool` per column | Any |

All are `constexpr`. `==` compares whole matrices; equal() gives a `bool`
vector with one component per column, as GLM's `ext/matrix_relational`:

```cpp
static_assert(all(equal(Mat4<float>{1}, inverse(Mat4<float>{1}), 1e-6f)));
```

## Transforms

Transforms form a pipeline that reads in the order it applies: `x | a | b`
applies `a`, then `b`.

```cpp
using namespace aest::math; // radians() takes a scalar, which brings no namespace

const Vec3<float> position{1, 0, 0};
const auto model  = rotate(radians(90.f), 0, 1, 0) | translate(0, 0, -5);
const Vec3 moved  = point(position) | model;        // turned, then moved
const Vec3 back   = point(moved) | inverse(model);  // exact, no 4x4 inverse
const Mat4 matrix = model.matrix();                 // one matrix for the GPU
```

A vector says what it stands for, since transforms treat each kind
differently. A plain `Vec3` in a pipeline does not compile, so the choice
is never silent:

| Kind | Translation | Rotation, scale | Shear, non-uniform scale |
|------|-------------|-----------------|--------------------------|
| point() | moves it | applies | applies |
| direction() | leaves it | applies | applies |
| normal() | leaves it | applies | inverse transpose, not renormalized |

A `Vec4` (or a `Vec3` in 2D) passes through as homogeneous coordinates,
following its `w`. The kind is kept through a chain, so `point(p) | model`
is an aest::math::Point. Each kind derives from aest::math::Vector, so it
is a vector, with `x()`, `y()`, `z()`, swizzles and iteration, and works wherever
one does:

```cpp
const auto eye = point(Vec3<float>{0, 0, 5}) | model;   // a Point<float, 3>
const float height = eye.y;
const Vec3<float> copy{eye};
const Point<float, 3> origin{0, 0, 0};            // the vector constructors
```

Arithmetic on a kind gives a plain vector, which no longer pipes, and a
plain vector becomes a kind only through point(), direction() or normal(),
or the explicit constructor. A 3D kind is never read as 2D homogeneous
coordinates, though it is a `Vec3`.

| Stage | Built by | `constexpr` |
|-------|----------|-------------|
| aest::math::Translation | translate(), 2D or 3D | Yes |
| aest::math::Scaling | scale(), per axis | Yes |
| aest::math::Rotation | rotate(angle) in 2D, rotate(angle, axis) in 3D | No: sin and cos |
| aest::math::Affine | shear() in 2D or 3D, about a point that stays in place; affine(m) for a matrix known to be affine | Yes |
| aest::math::Affine | flatten(normal), projecting onto the line or plane through the origin across it; mirror(normal), reflecting across it | No: normalizes |
| aest::math::Homogeneous | any matrix in a chain, such as a projection: points divide by `w` | Yes |
| aest::math::Chain | `a \| b` | As its stages |
| The inverse of any of them | inverse(stage): `point(p) \| inverse(model)` | As its stages |

translate(), scale(), the 3D rotate(), the 2D shear(), flatten() and
mirror() also take the components of their vectors: `translate(0, 0, radius)`,
`scale(2, 1, 1)`, `rotate(angle, 0, 1, 0)`, `shear(px, py, lambdaX,
lambdaY)`, `mirror(0, 1, 0)`. Their element type is `float`, or `double`
when a component is one; name it for another, `translate<std::int32_t>(1, 2,
3)` for an integer stage. rotate() takes the type of its angle.

A chain keeps each stage, so it applies, inverts and folds each by its own
rule: inverse() undoes the steps exactly, in reverse order, where
`inverse(m)` on a matrix takes the general inverse; `.matrix()` folds the
chain into one 3x3 or 4x4 matrix, and `.normal_matrix()` gives the matrix
for normals that shaders take. Matrices join chains on either side,
`point(p) | model | view | projection`, and two matrices chain into their
product, `view | projection == projection * view`.

A chain built once costs about what a matrix does per point, 15% more as
the stages run one after another; for many points, fold it once with
`.matrix()`. Build a rotation outside the loop: rotate() pays sin and cos.

@note `p | t == q` parses as `p | (t == q)`, which does not compile: write
`(p | t) == q`.

A stage of your own joins chains when it satisfies
aest::math::TransformStage: it names its `ValueType` and `DIMENSION`, and
moves a point, a direction, a normal and homogeneous coordinates. To be
inverted, it also provides `.inverse()`, which inverse() calls; affine
stages fold faster when they also provide `.affine()` and `.after()`, as
aest::math::AffineStage describes.

The tags that choose the conventions of the projections live here too, and
look_at() builds the view matrix of a camera at `eye` looking at `center`.

## Quaternions

aest::math::Quaternion `<T>` is `w + xi + yj + zk`; a unit one is a
rotation, and `Quat<T>` is its alias. Like vectors and matrices it starts at zero, and
`Quat<float>::identity()` is the rotation that does nothing. The constructor takes
`w` first, as the notation writes it; the components are stored `x, y, z, w`,
as in GLM and glTF, so a quaternion copies to a GPU buffer as a `vec4`.

```cpp
using namespace aest::math; // radians() takes a scalar, which brings no namespace

const Quat<float> swing  = angle_axis(radians(90.f), Vec3<float>{0, 1, 0});
const Quat<float> tilt   = angle_axis(radians(-30.f), Vec3<float>{1, 0, 0});
const Quat<float> both   = tilt | swing;                    // tilt, then swing: still a quaternion
const Vec3 moved         = point(p) | translate(t) | both;  // a rotation stage in any chain
const Vec3 turned        = both * v;                        // or rotate a vector directly
const Quat<float> middle = slerp(Quat<float>::identity(), both, 0.5f);
```

A quaternion is a transform stage, so it rotates points, directions and
normals in a pipeline, folds into `.matrix()`, and inverts with inverse().
The product `a * b` applies `b` first; the pipe `a | b` applies `a` first
and gives the quaternion `b * a`. `q * v` rotates a vector too.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `*`, `+`, `-`, `/`, `==` | Hamilton product, coefficient-wise sum, difference and scaling, exact comparison | Yes |
| dot(), length2(), conjugate(), inverse() | As for vectors; inverse() is `conjugate() / length2()` | Yes |
| length(), normalize() | normalize() of zero gives the identity, as in GLM | No |
| `.basis()`, `.matrix()` | The 3x3 rotation matrix; the 4x4 one | Yes |
| `Quat<float>::from_matrix(m)`, `Quat<float>::from_euler<Y, X, Z>(a, b, c)` | From a rotation matrix; from Euler angles in any order (see below) | No |
| angle_axis(), look_rotation() | About an axis of any length; turning the forward axis to a direction | No |
| angle(), axis(), `euler_angles<Y, X, Z>(q)`, pitch(), yaw(), roll() | Take a rotation apart | No |
| slerp(), nlerp() | Interpolate along the shorter arc; slerp() also takes a spin count | No |
| equal(), not_equal() | Compare coefficient by coefficient, exactly or within a tolerance | Yes |

slerp() turns at constant speed; nlerp() is cheaper, as smooth, and lands
on the same ends and middle, but moves faster around the middle.
`examples/orbit.cpp` orbits a camera with slerp().

## Dual quaternions

aest::math::DualQuaternion `<T>` is a rigid transform, a rotation then a
translation, as two quaternions: `real`, the rotation, and `dual`, half the
translation times the rotation, and `DualQuat<T>` is its alias. Like quaternions it starts
at zero, and `DualQuat<float>::identity()` does nothing.

```cpp
const DualQuat<float> bone{rotation, translation};  // turns by rotation, then moves
const Vec3 moved = point(p) | bone;                 // == point(p) | rotation | translate(translation)
const DualQuat<float> both = parent * bone;         // bone first, as for quaternions
const DualQuat<float> skin = dlb<float>(bones, weights); // blend a vertex's bones
```

It is a transform stage: it turns and moves points, turns directions and
normals, folds into `.matrix()`, and inverts with inverse(). Blends of
dual quaternions stay rigid, where blended matrices shrink a joint, which
makes them the transform of dual quaternion skinning. `.columns()` gives the
2x4 matrix skinning shaders take, and the constructor from a `Mat2x4`
reads one back.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `*`, `+`, `-`, `/`, `==`, `\|` | Product (the right one applies first), part-wise sum, difference and scaling, exact comparison; `a \| b` is `b * a` | Yes |
| `dq * p` | Turns and moves a point, as `point(p) \| dq` | Yes |
| `.translation()`, `.columns()`, `.matrix()` | The translation; the 2x4 matrix of the parts; the 4x4 transform | Yes |
| inverse() | The transform that undoes it | Yes |
| `DualQuat<float>::from_matrix(m)` | From a 4x4 rotation and translation | No |
| normalize() | Both parts divided by the length of the real one | No |
| nlerp(), dlb() | Normalized blend of two, along the shorter arc; of many, with weights | No |

## Euler angles

An order of Euler angles is a list of axes, the swizzle index constants
`X`, `Y` and `Z` from `aest::math::letters`. The rotations turn about the
fixed world axes in the listed order, as the pipeline reads, so
`rotate<Y, X, Z>(a, b, c)` is `rotate(a, y) | rotate(b, x) | rotate(c, z)`.
The arguments follow the axes. The same orientation, turned about the
object's own axes instead, lists them in reverse.

```cpp
using namespace aest::math::letters;

const auto turn     = rotate<Y, X, Z>(yaw, pitch, roll);         // a Rotation stage
const Mat4 m        = turn.matrix();
const Quat<float> q = Quat<float>::from_euler<Y, X, Z>(yaw, pitch, roll);
const Vec3 back     = euler_angles<Y, X, Z>(m);                 // (yaw, pitch, roll); also from q
```

Any of the twelve orders of three axes works: the Tait-Bryan ones, three
different axes such as `<X, Y, Z>`, and the proper Euler ones, the first
axis again last, such as `<Z, X, Z>`. rotate() and `from_euler()` also take
one or two axes. aest::math::EulerOrder rejects a list with an axis next to
itself. euler_angles() returns the middle angle in [-pi/2, pi/2] for
Tait-Bryan orders and in [0, pi] for proper ones; in gimbal lock, where the
first and last axes line up, only their sum is fixed.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `rotate<A, B, C>(a, b, c)` | The rotation stage of Euler angles | No |
| `Quat<float>::from_euler<A, B, C>(a, b, c)` | The same rotation as a quaternion | No |
| `euler_angles<A, B, C>(m)` | The angles of a 3x3 or 4x4 matrix or a quaternion | No |

## Angles and rotations

Unlike GLM, these take vectors of any length, except slerp(), whose inputs
are directions on the unit sphere.

| Function | Does | `constexpr` |
|----------|------|-------------|
| angle() | The angle between two vectors, 0 to pi, accurate near both | No |
| oriented_angle() | The signed angle, in 2D, or in 3D about a reference axis | No |
| rotation() | The shortest rotation from one direction to another, a quaternion | No |
| axis_angle() | The axis and the angle, 0 to pi, of a rotation matrix | No |
| interpolate() | Between two rigid 4x4 transforms: slerp() and a linear translation | No |
| slerp() | Between two unit vectors, at a steady turn | No |
| proj(), perp() | The part of a vector along another, and the part across it | Yes |
| orthonormalize() | One step of Gram-Schmidt; on a 3x3 matrix, all of it | No |

## Intersections

aest::math::Ray, aest::math::Line, aest::math::Segment, aest::math::Plane
and aest::math::Sphere are aggregates in 3D by default, or 2D as
`Ray<float, 2>`; aest::math::Triangle is 3D. `Ray<float>`, `Plane<double>` and the like
fix the element type. A ray and a line are `origin + t * direction`, `t >= 0`
for a ray; the direction needs no unit length, and the parameters `t` the
functions return are distances only when it has one. A plane holds the
points `p` with `dot(normal, p) == distance`; `Plane<float>::through(point, normal)`
builds one.

```cpp
const Ray<float> ray{eye, direction};
if (const auto hit = intersect(ray, Triangle<float>{a, b, c}))
    shade(ray.at(hit->distance), hit->barycentric);   // u and v weigh b and c
if (const auto t = intersect(ray, Sphere<float>{center, radius}))
    hits.push_back(*t);
```

| Function | Does | `constexpr` |
|----------|------|-------------|
| `intersect(ray, plane)`, `intersect(line, plane)` | The parameter `t` of the hit, or nothing | Yes |
| `intersect(ray, sphere)` | The first `t >= 0`, where it leaves when the ray starts inside | No |
| `intersect(line, sphere)` | aest::math::SphereHits: the `entry` and `exit` parameters | No |
| `intersect(ray, triangle)`, `intersect(line, triangle)` | aest::math::TriangleHit: the parameter and the barycentric coordinates, from either side | Yes |
| closest_point() | The point of a line, ray, segment or plane nearest another | Yes |
| triangle_normal() | The unit normal, facing the side the corners turn counterclockwise from | No |

## Decomposition

decompose() takes a 4x4 transform apart into an
aest::math::Decomposition: `perspective * translation * rotation * skew *
scale`, applied right to left, with the rotation as a quaternion and a
negative scale for a mirror image. It returns nothing for a singular
matrix. `.matrix()` puts the parts back together, so parts can change in
between:

```cpp
if (auto parts = decompose(model))
{
    parts->rotation = slerp(parts->rotation, target, 0.5f);
    model           = parts->matrix();
}
```

The matrix comes back divided by its element (3, 3), the same transform in
homogeneous coordinates. For a transform with no skew or perspective, the
parts also make a pipeline: `scale(s) | rotation | translate(t)`.

## Splines

Each cubic curve is a free function on scalars or vector-like values of
floating-point elements, and a small aggregate that keeps the control points:

```cpp
const Vec3 p = catmull_rom(p0, p1, p2, p3, t);  // from p1 at 0 to p2 at 1
constexpr CatmullRom path{p0, p1, p2, p3};      // CatmullRom<Vec3<float>>
const Vec3 q = path(0.5f);
const float h = hermite(0.f, 1.f, 1.f, 0.f, t);  // point, tangent, point, tangent
```

| Function | Type | Curve |
|----------|------|-------|
| catmull_rom() | aest::math::CatmullRom | Through the middle two points, tangents from the neighbours |
| hermite() | aest::math::Hermite | Between two points with given tangents |
| bezier() | aest::math::Bezier | From the first point to the last, pulled toward the middle two |
| cubic() | aest::math::Cubic | The polynomial `a t^3 + b t^2 + c t + d` |

All are `constexpr`. The types take scalars or aest::math::Vector, as
aest::math::CurveValue describes; the functions also take swizzles.

## Components and norms

The `:misc` partition sums the components and measures vectors by other
norms than the Euclidean one:

| Function | Does | `constexpr` |
|----------|------|-------------|
| sum(), product() | The sum and the product of the components | Yes |
| l1_norm(), linf_norm() | The taxicab length, and the largest magnitude | Yes |
| l2_norm(), `lx_norm<P>()` | The Euclidean length, as length(); the Lp norm for an integer `P` | No |
| polar(), euclidean() | Latitude, longitude and distance of a 3D point; back from them, or from the angles alone to the unit sphere | No |

The smallest and largest components are `std::ranges::min(v)` and
`std::ranges::max(v)`: vectors and swizzles are ranges.

## Projections

The projections take the conventions of view and clip space as template
arguments, the handedness then the depth range:

| Tag | Means | APIs |
|-----|-------|------|
| aest::math::RightHanded (default) | The camera looks down -z | OpenGL, Vulkan with GLM |
| aest::math::LeftHanded | The camera looks down +z | Direct3D |
| aest::math::ZeroToOne (default) | Depth 0 at the near plane, 1 at the far | Vulkan, Direct3D, Metal, WebGPU |
| aest::math::NegativeOneToOne | Depth -1 to 1 | OpenGL |
| aest::math::ReversedZ | Depth 1 at the near plane, 0 at the far | Any 0-to-1 API, with a float depth buffer |

```cpp
using namespace aest::math; // the projections take scalars

const Mat4 vulkan  = perspective(radians(60.f), 16.f / 9, 0.1f, 100);
const Mat4 opengl  = perspective<RightHanded, NegativeOneToOne>(radians(60.f), 16.f / 9, 0.1f, 100);
const Mat4 reverse = infinite_perspective<RightHanded, ReversedZ>(radians(60.f), 16.f / 9, 0.1f);
```

Reversed Z, with a greater-than depth test, spreads the precision of a
floating-point depth buffer evenly over the distance, and with
infinite_perspective() it needs no far plane at all.

@note GLM defaults to depth -1 to 1, OpenGL's; aest defaults to 0 to 1.
Code ported from GLM for OpenGL wants `NegativeOneToOne`.

Where GLM spells the convention in the name, `perspectiveRH_NO`, aest
takes it as template arguments, `perspective<RightHanded, NegativeOneToOne>()`;
the defaults fill in what is left out. The planes are named `nearPlane` and `farPlane`, since `near`
and `far` are macros in `<windows.h>`. Scalars after the first convert to
its type: `ortho(0.f, 800, 600, 0)`.

| Function | Does | `constexpr` |
|----------|------|-------------|
| aest::math::ortho() | Orthographic box; with 4 arguments, 2D | Yes |
| aest::math::frustum() | Perspective from the edges of the near plane | Yes |
| aest::math::perspective(), aest::math::perspective_fov() | Symmetric perspective from the field of view | No |
| aest::math::infinite_perspective(), aest::math::tweaked_infinite_perspective() | Perspective without a far plane | No |
| aest::math::project(), aest::math::un_project() | Object space to window coordinates and back | Yes |
| aest::math::pick_matrix() | Restrict drawing to a region of the viewport | Yes |

`examples/camera.cpp` builds a model-view-projection matrix and projects a
point to the window and back.
