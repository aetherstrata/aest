/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file RotationFunctions.cppm
 * @brief Partition `aest.math:rotation_functions`: the axis and angle of a
 *        rotation, as a quaternion, a matrix or a stage, and the
 *        interpolation of rigid transforms
 *
 * All need `<cmath>` and run at run time.
 */
export module aest.math:rotation_functions;

import std;
import :geometric;
import :matrix;
import :quaternion;
import :stages;
import :vector;
import :shape;

export namespace aest::math
{
/// @name Rotations
/// @{

/**
 * @brief The axis and angle of a rotation, what axis_angle() returns.
 *
 * An aggregate, so it unpacks into a structured binding:
 * `const auto [axis, angle] = axis_angle(q);`.
 *
 * @tparam T The element type
 */
template <std::floating_point T>
struct AxisAngle
{
    Vec3<T> axis; ///< The unit axis.
    T angle{};    ///< The angle in radians, counterclockwise looking down the axis.
};

/**
 * @brief The axis and angle of a rotation: what Quaternion::from_axis_angle()
 *        and rotate() turn back into it.
 *
 * Of the two axis-angle pairs that give a rotation, it returns the one with
 * the angle from 0 to pi; a larger turn comes back as the smaller one about
 * the opposite axis.
 *
 * @tparam T The element type
 * @param[in] q The rotation, unit length
 * @return The axis and an angle from 0 to pi; +z and 0 for the identity,
 *         which has no axis.
 */
template <std::floating_point T>
inline AxisAngle<T> axis_angle(const Quaternion<T>& q)
{
    // q and -q are the same rotation: the one with w >= 0 turns by at most pi
    const auto [x, y, z, w] = q.w() < T{0} ? -q : q;
    const T sinSquared      = x * x + y * y + z * z;
    if (sinSquared <= T{0})
        return {Vec3<T>{T{0}, T{0}, T{1}}, T{0}};

    // asin is the accurate one near the identity, acos near a half turn
    // they switch at a half angle of 1/2 radian, where w is cos(1/2)
    constexpr T cosOneHalf = T{0.87758256189037271611628158260382965199L};
    const T sine           = std::sqrt(sinSquared);
    const T half           = w > cosOneHalf ? std::asin(sine) : std::acos(w);
    return {Vec3<T>{x, y, z} / sine, half * T{2}};
}

/**
 * @brief The axis and angle of a rotation matrix
 * @tparam T The element type
 * @param[in] m The rotation matrix, orthonormal
 * @return The axis and an angle from 0 to pi, as for a quaternion.
 */
template <std::floating_point T>
inline AxisAngle<T> axis_angle(const Mat3<T>& m)
{
    return axis_angle(Quaternion<T>::from_matrix(m));
}

/**
 * @brief The axis and angle of the rotation in the upper-left block of a
 *        transform matrix
 * @tparam T The element type
 * @param[in] m The transform, whose upper-left 3x3 block is a rotation
 * @return The axis and an angle from 0 to pi, as for a quaternion.
 */
template <std::floating_point T>
inline AxisAngle<T> axis_angle(const Mat4<T>& m)
{
    return axis_angle(Mat3<T>{m});
}

/**
 * @brief The axis and angle of a rotation stage
 * @tparam T The element type
 * @param[in] r The stage, as rotate() builds it
 * @return The axis and an angle from 0 to pi, as for a quaternion.
 */
template <std::floating_point T>
inline AxisAngle<T> axis_angle(const Rotation<T, 3>& r)
{
    return axis_angle(r.basis);
}

/**
 * @brief Interpolates between two rigid transforms: the rotations by slerp(),
 *        the translations by lerp().
 * @tparam T The element type
 * @param[in] from The transform at 0, a rotation and a translation
 * @param[in] to The transform at 1, likewise
 * @param[in] t The fraction from @p from to @p to
 * @return The transform between them.
 */
template <std::floating_point T>
inline Mat4<T> interpolate(const Mat4<T>& from, const Mat4<T>& to, const std::type_identity_t<T> t)
{
    const Quaternion<T> turn =
        slerp(Quaternion<T>::from_matrix(from), Quaternion<T>::from_matrix(to), t);
    Mat4<T> result = turn.matrix();
    result[3]      = from[3] + (to[3] - from[3]) * t;
    return result;
}
/// @}
} // namespace aest::math
