# Math {#math}

`aest.math` provides GLSL-style vectors and matrices and the linear algebra
the other libraries build on, in the `aest::math` namespace. It follows
GLM's types and conventions, with the names in snake_case; @subpage math_glm
maps GLM names to aest ones. Everything that needs no `<cmath>` is
`constexpr`, so matrices can be derived at compile time.

## Vectors

aest::math::Vector `<T, Size>` has 1 to 4 components, the public members
`x`, `y`, `z` and `w`, also reachable as `v[i]`. Every component starts at
0. The aliases take the element type as an optional argument, `float` by
default, and the suffixed ones fix it:

| Alias           | Type                 | Suffixed                 |
|-----------------|----------------------|--------------------------|
| `Vec1<T>`       | `Vector<T, 1>`       | `Vec1f`, `Vec1d`         |
| `Vec2<T>`       | `Vector<T, 2>`       | `Vec2f`, `Vec2d`         |
| `Vec3<T>`       | `Vector<T, 3>`       | `Vec3f`, `Vec3d`         |
| `Vec4<T>`       | `Vector<T, 4>`       | `Vec4f`, `Vec4d`         |

Integer and boolean vectors use the template: `Vec3<std::int32_t>`,
`Vec4<std::uint8_t>`, `Vec2<bool>`.

```cpp
constexpr Vec3f position{1, 2, 3};
constexpr Vec4f point{position, 1};           // (1, 2, 3, 1)
constexpr Vec3f gray{0.5F};                   // (0.5, 0.5, 0.5)
constexpr Vec3<std::int32_t> cell{position};  // explicit conversion
constexpr Vec2f xy{point};                    // explicit truncation
```

The constructors follow GLSL: one scalar for every component, all
components, or smaller vectors and scalars that add up to the size.
Conversions to another element type or a smaller size are `explicit`.

@note Write `Vec3<>` or `Vec3f` for the default `float`. A bare `Vec3`
deduces the element type from the arguments, so `Vec3 v{1, 2, 3}` is a
`Vec3<int>`.

The operators are component-wise and found by argument-dependent lookup:

- `+ - * /` between vectors of the same type, or with a scalar on either
  side; unary `+` and `-`; the compound assignments; `++` and `--`.
- On integer vectors also `%`, `& | ^ << >>`, `~` and their compound forms.
- On boolean vectors `&&` and `||`, evaluating both sides.
- `==` and `!=` compare whole vectors.

The arithmetic operators accept integer and floating-point elements, but
not `bool`; the aest::math::Arithmetic and aest::math::Integer concepts
check them.

## Swizzles

A swizzle reads 2 to 4 components in any order, repeated or not, as GLSL's
`v.zyx`. It is written `swizzle<2, 1, 0>(v)`, or `v.swizzle<2, 1, 0>()` on
a vector. The free function works on any vector-like type, and in generic
code it needs no `.template`.

The namespace aest::math::letters also names the indices as in GLSL:
`X` to `W`, `R` to `A` and `S` to `Q`, so `swizzle<B, G, R>(color)`. They
live apart so that `using namespace aest::math;` brings no single-letter
names along; opt in with `using namespace aest::math::letters;`. The
examples below use the letters:

```cpp
constexpr Vec4f color{1, 2, 3, 4};
constexpr Vec3f bgr = color.swizzle<B,G,R>();          // (3, 2, 1), a copy
constexpr Vec4f wide = swizzle<X,Y,X,Y>(color);        // (1, 2, 1, 2)

Vec4f v{1, 2, 3, 4};
v.swizzle<X,Z>() = Vec2f{9, 8};                // v = (9, 2, 8, 4)
swizzle<X, Y>(v) = swizzle<Y,X>(v);            // swap: (2, 9, 8, 4)
v.swizzle<Z,W>() *= 2;                         // (2, 9, 16, 8)
const Vec2f scaled = v.swizzle<X,Y>() * 2;     // views work in every operation
```

On a non-const vector, a swizzle whose components are all different
returns an aest::math::Swizzle. It is a view that writes through to the
vector and reads as a vector, so it works in every operation and takes
every assignment, compound or not, and `++`/`--`. Anything else returns a
copy: a const vector, a temporary such as `make().swizzle<X,Y>()`, or
repeated components such as `swizzle<X,X>(v)`. To keep the values, copy
a view into a vector: `auto` keeps the view, which must not outlive its
vector.

## Vector-like types

Every vector operation, matrix products included, accepts any type that
aest::math::VectorTraits describes, in the manner of Boost.QVM: the
aest::math::VectorLike concept checks it. aest::math::Vector and
aest::math::Swizzle are described already; a specialization brings in
your own types, which then mix with aest vectors:

```cpp
struct Float3 { float values[3]; };

template <>
struct aest::math::VectorTraits<Float3>
{
    using ValueType                   = float;
    static constexpr std::size_t SIZE = 3;
    static constexpr float read(const Float3& v, std::size_t i) { return v.values[i]; }
};

constexpr Vec3f sum = Vec3f{1} + Float3{{1, 2, 3}};  // (2, 3, 4)
```

Results are always an aest::math::Vector. The operators are found by
argument-dependent lookup when one operand is an aest type; between two
foreign types, bring them in with `using namespace aest::math`.

## Matrices

aest::math::Matrix `<T, Rows, Columns>` has 2 to 4 rows and columns,
stored column-major as in GLSL: `m[c]` is column `c` as a vector, and
`m[c][r]` or `m(r, c)` is the element at row `r` of it. Its bytes are the
columns one after the other, so a matrix copies to a GPU buffer as is.

The aliases name the columns first, as GLM does: `Mat2x3<T>` has 2 columns
and 3 rows, so it is `Matrix<T, 3, 2>`.

| Alias                 | Type                 | Suffixed                     |
|-----------------------|----------------------|------------------------------|
| `Mat2<T>`, `Mat2x2<T>`| `Matrix<T, 2, 2>`    | `Mat2f`, `Mat2x2f`, `...d`     |
| `Mat3<T>`, `Mat3x3<T>`| `Matrix<T, 3, 3>`    | `Mat3f`, `Mat3x3f`, `...d`     |
| `Mat4<T>`, `Mat4x4<T>`| `Matrix<T, 4, 4>`    | `Mat4f`, `Mat4x4f`, `...d`     |
| `MatCxR<T>`           | `Matrix<T, R, C>`    | `MatCxRf`, `MatCxRd`         |

```cpp
constexpr Mat3f identity = Mat3f::identity();                // 1 on the diagonal
constexpr Mat3f doubled{2};                                   // 2 on the diagonal
constexpr Mat2f columns{Vec2f{1, 2}, Vec2f{3, 4}};            // columns (1, 2), (3, 4)
constexpr Mat2f scalars{1, 2, 3, 4};                          // same, listed column-major
constexpr Mat2f rows = Mat2f::from_rows({1, 3}, {2, 4});      // same, written as on paper
constexpr Mat4f widened{identity};                            // the rest from the identity
```

Vectors are columns: `m * v` transforms `v`, and `a * b` applies `b` first.
`v * m` multiplies a row vector, as in GLSL. Matrices add, subtract and
negate element-wise, and take a scalar on either side of `+ - * /`.

## GLSL functions

The common, exponential and trigonometric functions of GLSL take a scalar
or any vector-like value, and apply component by component. A vector
result is always an aest::math::Vector:

```cpp
constexpr Vec3f c = clamp(Vec3f{-1, 0.5f, 2}, 0, 1);   // (0, 0.5, 1)
constexpr float m = aest::math::mix(0.f, 10.f, 0.25f); // 2.5
const Vec2f s     = sin(radians(Vec2f{90, 180}));     // (1, 0)
```

Arguments follow GLSL's genType: floor() and the other floating-point
functions take `float` and `double` scalars and vectors, abs(), min() and
the like also integers. Where GLSL takes a scalar for a vector argument,
such as the bounds of `clamp(v, 0, 1)` or the edge of `step(0.5f, v)`, any
arithmetic scalar but `bool` works, converted to the element type; a vector
never stands in for a scalar.

| Partition | Functions | `constexpr` |
|-----------|-----------|-------------|
| `:common` | abs, sign, min, max, clamp, mix, step, smoothstep, isnan, isinf, float_bits_to_int/uint, int/uint_bits_to_float | Yes |
| `:common` | floor, trunc, round, round_even, ceil, fract, mod, modf, fma, frexp, ldexp | No |
| `:exponential` | pow, exp, log, exp2, log2, sqrt, inverse_sqrt | No |
| `:trigonometric` | radians, degrees | Yes |
| `:trigonometric` | sin, cos, tan, asin, acos, atan (also atan(y, x)), sinh, cosh, tanh, asinh, acosh, atanh | No |
| `:geometric` | dot, cross, length2, distance2, face_forward, reflect | Yes |
| `:geometric` | length, distance, normalize, refract | No |
| `:relational` | less_than(_equal), greater_than(_equal), equal, not_equal, any, all, logical_not | Yes |
| `:epsilon` | epsilon_equal, epsilon_not_equal, next_float, prev_float, float_distance | Yes |

The functions without `constexpr` call `<cmath>`, which is constexpr in
C++26 but not yet on every supported compiler. `mix` with a `bool` selector picks components, for any
element type: `mix(a, b, Vec3<bool>{true, false, true})`.

Calls on vectors find the functions by argument-dependent lookup. Calls
on scalars need the namespace, `aest::math::abs(-1.f)`: scalars have no
associated namespace, so a bare `abs(-1.f)` calls the C function.

### Vector members

For chaining, aest::math::Vector also has the members `length()`,
`length2()`, `normalize()` and `map(f)`, each calling the free function of
the same name:

```cpp
const Vec3f unit = (target - eye).normalize();
const Vec3<bool> lit = normal.map([](float c) { return c > 0; });
```

aest::math::map() applies a function to each component; the element type
of the result is what the function returns. Swizzle views and foreign
vector-like types have no members: call the free functions on them,
`length(swizzle<X, Y>(v))`.

@note GLM's `v.length()` counts the components; here it is the Euclidean
length, as `length(v)`.

### Comparisons

The C++ `==` and `!=` compare whole vectors and give one `bool`. The GLSL
comparisons work component by component and give a `bool` vector, which
any(), all() and logical_not() (GLSL `not`, a C++ keyword) take:

```cpp
constexpr Vec3<bool> below = less_than(Vec3f{1, 5, 2}, Vec3f{3}); // (true, false, true)
static_assert(any(below) && !all(below));
```

The plain comparisons take vectors only, as in GLSL. equal() and
not_equal() also take a tolerance, `|x - y| <= epsilon`, or a number of
ULPs, as `std::int32_t`, and then also scalars. epsilon_equal() is GLM's
older form with a strict `<`. A scalar tolerance or ULP count applies to
every component; a vector gives one per component:

```cpp
static_assert(all(equal(Vec2f{1, 2}, Vec2f{1.1f, 2}, 0.25f)));  // tolerance
static_assert(aest::math::equal(1.f, aest::math::next_float(1.f, 2), 4)); // ULPs
```

next_float() and prev_float() step through the representable numbers, and
float_distance() counts the steps between two of them, across zero too.
Everything here is `constexpr`: the ULP functions read the bits through
`std::bit_cast`.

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
| aest::math::outer_product() | `column * row`, element `(i, j)` = `c[i] * r[j]` | Any |
| aest::math::matrix_comp_mult() | Element-wise product; `*` is the matrix product | Any |
| aest::math::row(), aest::math::column() | Read a row or column, or return a copy with one replaced | Any |
| aest::math::equal(), aest::math::not_equal() | Compare column by column, exactly, within a tolerance or a number of ULPs, giving one `bool` per column | Any |

All are `constexpr`. `==` compares whole matrices; equal() gives a `bool`
vector with one component per column, as GLM's `ext/matrix_relational`:

```cpp
static_assert(all(equal(Mat4f{1}, inverse(Mat4f{1}), 1e-6f)));
```
