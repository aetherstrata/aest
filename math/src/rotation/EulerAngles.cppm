/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file EulerAngles.cppm
 * @brief Partition `aest.math:euler_angles`: rotations by Euler angles in any
 *        order, `rotate<Y, X, Z>(a, b, c)` and the angles of a rotation matrix,
 *        `euler_angles<Y, X, Z>(m)`.
 *
 * The order is a list of axes, the swizzle index constants
 * aest::math::letters::X, aest::math::letters::Y and aest::math::letters::Z. It reads as the
 * pipeline does: the rotations turn about the fixed world axes, in the listed order, so `rotate<Y,
 * X, Z>(a, b, c)` is `rotate(a, y) | rotate(b, x) | rotate(c, z)`. The same orientation, turned
 * about the object's own axes, lists them in reverse. Everything needs `<cmath>` and runs at run
 * time.
 */
export module aest.math:euler_angles;

import std;
import :matrix;
import :stages;
import :vector;

namespace aest::math::detail
{
/**
 * @brief Whether a list of axes is an order of Euler angles: one to three
 *        axes, each 0, 1 or 2, with no axis next to itself.
 * @tparam Axes The axes, in the order they apply
 * @return Whether they make an order.
 */
template <std::size_t... Axes>
consteval bool is_euler_order()
{
    constexpr std::array<std::size_t, sizeof...(Axes)> AXES{Axes...};
    return !AXES.empty() && AXES.size() <= 3 && std::ranges::max(AXES) <= 2
        && std::ranges::adjacent_find(AXES) == AXES.end();
}

/**
 * @brief Turns a rotation matrix further about a world axis: the product
 *        `R(axis, angle) * basis`, which changes only two of its rows.
 * @tparam T The element type
 * @param[in,out] basis The rotation so far, turned in place
 * @param[in] axis The axis: 0, 1 or 2
 * @param[in] angle The angle in radians, counterclockwise looking down the
 *                  axis toward the origin
 */
template <std::floating_point T>
inline void turn_about(Mat3<T>& basis, const std::size_t axis, const T angle)
{
    const T cosine          = std::cos(angle);
    const T sine            = std::sin(angle);
    const std::size_t first = (axis + 1) % 3;
    const std::size_t next  = (axis + 2) % 3;
    for (Vec3<T>& column : basis)
    {
        const T a     = column[first];
        const T b     = column[next];
        column[first] = cosine * a - sine * b;
        column[next]  = sine * a + cosine * b;
    }
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief Whether a list of axes is an order of Euler angles: one to three
 *        of aest::math::letters::X, aest::math::letters::Y and
 *        aest::math::letters::Z, or 0, 1 and 2, with no axis next to itself. `<Z, X, Z>` is one,
 * `<X, X, Y>` is not.
 * @tparam Axes The axes, in the order they apply
 */
template <std::size_t... Axes>
concept EulerOrder = detail::is_euler_order<Axes...>();

/**
 * @brief A rotation stage from Euler angles
 *
 * `rotate<Y, X, Z>(a, b, c)` turns by @p angle about the world y axis, then
 * by `b` about the world x axis, then by `c` about the world z axis: it is
 * `rotate(a, y) | rotate(b, x) | rotate(c, z)`. All twelve orders of three
 * axes work, the Tait-Bryan ones such as `<X, Y, Z>` and the proper Euler
 * ones such as `<Z, X, Z>`, as do one or two axes.
 *
 * @note GLM names its orders by the matrix product, which applies the last
 *       axis first: GLM `eulerAngleYXZ(y, x, z)` is `rotate<Z, X, Y>(z, x, y)`.
 *
 * @tparam Axes The axes, in the order they apply; see aest::math::EulerOrder
 * @tparam T The element type, a floating-point type
 * @tparam U The types of @p angles, each @p T
 * @param[in] angle The angle about the first axis, in radians
 * @param[in] angles The angles about the other axes, in radians
 * @return The stage, an aest::math::Rotation.
 */
template <std::size_t... Axes, std::floating_point T, std::same_as<T>... U>
requires(EulerOrder<Axes...> && sizeof...(Axes) == sizeof...(U) + 1)
inline Rotation<T, 3> rotate(const T angle, const U... angles)
{
    constexpr std::array<std::size_t, sizeof...(Axes)> AXES{Axes...};
    const std::array<T, sizeof...(Axes)> values{angle, angles...};
    Mat3<T> basis = Mat3<T>::identity();
    for (std::size_t index = 0; index < AXES.size(); ++index)
        detail::turn_about(basis, AXES[index], values[index]);
    return {basis};
}

/**
 * @brief The Euler angles of a rotation matrix: what rotate() turns back into it.
 *
 * Of the angles that give the matrix, the one it returns has the middle
 * angle in [-pi/2, pi/2] for a Tait-Bryan order such as `<X, Y, Z>`, and in
 * [0, pi] for a proper Euler order such as `<Z, X, Z>`; the others are in
 * [-pi, pi]. In gimbal lock, where the first and last axes line up, only
 * their sum is fixed: the split between them is arbitrary, and the angles
 * still give the matrix.
 *
 * @note GLM `extractEulerAngleYXZ(m, y, x, z)` gives the angles of
 *       `euler_angles<Z, X, Y>(m)`, listed in reverse.
 *
 * @tparam A The first axis to apply
 * @tparam B The second axis
 * @tparam C The third axis
 * @tparam T The element type, a floating-point type
 * @param[in] m The rotation matrix, orthonormal
 * @return The angles about @p A, @p B and @p C, in radians.
 */
template <std::size_t A, std::size_t B, std::size_t C, std::floating_point T>
requires EulerOrder<A, B, C>
inline Vec3<T> euler_angles(const Mat3<T>& m)
{
    // A mirror image swaps the turning sense of every rotation. So an odd
    // order, such as <X, Z, Y>, takes the angles of the even one it maps to,
    // read off the matrix through the same mirror, negated.
    constexpr bool PROPER       = A == C;
    constexpr std::size_t THIRD = PROPER ? 3 - A - B : C;
    constexpr bool EVEN         = B == (A + 1) % 3;
    constexpr T SIGN            = EVEN ? T{1} : T{-1};

    if constexpr (PROPER)
    {
        // m = R_A(c) R_B(b) R_A(a): its row A is (cos b, sin b sin a, sin b cos a)
        // in the mirrored frame. The sign picks the solution with b in [0, pi]
        // once mirrored back.
        const T sinFirst = SIGN * m(A, B);
        const T cosFirst = SIGN * m(A, THIRD);
        const T radius   = std::sqrt(m(A, B) * m(A, B) + m(A, THIRD) * m(A, THIRD));
        const T first    = std::atan2(sinFirst, cosFirst);
        const T middle   = std::atan2(SIGN * radius, m(A, A));
        // The cosine and sine of the first angle, scaled by radius, which
        // atan2 ignores. In gimbal lock the radius is 0 and so are they.
        const bool locked = radius <= T{0};
        const T cosine    = locked ? std::cos(first) : cosFirst;
        const T sine      = locked ? std::sin(first) : sinFirst;
        const T last      = std::atan2(cosine * m(THIRD, B) - sine * m(THIRD, THIRD),
                                       cosine * m(B, B) - sine * m(B, THIRD));
        return Vec3<T>{first, middle, last} * SIGN;
    }
    else
    {
        // m = R_C(c) R_B(b) R_A(a): its row C is (-sin b, sin a cos b, cos a cos b)
        // in the mirrored frame
        const T radius = std::sqrt(m(C, B) * m(C, B) + m(C, C) * m(C, C));
        const T first  = std::atan2(m(C, B), m(C, C));
        const T middle = std::atan2(-m(C, A), radius);
        // The cosine and sine of the first angle, scaled by radius, as above
        const bool locked = radius <= T{0};
        const T cosine    = locked ? std::cos(first) : m(C, C);
        const T sine      = locked ? std::sin(first) : m(C, B);
        const T last =
            std::atan2(sine * m(A, C) - cosine * m(A, B), cosine * m(B, B) - sine * m(B, C));
        return Vec3<T>{first, middle, last} * SIGN;
    }
}

/**
 * @brief The Euler angles of the rotation in the upper-left block of a
 *        transform matrix.
 * @tparam A The first axis to apply
 * @tparam B The second axis
 * @tparam C The third axis
 * @tparam T The element type, a floating-point type
 * @param[in] m The transform, whose upper-left 3x3 block is a rotation
 * @return The angles about @p A, @p B and @p C, in radians, as for a 3x3
 *         matrix.
 */
template <std::size_t A, std::size_t B, std::size_t C, std::floating_point T>
requires EulerOrder<A, B, C>
inline Vec3<T> euler_angles(const Mat4<T>& m)
{
    return euler_angles<A, B, C>(Mat3<T>{m});
}

/**
 * @brief The Euler angles of a rotation stage: what rotate() with the same
 *        axes turns back into it.
 * @tparam A The first axis to apply
 * @tparam B The second axis
 * @tparam C The third axis
 * @tparam T The element type, a floating-point type
 * @param[in] r The stage
 * @return The angles about @p A, @p B and @p C, in radians, as for a 3x3
 *         matrix.
 */
template <std::size_t A, std::size_t B, std::size_t C, std::floating_point T>
requires EulerOrder<A, B, C>
inline Vec3<T> euler_angles(const Rotation<T, 3>& r)
{
    return euler_angles<A, B, C>(r.basis);
}
} // namespace aest::math
