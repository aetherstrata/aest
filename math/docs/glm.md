# Porting from GLM {#math_glm}

`aest.math` aims at parity with GLM's core, its GTC extensions and the GTX
extensions graphics code relies on. The names are GLM's in snake_case, and
the types follow GLM's layout byte for byte. This page lists what differs;
the rest carries over unchanged.

## Types

| GLM | aest | Notes |
|-----|------|-------|
| `glm::vec<N, T>` | aest::math::Vector `<T, N>` | Element type first, like `std::array` |
| `glm::vec3`, `glm::dvec3` | `Vec3<float>`, `Vec3<double>` | Also `Vec2`, `Vec4`; `Vector<T, 1>` for `vec1` |
| `glm::ivec3`, `glm::uvec3`, `glm::bvec3` | `Vec3<std::int32_t>`, `Vec3<std::uint32_t>`, `Vec3<bool>` | |
| `glm::u8vec4`, `glm::i16vec2` ... | `Vec4<std::uint8_t>`, `Vec2<std::int16_t>` ... | |
| `glm::mat<C, R, T>` | aest::math::Matrix `<T, R, C>` | Rows first, as in mathematical notation |
| `glm::mat4`, `glm::dmat4` | `Mat4<float>`, `Mat4<double>` | |
| `glm::mat2x3` | `Mat2x3<float>` | Same meaning: 2 columns, 3 rows |

## Construction and access

| GLM | aest | Notes |
|-----|------|-------|
| `glm::vec3 v;` | `Vec3<float> v;` | aest starts at 0; GLM leaves the components uninitialized |
| `glm::mat4 m;` | `Mat4<float> m;` | aest starts at 0; GLM leaves it uninitialized |
| `glm::mat4(1.0f)`, `glm::identity<glm::mat4>()` | `Mat4<float>::identity()` or `Mat4<float>{1}` | The identity |
| `m[c][r]` | `m[c][r]` or `m(r, c)` | `m(r, c)` reads in mathematical order |
| - | `Mat3<float>::from_rows(r0, r1, r2)` | Writes a matrix as on paper |
| `v.length()` | - | The component count is the template argument `N`; aest's `v.length()` is the Euclidean length |
| `v.xy`, `v.bgr` | `v.xy()`, `v.zyx()`; `swizzle<2, 1, 0>(v)` or `swizzle<Z, Y, X>(v)` with `aest::math::letters` in generic code | Writable on non-const vectors, and on views: `v.xyz().zx()` |
| `v.x`, `v.r`, `v.s` | `v.x()`, `v[0]` | Accessors `x()` to `w()`, writable: `v.x() = 1`; `q.w()` likewise on quaternions |
| `for (int i = 0; i < v.length(); ++i)` | `for (float& c : v)` | Vectors and swizzle views are ranges of their components, matrices of their columns; `v.size()`, `m.size()` give the counts |

## Operators

The operators are the ones of GLSL and GLM. A scalar operand converts to
the element type, so `Vec3<float>{} * 2` works with an `int`. Integer vectors
have the bitwise operators; `bool` vectors have `&&` and `||`, which
evaluate both sides.

Unlike GLM, every operation also accepts swizzle views.

## Functions

| GLM | aest |
|-----|------|
| `glm::roundEven`, `glm::inversesqrt` | aest::math::round_even(), aest::math::inverse_sqrt() |
| `glm::floatBitsToInt`, `glm::floatBitsToUint` | aest::math::float_bits_to_int(), aest::math::float_bits_to_uint() |
| `glm::intBitsToFloat`, `glm::uintBitsToFloat` | aest::math::int_bits_to_float(), aest::math::uint_bits_to_float() |
| Other GLSL common, exponential, trigonometric, geometric and relational functions | Same name in aest::math; `constexpr` where they need no `<cmath>` |
| `glm::mix(x, y, a)` with a floating-point `a` | aest::math::lerp(), on vectors, as `std::lerp`, which serves scalars; mix() keeps the `bool` selector |
| `glm::abs(x)`, `glm::min(x, y)`, `glm::clamp(x, lo, hi)`, `glm::floor(x)` ... on scalars | `std::abs`, `std::min`, `std::clamp`, `std::floor` ...: the functions `std` has take vectors only |
| `glm::sqrt(x)`, `glm::sin(x)`, `glm::length(x)` ... on scalars | `std::sqrt(x)`, `std::sin(x)`, `std::abs(x)`: the exponential, trigonometric and geometric functions take vectors only; radians() and degrees() take both |
| `glm::uaddCarry`, `glm::usubBorrow`, `glm::umulExtended`, `glm::imulExtended` | aest::math::uadd_carry(), usub_borrow(), umul_extended(), imul_extended(); the carry and borrow work for every unsigned width |
| `glm::bitfieldExtract` | aest::math::bitfield_extract(): a signed field is sign-extended, as GLSL specifies; GLM fills it with zeros |
| `glm::bitfieldInsert`, `glm::bitfieldReverse` | aest::math::bitfield_insert(), bitfield_reverse(); GLM's reverse of signed values smears the sign bit |
| `glm::bitCount` | aest::math::popcount() on vectors of unsigned elements, as `std::popcount`, which serves scalars |
| `glm::findLSB`, `glm::findMSB` | aest::math::find_lsb(), find_msb(): for a negative value, find_msb() finds the highest clear bit, as GLSL specifies; GLM returns 31 |
| `glm::mask`, `glm::bitfieldFillOne`, `glm::bitfieldFillZero` (GTC) | aest::math::mask(), bitfield_fill_one(), bitfield_fill_zero() |
| `glm::bitfieldRotateLeft`, `glm::bitfieldRotateRight` (GTC) | aest::math::rotl(), rotr() on vectors of unsigned elements, as `std::rotl` and `std::rotr`, which serve scalars. They turn the way `<bit>` does; GLM's turn the other way, so `glm::bitfieldRotateLeft` is `rotr()` |
| `glm::bitfieldInterleave(x, y)` (GTC) | `bitfield_interleave(Vec2<std::uint16_t>{x, y})`: one call taking a vector of 2 to 4 unsigned components; three 32-bit components keep 21 bits each, where GLM keeps 22 of the first |
| `glm::bitfieldDeinterleave` (GTC) | aest::math::bitfield_deinterleave() |
| `glm::isPowerOfTwo`, `glm::ceilPowerOfTwo`, `glm::floorPowerOfTwo` | aest::math::has_single_bit(), bit_ceil(), bit_floor() on vectors of unsigned elements, as `std::has_single_bit`, `std::bit_ceil`, `std::bit_floor`, which serve scalars. 0 is no power of two and ceils to 1, as in `<bit>`; GLM counts 0 as one and ceils it to 0. GLM's signed forms have no equivalent: cast to unsigned |
| `glm::roundPowerOfTwo` (GTC) | aest::math::round_power_of_two() |
| `glm::nextPowerOfTwo`, `glm::prevPowerOfTwo` (EXT) | bit_ceil(), bit_floor() |
| `glm::isMultiple`, `glm::ceilMultiple`, `glm::floorMultiple` | aest::math::is_multiple(), ceil_multiple(), floor_multiple(); for floating-point numbers GLM's ceil moves an exact multiple to the next one, and its floor moves a negative exact multiple to the one below |
| `glm::nextMultiple`, `glm::prevMultiple` (EXT) | ceil_multiple(), floor_multiple() |
| `glm::roundMultiple` (GTC) | aest::math::round_multiple(): to the nearest multiple, halfway away from zero; GLM's rounds down |
| `glm::sec`, `glm::csc`, `glm::cot` ... `glm::acoth` (GTC `reciprocal`) | Same names, on vectors |
| `glm::packUnorm<glm::uint8>(v)`, `glm::packSnorm`, `glm::packHalf` (GTC) | `pack_unorm<std::uint8_t>(v)`, pack_snorm(), pack_half(), also on scalars; the integer type must have fewer bits than the significand |
| `glm::packUnorm1x8`, `glm::packUnorm2x8`, `glm::packUnorm4x16`, `glm::packHalf4x16` ... (GTC) | `std::bit_cast<std::uint16_t>(pack_unorm<std::uint8_t>(v))` and the like: vectors are tightly packed |
| `glm::packUnorm4x8`, `glm::packSnorm2x16`, `glm::packHalf2x16` ... (GLSL) | Same names: pack_unorm4x8(), pack_snorm2x16(), pack_half2x16() |
| `glm::packHalf` | aest::math::pack_half(): rounds to nearest even; GLM's rounds some values the other way |
| `glm::packF2x11_1x10` (GTC) | aest::math::pack_f2x11_1x10(): rounds the mantissas to nearest even, where GLM truncates them |
| `glm::packF3x9_E1x5` and the other layouts (GTC) | Same names in snake_case: pack_f3x9_e1x5(), pack_unorm1x5_1x6_1x5() ... |
| `glm::packRGBM`, `glm::unpackRGBM` (GTC) | aest::colors::pack_rgbm(), unpack_rgbm(): on linear colors, into RGBA8 bytes, with the range as an argument, 6 by default |
| `glm::packUint4x8`, `glm::packInt2x16`, `glm::packDouble2x32` ... | `std::bit_cast`: `std::bit_cast<std::uint32_t>(Vec4<std::uint8_t>{...})` |
| `glm::to_string(v)`, `glm::to_string(q)` (GTX `string_cast`) | `std::format("{}", v)`: `(1, 2, 3)`, with the format spec applied to each component, `std::format("{:.2f}", v)`; quaternions write `w` first; matrices write their columns, `((1, 0), (0, 1))`, without GLM's `mat2x2` prefix, as vectors drop `vec3` |
| `std::hash<glm::vec3>` ... (GTX `hash`) | `std::hash<Vec3<float>>`, `std::hash<Mat4<float>>`, `std::hash<Quat<float>>`: no macro or extra header, they come with `import aest.math` |
| `glm::value_ptr(v)`, `glm::value_ptr(m)` (GTC `type_ptr`) | `v.data()` for vectors and quaternions; `reinterpret_cast<const float*>(&m)` for matrices: the types are tightly packed, with GLM's layout |
| `glm::make_vec3(p)`, `glm::make_mat4(p)`, `glm::make_quat(p)` (GTC `type_ptr`) | The span constructors: `Vec3<float>{std::span<const float, 3>{p, 3}}`, or `Vec3<float>{array}` from a `std::array` or a C array; `std::bit_cast<Mat4<float>>(array)` also works |
| `glm::perlin`, `glm::simplex` (GTC) | Same names, the same values: to the bit when both build with the same floating-point flags |
| `glm::linearRand(min, max)`, `glm::gaussRand` ... (GTC) | `linear_rand(min, max, generator)` ...: the generator is an argument, not `std::rand`, and one seed gives the same values on every standard library |
| `glm::gaussRand(mean, deviation)` | aest::math::gauss_rand(): spreads by `deviation`; GLM's spreads by its square |
| `glm::circularRand`, `glm::sphericalRand`, `glm::diskRand`, `glm::ballRand` | circular_rand(), spherical_rand(), disk_rand(), ball_rand(), with the generator last |
| `glm::faceforward` | aest::math::face_forward() |
| `glm::length2`, `glm::distance2` (GTX) | aest::math::length2(), aest::math::distance2(); also `v.length2()` |
| `glm::length(v)`, `glm::normalize(v)` | Also the members `v.length()`, `v.normalize()` |
| `glm::lessThan`, `glm::lessThanEqual` | aest::math::less_than(), aest::math::less_than_equal() |
| `glm::greaterThan`, `glm::greaterThanEqual` | aest::math::greater_than(), aest::math::greater_than_equal() |
| `glm::notEqual` | aest::math::not_equal() |
| `glm::not_` | aest::math::logical_not() |
| `glm::equal(x, y, epsilon)`, `glm::equal(x, y, ulps)` (EXT) | Same overloads of aest::math::equal(); the ULP form counts across zero |
| `glm::epsilonEqual`, `glm::epsilonNotEqual` (GTC) | aest::math::epsilon_equal(), aest::math::epsilon_not_equal() |
| `glm::nextFloat`, `glm::prevFloat` | aest::math::next_float(), aest::math::prev_float(): they step toward ±infinity, as `std::nextafter`, and on to it; GLM stops at the largest finite number, and its prevFloat moves negative numbers toward 0 |
| `glm::floatDistance` | aest::math::float_distance(): unsigned and as wide as the numbers, so every distance fits, counted across zero |
| - | aest::math::map(), `v.map(f)`, `m.map(f)`: apply a function to each component or matrix element |
| `glm::pi<float>()`, `glm::two_pi<double>()` ... | `PI<>`, `TWO_PI<double>` ...: variable templates, not functions; `glm::one_over_pi` and `glm::one_over_root_two` are `INV_PI` and `INV_ROOT_TWO`, after `std::numbers::inv_pi`. The rarer ones, such as `glm::root_ln_four` or `glm::third`, are left out: write `std::sqrt(std::numbers::ln2 * 2)` or `1.0 / 3` |
| `glm::epsilon<float>()` | `EPSILON<>` |
| `glm::transpose` | aest::math::transpose() |
| `glm::determinant` | aest::math::determinant() |
| `glm::inverse` | aest::math::inverse() |
| `glm::affineInverse`, `glm::inverseTranspose` (GTC) | aest::math::affine_inverse(), aest::math::inverse_transpose() |
| `glm::outerProduct`, `glm::matrixCompMult` | aest::math::outer_product(), aest::math::hadamard_product() |
| `glm::row`, `glm::column` (GTC) | aest::math::row(), aest::math::column() |
| `glm::equal(m, n)`, `glm::notEqual(m, n, epsilon)` (EXT) | aest::math::equal(), aest::math::not_equal(): one `bool` per column |
| `glm::diagonal3x3` (GTX) | aest::math::diagonal() |
| `glm::identity<glm::mat4>()` | `Mat4<float>::identity()` |
| `glm::translate(m, t)`, `glm::rotate(m, a, axis)`, `glm::scale(m, s)` | The pipeline, in the order it applies: `glm::translate(glm::rotate(glm::scale(I, s), a, axis), t)` is `translate(t) \| rotate(a, axis) \| scale(s)`, and `.matrix()` folds it |
| `glm::translate(t)`, `glm::scale(s)`, `glm::rotate(a, axis)` (GTX `transform`), 2D forms (GTX `matrix_transform_2d`) | translate(), scale(), rotate() build stages, not matrices: `translate(t).matrix()` |
| `m * glm::vec4(p, 1)`, `m * glm::vec4(d, 0)` | `point(p) \| m`, `direction(d) \| m`, or `glm::vec4` as is: `Vec4<float>{p, 1} \| m` |
| `glm::inverseTranspose(glm::mat3(m))` | `normal(n) \| chain`, or `chain.normal_matrix()` |
| `glm::inverse(model)` of a built transform | `inverse(chain)`: exact, each step undone in reverse order |
| `glm::shear` | aest::math::shear(): the point stays in place, which in GLM it does only when its coordinates are equal |
| `glm::lookAt`, `glm::lookAtRH`, `glm::lookAtLH` | aest::math::look_at(), right-handed by default; `look_at<LeftHanded>()` |
| `glm::perspective`, `glm::ortho`, `glm::frustum` ... | Same names, with the conventions as template arguments: `perspective<LeftHanded, NegativeOneToOne>()` |
| `glm::perspectiveRH_NO`, `glm::orthoLH_ZO` ... | The convention as template arguments, not in the name: `perspective<RightHanded, NegativeOneToOne>()`, `ortho<LeftHanded, ZeroToOne>()` |
| `glm::perspectiveRH`, `glm::perspectiveZO` ... | Name the convention GLM takes from its macros: `perspective<RightHanded, NegativeOneToOne>()` for GLM's defaults |
| `glm::projectZO`, `glm::unProjectNO`, `glm::pickMatrix` | `project<ZeroToOne>()`, `un_project<NegativeOneToOne>()`, aest::math::pick_matrix() |
| - | aest::math::ReversedZ: depth 1 to 0, for every projection |
| `glm::quat`, `glm::dquat` | `Quat<float>`, `Quat<double>`: the same layout, `x, y, z, w` |
| `glm::quat q;`, `glm::quat(1, 0, 0, 0)` | `Quat<float> q;` is zero; `Quat<float>::identity()`, or `Quat<float>{1, 0, 0, 0}` with `w` first as in GLM |
| `q * v` | `q * v`, or `point(v) \| q` in a pipeline |
| `q1 * q2` | `q1 * q2`, or `q2 \| q1`: the pipe applies its left side first |
| `glm::angleAxis(angle, axis)` | `Quat<float>::from_axis_angle(angle, axis)`: the axis needs no normalizing |
| `glm::quatLookAt`, `glm::quatLookAtRH`, `glm::quatLookAtLH` | `Quat<float>::look_toward(d, up)`, `look_toward<LeftHanded>(d, up)` |
| `glm::angle(q)`, `glm::axis(q)` | `axis_angle(q)`, an aest::math::AxisAngle: the angle 0 to pi, where GLM's runs to 2 pi |
| `glm::pitch(q)`, `glm::yaw(q)`, `glm::roll(q)` | `euler_angles<X, Y, Z>(q)`, which returns `(pitch, yaw, roll)` |
| `glm::quat(eulerAngles)`, `glm::eulerAngles` | `Quat<float>::from_euler<X, Y, Z>(x, y, z)`, `euler_angles<X, Y, Z>(q)` |
| `glm::eulerAngleX(a)` ... `glm::eulerAngleZ(a)` (GTX) | `rotate<X>(a).matrix()` ... `rotate<Z>(a).matrix()` |
| `glm::eulerAngleYXZ(y, x, z)` and the other orders (GTX) | `rotate<Z, X, Y>(z, x, y)`: GLM names the matrix product, which applies the last axis first; aest lists the axes in the order they apply |
| `glm::yawPitchRoll(yaw, pitch, roll)` (GTX) | `rotate<Z, X, Y>(roll, pitch, yaw)` |
| `glm::extractEulerAngleYXZ(m, y, x, z)` and the other orders (GTX) | `euler_angles<Z, X, Y>(m)`, which returns `(z, x, y)` |
| `glm::intersectRayPlane(o, d, p, n, t)` (GTX) | `intersect(Ray<float>{o, d}, Plane<float>::through(p, n))`: `std::optional<float>`, a hit at the origin included |
| `glm::intersectRayTriangle(o, d, a, b, c, uv, t)` (GTX) | `intersect(Ray<float>{o, d}, Triangle<float>{a, b, c})`: `std::optional<TriangleHit>`; GLM also reports hits behind the origin |
| `glm::intersectLineTriangle(o, d, a, b, c, tuv)` (GTX) | `intersect(Line<float>{o, d}, Triangle<float>{a, b, c})` |
| `glm::intersectRaySphere(o, d, c, r * r, t)` (GTX) | `intersect(Ray<float>{o, d}, Sphere<float>{c, r})`: the radius, and a direction of any length |
| `glm::intersectLineSphere(p0, p1, c, r, ...)` (GTX) | `intersect(Line<float>{p0, p1 - p0}, Sphere<float>{c, r})`: the parameters where it enters and leaves; the points are `line.at(t)` |
| `glm::closestPointOnLine(p, a, b)` (GTX) | `closest_point(Segment<float>{a, b}, p)`; also lines, rays and planes |
| `glm::triangleNormal(a, b, c)` (GTX) | `triangle_normal(Triangle<float>{a, b, c})` |
| `glm::angle(x, y)`, `glm::orientedAngle` (GTX) | aest::math::angle(), aest::math::signed_angle(): any length, accurate near 0 and pi |
| `glm::rotation(from, to)` (GTX) | `Quat<float>::between(from, to)`: any length |
| `glm::orientation(normal, up)` (GTX) | `Quat<float>::between(up, normal).matrix()` |
| `glm::rotateX(v, a)` ... , `glm::rotate(v, a, axis)` (GTX `rotate_vector`) | The pipeline: `direction(v) \| rotate<X>(a)`, `direction(v) \| rotate(a, axis)` |
| `glm::slerp(x, y, t)` (vectors, GTX) | aest::math::slerp(): linear for nearly equal vectors, where GLM divides by zero |
| `glm::axisAngle(m, axis, angle)` (GTX) | `axis_angle(m)`, an aest::math::AxisAngle, also of a quaternion or a stage; +z for the identity, where GLM gives +x |
| `glm::axisAngleMatrix(axis, angle)`, `glm::extractMatrixRotation(m)` (GTX) | `rotate(angle, axis).matrix()`, `Mat4<float>{Mat3<float>{m}}` |
| `glm::interpolate(m1, m2, t)` (GTX) | aest::math::interpolate() |
| `glm::orthonormalize`, `glm::proj`, `glm::perp` (GTX) | Same names; the second vector needs no unit length |
| `glm::decompose(m, scale, rotation, translation, skew, perspective)` (GTX) | `decompose(m)`, a `std::optional<Decomposition>`; small scales do not make it fail |
| `glm::recompose(...)` (GTX) | `Decomposition::matrix()` |
| `glm::quat_cast(m)`, `glm::mat3_cast(q)`, `glm::mat4_cast(q)` | `Quat<float>::from_matrix(m)`, `q.basis()`, `q.matrix()` |
| `glm::slerp` | aest::math::slerp(), with or without a spin count |
| `glm::mix`, `glm::lerp` (quaternions) | aest::math::nlerp(): normalized and along the shorter arc; GLM's `mix` takes the longer one when the dot product is negative |
| `glm::dualquat`, `glm::ddualquat` (GTX) | `DualQuat<float>`, `DualQuat<double>`: the same layout, `real` then `dual`; zero by default |
| `glm::dual_quat_identity<float>()` | `DualQuat<float>::identity()` |
| `glm::dualquat(q, t)`, `glm::dualquat(real, dual)` | `DualQuat<float>{q, t}`, `DualQuat<float>{real, dual}` |
| `dq * v`, `dq1 * dq2` | `dq * v` or `point(v) \| dq`; `dq1 * dq2` or `dq2 \| dq1` |
| `glm::inverse(dq)`, `glm::normalize(dq)` | Same names |
| `glm::lerp(x, y, a)` (dual quaternions) | aest::math::nlerp(), normalized; aest::math::dlb() blends many with weights |
| `glm::mat2x4_cast(dq)`, `glm::dualquat_cast(mat2x4)` | `dq.columns()`, `DualQuat<float>{columns}` |
| `glm::mat3x4_cast(dq)`, `glm::dualquat_cast(mat3x4)` | `dq.matrix()`, a 4x4 transform, and `DualQuat<float>::from_matrix(m)`; `glm::transpose(mat3x4_cast(dq))` is its upper 3 rows |
| `glm::catmullRom`, `glm::hermite`, `glm::cubic` (GTX `spline`) | catmull_rom(), hermite(), cubic(), also on scalars; bezier() and the curve types aest::math::CatmullRom and the like are new |
| `glm::compAdd`, `glm::compMul` (GTX `component_wise`) | aest::math::sum(), aest::math::product() |
| `glm::compMin`, `glm::compMax` (GTX) | `std::ranges::min(v)`, `std::ranges::max(v)` |
| `glm::compNormalize<float>(v)`, `glm::compScale<std::uint8_t>(v)` (GTX) | `unpack_unorm<float>(v)` or `unpack_snorm<float>(v)`, `pack_unorm<std::uint8_t>(v)` or `pack_snorm<std::int8_t>(v)`: the same conversions, which round to nearest where GLM's compScale truncates |
| `glm::min(a, b, c)`, `glm::max(a, b, c, d)` (GTX `extended_min_max`) | min(), max() of three or more vectors; `std::min({a, b, c})` for scalars |
| `glm::l1Norm(v)`, `glm::l2Norm(v)`, `glm::lMaxNorm(v)` (GTX `norm`) | aest::math::l1_norm(), l2_norm(), linf_norm(), on any size; the distance forms are `l1_norm(b - a)` and the like |
| `glm::lxNorm(v, depth)` (GTX) | `lx_norm<depth>(v)`: the power is a template argument |
| `glm::polar(v)`, `glm::euclidean(angles)` (GTX) | aest::math::polar(), aest::math::unit_sphere(): polar() gives the distance third, where GLM gives the xz distance of the unit vector; aest::math::euclidean() takes the three back. Both also take 2D points, angle then distance |
| `glm::cross(vec2, vec2)` (GTX `exterior_product`) | aest::math::cross() of two `Vec2`, a scalar |
| `glm::matrixCross3(v)`, `glm::matrixCross4(v)` (GTX) | `matrix_cross(v)`, `matrix_cross<4>(v)` |
| `glm::adjugate(m)` (GTX `matrix_operation`) | aest::math::adjugate() |
| `glm::diagonal4x4(v)` and the other square sizes (GTX) | aest::math::diagonal() |
| `glm::shearX2D(m, s)`, `glm::shearY2D(m, s)` (GTX `transform2`) | `shear(Vec2<float>{}, s, 0.0F)`, `shear(Vec2<float>{}, 0.0F, s)`: one stage, about a point |
| `glm::shearX3D(m, s, t)` ... `glm::shearZ3D` (GTX) | shear() of 3D, whose factors name the axis they move: `shearX3D(m, s, t)` is `shear(p, Vec2<float>{}, Vec2<float>{s, 0}, Vec2<float>{t, 0})` |
| `glm::proj2D(m, n)`, `glm::proj3D(m, n)` (GTX) | `flatten(n)`: a stage, the normal of any length |
| `glm::reflect2D(m, n, d)`, `glm::reflect3D(m, n, d)` (GTX) | `mirror(n)` across the origin; for a distance, `translate(d * n) \| mirror(n) \| translate(-d * n)` for a unit `n` |
| `glm::scaleBias(scale, bias)` (GTX) | `scale(Vec3<float>{scale}) \| translate(Vec3<float>{bias})` |

## Conventions

GLM picks the clip space with the `GLM_FORCE_DEPTH_ZERO_TO_ONE` and
`GLM_FORCE_LEFT_HANDED` macros, by default right-handed with depth -1 to 1,
OpenGL's. aest takes them as template arguments, and defaults to
right-handed with depth 0 to 1, as Vulkan, Direct3D, Metal and WebGPU use.
A call ported from GLM for OpenGL keeps its meaning as
`perspective<RightHanded, NegativeOneToOne>()`.

## Left out on purpose

- Precision qualifiers (`lowp`, `mediump`, `highp`) and the `GLM_FORCE_*`
  macros: macros do not cross module boundaries; conventions are template
  arguments instead.
- Aligned and SIMD types: the types stay tightly packed.
- The `rgba` and `stpq` swizzle names: write `v.zyx()` for `v.bgr`, so each
  swizzle has one name.
- `gtc/color_space`: use `aest.colors`.
- GTX `io` and the `fast_*` approximations.
- From GTX `quaternion`: `squad`, `intermediate`, `exp`, `log`, `pow`,
  `shortMix`, `fastMix` and `extractRealComponent`; `quat_identity` is
  `Quat<float>::identity()`.
- The derivatives of the Euler matrices, `derivedEulerAngleX` ... `Z`, and
  `orientate2`/`3`/`4`.
