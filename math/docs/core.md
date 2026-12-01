# Vectors and matrices {#math_core}

The types everything else builds on: vectors, their swizzles, matrices, how
they sit in memory, and the constants.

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
constexpr Vec3 position{1.F, 2.F, 3.F};
constexpr Vec4 point{position, 1.F};          // (1, 2, 3, 1)
constexpr Vec3 gray{0.5F};                    // (0.5, 0.5, 0.5)
constexpr Vec3<std::int32_t> cell{position};  // explicit conversion
constexpr Vec2<float> xy{point};              // explicit truncation
```

The constructors follow GLSL: one scalar for every component, all
components, or smaller vectors and scalars that add up to the size.
Conversions to another element type or a smaller size are `explicit`.

@note A bare `Vec3` deduces the element type from the arguments, so
`Vec3 v{1, 2, 3}` is a `Vec3<int>`: write `Vec3{1.F, 2.F, 3.F}`, or
`Vec3<float>{1, 2, 3}`, for `float`.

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
Vec4 v{4.F, 1.F, 3.F, 2.F};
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
quaternions bind the same way, a quaternion in memory order, `w` last.
Swizzle views bind too, in the order of the view, always into copies, so
the names outlive the vector:

```cpp
const auto [x, y, z] = position;
auto& [r, g, b, a] = color;              // a Vec4<float>, written through
a = 1;
const auto [qx, qy, qz, qw] = rotation;
const auto [u, v] = color.ba();          // copies of b and a
```

## Swizzles

A swizzle reads 1 to 4 components into 2 to 4, in any order, repeated or
not, as GLSL's `v.zyx`. Vectors have a member for each, named with GLSL's
`xyzw`: `v.zyx()`, `v.zyxw()`, `v.xxyy()`; GLSL's `rgba` and `stpq` names
are left out, so each swizzle has one name. A vector has only the members
of its own components, so `Vec2` has `yx()` but no `xyz()`. In generic
code, or for any vector-like type, the free function takes the indices,
`swizzle<2, 1, 0>(v)`; the members call it. The namespace
aest::math::letters names the indices `X` to `W`, so the same swizzle is
`swizzle<Z, Y, X>(v)`; opt in with
`using namespace aest::math::letters;`, which brings no other names.

```cpp
constexpr Vec4 u{1.F, 2.F, 3.F, 4.F};
constexpr Vec3 back = u.zyx();       // (3, 2, 1), a copy
constexpr Vec4 wide = u.xyxy();      // (1, 2, 1, 2)

Vec4 v{1.F, 2.F, 3.F, 4.F};
v.xz() = Vec2{9.F, 8.F};             // v = (9, 2, 8, 4)
v.xy() = v.yx();                     // swap: (2, 9, 8, 4)
v.zw() *= 2;                         // (2, 9, 16, 8)
const Vec2 scaled = v.xy() * 2;      // views work in every operation
v.xyz().zx() = Vec2{0.F, 1.F};       // a view of a view: (1, 9, 0, 8)
```

On a non-const vector, a swizzle whose components are all different
returns an aest::math::Swizzle. It is a view that writes through to the
vector and reads as a vector, so it works in every operation and takes
every assignment, compound or not, and `++`/`--`. Anything else returns a
copy: a const vector, a temporary such as `make().xy()`, or repeated
components such as `v.xx()`. To keep the values, copy a view into a
vector: `auto` keeps the view, which must not outlive its vector.

A view has the swizzle members of its own size, which pick from the view:
`v.xyz().zx()` is `v.zx()`, a view of `v` itself when the picked
components are all different.

A view is a range too, in its own order, and writes through:
`for (float& c : v.zx()) c = 0;` clears `z` and `x`, and
`std::ranges::fill(v.yw(), 1.F)` sets `y` and `w`. Its iterators point at
the vector, so they stay valid after the view is gone.

## Lattice points

aest::math::lattice() visits the integer lattice points of a box, every
integer vector in it, `x` fastest: a multidimensional `std::views::iota`,
so one ranged-for replaces nested loops. Given sizes, one per axis or as a vector, the box runs from
zero up to each size, excluded, as `for (i = 0; i < size; ++i)` does; a
size of 0 or less makes it empty. Given two corners, it runs from the
first to the second, both included, as the neighborhood of a grid cell
does. The corners are vectors, swizzle views of them as in every vector
operation (`lattice(low.xz(), high.xz())`), or braced lists of integers.

```cpp
// Every texel of a 4x3 tile, row by row, instead of two loops
for (const auto [x, y] : lattice(4, 3))
    shade(x, y);

// The 27 cells around a cell, itself included, instead of three loops
for (const Vec3<std::int32_t> offset : lattice({-1, -1, -1}, {1, 1, 1}))
    visit(cell + offset);
```

A braced list has no type, so no template can deduce a vector from it;
lattice() takes braced corners through an array reference, which deduces
the element type and the size from the braces, `int` for plain literals.

It returns an aest::math::LatticePoints, a sized forward view whose
elements are vectors by value, so the standard algorithms and views work
on it:
`std::ranges::count_if(lattice({-2, -2}, {2, 2}), inside)`. A box whose
second corner is below the first along any axis is empty. The iterators
hold the box, so they stay valid after the view is gone.

## Vector-like types

Every vector operation, matrix products included, accepts an
aest::math::Vector or a swizzle view of one, which the
aest::math::VectorLike concept checks. Results are always an
aest::math::Vector. Other vector types are not accepted: convert them
into an aest::math::Vector first.

The functions that take scalars and vectors alike accept an
aest::math::GenType, after GLSL's genType, or one of its refinements by
element type, such as aest::math::GenFloat; aest::math::GenTypeOf names
what they return. The vector-only ones accept an
aest::math::FloatVectorLike or another refinement of
aest::math::VectorLike. Generic code can take the same concepts.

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
constexpr Mat3 doubled{2.F};                                   // 2 on the diagonal
constexpr Mat2 columns{Vec2{1.F, 2.F}, Vec2{3.F, 4.F}};        // columns (1, 2), (3, 4)
constexpr Mat2<float> scalars{1, 2, 3, 4};                     // same, listed column-major
constexpr Mat2 rows = Mat2<float>::from_rows({1, 3}, {2, 4});  // same, written as on paper
constexpr Mat4<float> widened{identity};                       // the rest from the identity
```

Vectors are columns: `m * v` transforms `v`, and `a * b` applies `b` first.
`v * m` multiplies a row vector, as in GLSL. Matrices add, subtract and
negate element-wise, and take a scalar on either side of `+ - * /`.
`map(m, f)`, or `m.map(f)`, applies `f` to each element in column-major
order, as aest::math::map() does to a vector's components; the element
type of the result is what `f` returns.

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

## Constants

The common constants are variable templates, `float` by default: `PI<>`,
`PI<double>`, `TWO_PI<>`, `HALF_PI<>`, `E<>`, `GOLDEN_RATIO<>`,
`EPSILON<>` (the machine epsilon) and the others listed in `:constants`.
Each is a `<numbers>` value or a power-of-2 multiple of one, so all are
correctly rounded.
