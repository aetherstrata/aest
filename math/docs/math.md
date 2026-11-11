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

The CMake option `AEST_MATH_SWIZZLE_LETTERS` (vcpkg feature
`aest-math[swizzle-letters]`) also names the indices as in GLSL:
aest::math::X to aest::math::W, aest::math::R to aest::math::A and
aest::math::S to aest::math::Q, so `swizzle<B, G, R>(color)`. They are
opt-in because single-letter names in aest::math would clash with your own
under `using namespace aest::math;`. The option sets a compile definition
on the module. The examples below use the letters:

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
constexpr Mat3f identity{1};                                  // 1 on the diagonal
constexpr Mat2f columns{Vec2f{1, 2}, Vec2f{3, 4}};            // columns (1, 2), (3, 4)
constexpr Mat2f scalars{1, 2, 3, 4};                          // same, listed column-major
constexpr Mat2f rows = Mat2f::from_rows({1, 3}, {2, 4});      // same, written as on paper
constexpr Mat4f widened{identity};                            // the rest from the identity
```

Vectors are columns: `m * v` transforms `v`, and `a * b` applies `b` first.
`v * m` multiplies a row vector, as in GLSL. Matrices add, subtract and
negate element-wise, and take a scalar on either side of `+ - * /`.

## Functions

| Function | Does | Sizes |
|----------|------|-------|
| aest::math::transpose() | Swap rows and columns | Any |
| aest::math::diagonal() | Square matrix with a vector-like value on its diagonal | Any |
| aest::math::determinant() | Determinant, by cofactor expansion | 3×3 |
| aest::math::inverse() | Inverse, through the adjugate; floating-point only | 3×3 |
