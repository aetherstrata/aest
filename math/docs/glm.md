# Porting from GLM {#math_glm}

`aest.math` aims at parity with GLM's core, its GTC extensions and the GTX
extensions graphics code relies on. The names are GLM's in snake_case, and
the types follow GLM's layout byte for byte. This page lists what differs;
the rest carries over unchanged.

## Types

| GLM | aest | Notes |
|-----|------|-------|
| `glm::vec<N, T>` | aest::math::Vector `<T, N>` | Element type first, like `std::array` |
| `glm::vec3`, `glm::dvec3` | `Vec3f` or `Vec3<>`, `Vec3d` or `Vec3<double>` | Also `Vec1`, `Vec2`, `Vec4` |
| `glm::ivec3`, `glm::uvec3`, `glm::bvec3` | `Vec3<std::int32_t>`, `Vec3<std::uint32_t>`, `Vec3<bool>` | |
| `glm::u8vec4`, `glm::i16vec2` ... | `Vec4<std::uint8_t>`, `Vec2<std::int16_t>` ... | |
| `glm::mat<C, R, T>` | aest::math::Matrix `<T, R, C>` | Rows first, as in mathematical notation |
| `glm::mat4`, `glm::dmat4` | `Mat4f` or `Mat4<>`, `Mat4d` or `Mat4<double>` | |
| `glm::mat2x3` | `Mat2x3f` or `Mat2x3<>` | Same meaning: 2 columns, 3 rows |

## Construction and access

| GLM | aest | Notes |
|-----|------|-------|
| `glm::vec3 v;` | `Vec3f v;` | aest starts at 0; GLM leaves the components uninitialized |
| `glm::mat4 m;` | `Mat4f m;` | aest starts at 0; GLM leaves it uninitialized |
| `glm::mat4(1.0f)` | `Mat4f{1}` | The identity |
| `m[c][r]` | `m[c][r]` or `m(r, c)` | `m(r, c)` reads in mathematical order |
| - | `Mat3f::from_rows(r0, r1, r2)` | Writes a matrix as on paper |
| `v.length()` | - | The component count is the template argument `N` |
| `v.xy`, `v.bgr` | `swizzle<0, 1>(v)`, `v.swizzle<2, 1, 0>()` | Writable on non-const vectors; `swizzle<X, Y>(v)`, `swizzle<B, G, R>(v)` with `aest::math::letters` |
| `v.r`, `v.s` | `v.x`, `v[0]` | `x`, `y`, `z`, `w` are data members |

## Operators

The operators are the ones of GLSL and GLM. A scalar operand converts to
the element type, so `Vec3f{} * 2` works with an `int`. Integer vectors
have the bitwise operators; `bool` vectors have `&&` and `||`, which
evaluate both sides.

Unlike GLM, every operation also accepts swizzle views and any type
described by aest::math::VectorTraits, as Boost.QVM does.

## Functions

| GLM | aest |
|-----|------|
| `glm::roundEven`, `glm::inversesqrt` | aest::math::round_even(), aest::math::inverse_sqrt() |
| `glm::floatBitsToInt`, `glm::floatBitsToUint` | aest::math::float_bits_to_int(), aest::math::float_bits_to_uint() |
| `glm::intBitsToFloat`, `glm::uintBitsToFloat` | aest::math::int_bits_to_float(), aest::math::uint_bits_to_float() |
| Other GLSL common, exponential and trigonometric functions | Same name in aest::math; `constexpr` where they need no `<cmath>` |
| `glm::pi<float>()`, `glm::two_pi<double>()` ... | `PI<>`, `TWO_PI<double>` ...: variable templates, not functions |
| `glm::epsilon<float>()` | `EPSILON<>` |
| `glm::transpose` | aest::math::transpose() |
| `glm::determinant` (3×3) | aest::math::determinant() |
| `glm::inverse` (3×3) | aest::math::inverse() |
| `glm::diagonal3x3` (GTX) | aest::math::diagonal() |

## Left out on purpose

- Precision qualifiers (`lowp`, `mediump`, `highp`) and the `GLM_FORCE_*`
  macros: macros do not cross module boundaries; conventions are template
  arguments instead.
- Aligned and SIMD types: the types stay tightly packed.
- `gtc/color_space`: use `aest.colors`.
- GTX `io`, `string_cast` and the `fast_*` approximations.
