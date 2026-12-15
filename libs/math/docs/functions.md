# Functions {#math_functions}

The GLSL and GLM functions on scalars, vectors and matrices.

## GLSL functions

The GLSL functions apply component by component to any vector-like value,
and a vector result is always an @math{Vector}.

A function that does what a `std` one does has its name and its domain, and
takes vectors only: for scalars, call the `std` one. That covers
@math{abs}(), @math{min}(), @math{max}(), @math{clamp}(), @math{lerp}()
(GLSL `mix`), @math{floor}(), @math{round}(), @math{fma}(), @math{isnan}()
and the rest of `<cmath>`, and @math{popcount}(), @math{rotl}(),
@math{rotr}(), @math{has_single_bit}(), @math{bit_ceil}() and
@math{bit_floor}() of `<bit>`, which take unsigned elements only, as `<bit>`
does. The exponential, trigonometric and geometric functions take vectors
only too.

The functions `std` lacks take scalars as well: @math{sign}(),
@math{fract}(), @math{mod}(), @math{step}(), @math{smoothstep}(),
@math{round_even}(), the `bool` @math{mix}(), the bit casts,
@math{radians}() and @math{degrees}(), and the relational, epsilon, integer,
bitfield and rounding functions.

```cpp
using namespace aest::math;

constexpr Vec3 c  = clamp(Vec3{-1.F, 0.5F, 2.F}, 0, 1);              // (0, 0.5, 1)
constexpr Vec2 m  = lerp(Vec2{0.F, 10.F}, Vec2{10.F, 20.F}, 0.25F);  // (2.5, 12.5)
constexpr float e = smoothstep(0.F, 1.F, 0.5F);                      // 0.5
const Vec2 s      = sin(radians(Vec2{90.F, 180.F}));                 // (1, 0)
```

Arguments follow GLSL's genType: @math{floor}() and the other floating-point
functions take `float` and `double` elements, @math{abs}(), @math{min}() and
the like also integers. Where GLSL takes a scalar for a vector argument,
such as the bounds of `clamp(v, 0, 1)` or the edge of `step(0.5F, v)`, any
arithmetic scalar but `bool` works, converted to the element type; a vector
never stands in for a scalar.

| Partition | Functions | `constexpr` |
|-----------|-----------|-------------|
| `:common` | abs, sign, min, max (also of 3 or more values), clamp, lerp, mix, step, smoothstep, isnan, isinf, float_bits_to_int/uint, int/uint_bits_to_float | Yes |
| `:common` | floor, trunc, round, round_even, ceil, fract, mod, modf, fma, frexp, ldexp | No |
| `:exponential` | pow, exp, log, exp2, log2, sqrt, inverse_sqrt | No |
| `:trigonometric` | radians, degrees | Yes |
| `:trigonometric` | sin, cos, tan, asin, acos, atan (also atan(y, x)), sec, csc, cot, asec, acsc, acot, sinh, cosh, tanh, asinh, acosh, atanh, sech, csch, coth, asech, acsch, acoth | No |
| `:geometric` | dot, cross (also 2D, a scalar), length2, distance2, face_forward, reflect | Yes |
| `:geometric` | length, distance, normalize, refract | No |
| `:relational` | less_than(_equal), greater_than(_equal), equal, not_equal, any, all, logical_not | Yes |
| `:epsilon` | epsilon_equal, epsilon_not_equal, next_float, prev_float, float_distance | Yes |
| `:integer` | uadd_carry, usub_borrow, umul_extended, imul_extended, bitfield_extract, bitfield_insert, bitfield_reverse, popcount, find_lsb, find_msb | Yes |
| `:bitfield` | mask, rotl, rotr, bitfield_fill_one/zero, bitfield_interleave, bitfield_deinterleave | Yes |
| `:round` | has_single_bit, bit_ceil, bit_floor, round_power_of_two, is_multiple, and ceil/floor/round_multiple of integers | Yes |
| `:round` | ceil/floor/round_multiple of floating-point numbers | No |

The functions without `constexpr` call `<cmath>`, which is constexpr in
C++26 but not yet on every supported compiler. `mix` with a `bool` selector picks components, for any
element type: `mix(a, b, Vec3<bool>{true, false, true})`.

The integer functions follow GLSL: @math{find_lsb}() and @math{find_msb}()
return -1 when no bit qualifies, and a signed @math{bitfield_extract}()
copies the top bit of the field up. The extended arithmetic returns the low
half and writes the rest to an output argument:

```cpp
Vec2<std::uint32_t> carry;
const Vec2 total         = uadd_carry(a, b, carry);                         // a + b, mod 2^32
const std::uint64_t code = bitfield_interleave(Vec2<std::uint32_t>{x, y});  // Morton code
```

`examples/morton.cpp` sorts points along the Z-order curve by their Morton
codes, so that neighbors in space sit next to each other in memory.
Its interactive version, `examples/visual/morton.cpp`
(`-DAEST_BUILD_VISUAL_EXAMPLES=ON`), draws the curve and shows how few
contiguous runs of the sorted array hold the points in a box you drag.

@math{round_power_of_two}() and the multiples round signed values by
magnitude and keep the sign; the multiple must be positive.
@math{round_multiple}() goes halfway away from zero,
@math{round_power_of_two}() to the smaller power.

Calls on vectors find the functions by argument-dependent lookup. Calls on
scalars need the namespace, `aest::math::sign(-1.F)`, or the `using` directive
of the examples on this page: scalars have no associated namespace.

### Vector members

Vectors are measured and normalized by the free functions only, which take
swizzle views alike, `length(v.xy())`, and keep the kind of a direction or a
normal: `normalize(b - a)` of two points is a direction. For chaining,
@math{Vector} has the member `map(f)`, which calls @math{map}():

```cpp
const auto unit = normalize(target - eye);
const Vec3 lit  = facing.map([](float c) { return c > 0; });
```

@math{map}() applies a function to each component; the element type of the
result is what the function returns.

@note GLM's `v.length()` counts the components; @math{Vector} has no
`length()` member, and `v.size()` counts them.

### Comparisons

The C++ `==` and `!=` compare whole vectors and give one `bool`. The GLSL
comparisons work component by component and give a `bool` vector, which
@math{any}(), @math{all}() and @math{logical_not}() (GLSL `not`, a C++
keyword) take:

```cpp
constexpr Vec3 below = less_than(Vec3{1.F, 5.F, 2.F}, Vec3{3.F}); // (true, false, true)
static_assert(any(below) && !all(below));
```

The plain comparisons take vectors only, as in GLSL. @math{equal}() and
@math{not_equal}() also take a tolerance, `|x - y| <= epsilon`, or a number
of ULPs, as `std::int32_t`, and then also scalars. @math{epsilon_equal}() is
GLM's older form with a strict `<`. A scalar tolerance or ULP count applies
to every component; a vector gives one per component:

```cpp
static_assert(all(equal(Vec2{1.F, 2.F}, Vec2{1.1F, 2.F}, 0.25F)));  // tolerance
static_assert(equal(1.F, next_float(1.F, 2), 4));                   // ULPs
```

@math{next_float}() and @math{prev_float}() step through the representable
numbers, and @math{float_distance}() counts the steps between two of them,
across zero too. Everything here is `constexpr`: the ULP functions read the
bits through `std::bit_cast`.

## Packing

`:packing` turns vectors into the integers GPU formats store, and back.
@math{pack_unorm}(), @math{pack_snorm}() and @math{pack_half}() quantize
each component into an integer of the type you name; `std::bit_cast` turns
the vector into a word, since vectors are tightly packed:

```cpp
const auto bytes      = pack_unorm<std::uint8_t>(1.F, 0.5F, 0.F, 1.F); // Vec4<std::uint8_t>{255, 128, 0, 255}
const auto halves     = pack_half(1.F, 2.F, 3.F, 4.F);         // Vec4<std::uint16_t>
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

Each has its unpack_ counterpart. Quantizing clamps to the normalized range
and rounds halfway away from zero, as GLSL specifies; NaN packs to 0. The
floating-point formats round to nearest even. The integer type of
@math{pack_unorm}() must have fewer bits than the significand, so
`std::uint32_t` takes `double`. All of them are `constexpr`.

Each pack function also takes the components themselves, as the transform
stages do: `pack_unorm4x8(r, g, b, a)` is `pack_unorm4x8(Vec4{r, g, b, a})`,
and `pack_half(1.F, 2.F)` is `pack_half(Vec2{1.F, 2.F})`. Integers count as
`float`; the float-only functions reject `double`, as their vector forms do.
@math{pack_unorm}(), @math{pack_snorm}() and @math{pack_half}() take 2 to 4
components, since one is the scalar form.

`examples/vertex_packing.cpp` packs mesh vertices into 20 bytes, half-float
positions, 10-bit normals and 8-bit colors, and measures the round trip.

## Matrix functions

| Function | Does | Sizes |
|----------|------|-------|
| @math{transpose}() | Swap rows and columns | Any |
| @math{diagonal}() | Square matrix with a vector-like value on its diagonal | Any |
| @math{determinant}() | Determinant | 2×2 to 4×4 |
| @math{inverse}() | Inverse matrix; floating-point only | 2×2 to 4×4 |
| @math{affine_inverse}() | Inverse of an affine transform: the linear part inverted, the translation moved through it | 3×3 (2D), 4×4 (3D) |
| @math{inverse_transpose}() | `transpose(inverse(m))`, the matrix for normals | 2×2 to 4×4 |
| @math{adjugate}() | The transpose of the cofactors, defined for singular and integer matrices too | 2×2 to 4×4 |
| @math{matrix_cross}() | The matrix of the cross product: `matrix_cross(a) * b == cross(a, b)`; `matrix_cross<4>(a)` pads it to 4×4 | 3×3, 4×4 |
| @math{outer_product}() | `column * row`, element `(i, j)` = `c[i] * r[j]` | Any |
| @math{hadamard_product}() | Element-wise product; `*` is the matrix product | Any |
| @math{row}(), @math{column}() | Read a row or column, or return a copy with one replaced | Any |
| @math{equal}(), @math{not_equal}() | Compare column by column, exactly, within a tolerance or a number of ULPs, giving one `bool` per column | Any |

All are `constexpr`. `==` compares whole matrices; @math{equal}() gives a
`bool` vector with one component per column, as GLM's
`ext/matrix_relational`:

```cpp
static_assert(all(equal(Mat4{1.F}, inverse(Mat4{1.F}), 1e-6F)));
```

## Angles, projections and orthonormal bases

Unlike GLM, these take vectors of any length, except @math{slerp}(), whose
inputs are directions on the unit sphere.

| Function | Does | `constexpr` |
|----------|------|-------------|
| @math{angle}() | The angle between two vectors, 0 to pi, accurate near both | No |
| @math{signed_angle}() | The signed angle, in 2D, or in 3D about a reference axis | No |
| @math{slerp}() | Between two unit vectors, at a steady turn | No |
| @math{proj}(), @math{perp}() | The part of a vector along another, and the part across it | Yes |
| @math{orthonormalize}() | One step of Gram-Schmidt; on a 3x3 matrix, all of it | No |

## Components and norms

The `:norms` partition sums the components and measures vectors by other
norms than the Euclidean one; `:coordinates` converts to and from polar
coordinates:

| Function | Does | `constexpr` |
|----------|------|-------------|
| @math{sum}(), @math{product}() | The sum and the product of the components | Yes |
| @math{l1_norm}(), @math{linf_norm}() | The taxicab length, and the largest magnitude | Yes |
| @math{l2_norm}(), `lx_norm<P>()` | The Euclidean length, as @math{length}(); the Lp norm for an integer `P` | No |
| @math{polar}(), @math{euclidean}() | Angle and distance of a 2D point; latitude, longitude and distance of a 3D point; and back from them | No |
| @math{unit_sphere}() | The point on the unit sphere of a latitude and a longitude | No |

The smallest and largest components are `std::ranges::min(v)` and
`std::ranges::max(v)`: vectors and swizzles are ranges.
