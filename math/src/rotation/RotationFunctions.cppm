/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file RotationFunctions.cppm
 * @brief Partition `aest.math:rotation_functions`: the rotation between two
 *        directions, the axis and angle of a rotation matrix, and the
 *        interpolation of rigid transforms
 *
 * The rotations are quaternions, unlike the aest::math::Rotation stage that
 * rotate() builds. All need `<cmath>` and run at run time.
 */
export module aest.math:rotation_functions;

import std;
import :common;
import :constants;
import :geometric;
import :matrix;
import :quaternion;
import :vector;
import :shape;

export namespace aest::math
{
/// @name Rotations
/// @{

/**
 * @brief The shortest rotation that turns one direction into another
 * @tparam V The type of @p from, vector-like of 3 floating-point elements
 * @tparam U The type of @p to, of the same shape
 * @param[in] from The direction to turn, not zero
 * @param[in] to The direction to turn it to, not zero
 * @return The rotation, unit length; for opposite directions, a half turn
 *         about an axis perpendicular to them.
 */
template <FloatVectorLike V, SameShape<V> U>
    requires VectorOfSize<V, 3>
inline Quaternion<ValueTypeOf<V>> rotation_between(const V& from, const U& to)
{
    using T = ValueTypeOf<V>;

    // (|from||to| + from.to, from x to) is the rotation by the angle between
    // them, at twice the length of a unit one: normalizing halves the angle.
    // Only for opposite directions is all of it lost to rounding.
    const T lengths = std::sqrt(length2(from) * length2(to));
    const Quaternion<T> raw{lengths + dot(from, to), cross(from, to)};
    const T tolerance = lengths * EPSILON<T> * T{4};
    if (length2(raw) > tolerance * tolerance)
        return normalize(raw);

    // Opposite: any perpendicular axis will do. Cross with the coordinate
    // axis least aligned with `from`, which cannot be parallel to it.
    const Vec3<T> f{from};
    const auto [mx, my, mz] = abs(f);
    const Vec3<T> other = mx <= my && mx <= mz
                            ? Vec3<T>{T{1}, T{0}, T{0}}
                            : (my <= mz ? Vec3<T>{T{0}, T{1}, T{0}} : Vec3<T>{T{0}, T{0}, T{1}});
    return Quaternion<T>{T{0}, normalize(cross(f, other))};
}

/**
 * @brief The axis and angle of a rotation, what axis_angle() returns.
 * @tparam T The element type
 */
template <std::floating_point T>
struct AxisAngle
{
    Vec3<T> axis; ///< The unit axis.
    T angle{};    ///< The angle in radians, counterclockwise looking down the axis.
};

/**
 * @brief The axis and angle of a rotation matrix
 * @tparam T The element type
 * @param[in] m The rotation matrix, orthonormal
 * @return The axis and an angle from 0 to pi; +z and 0 for the identity,
 *         which has no axis.
 */
template <std::floating_point T>
inline AxisAngle<T> axis_angle(const Mat3<T>& m)
{
    const Quaternion<T> q        = Quaternion<T>::from_matrix(m);
    const Quaternion<T> positive = q.w() < T{0} ? -q : q;
    return {axis(positive), angle(positive)};
}

/**
 * @brief The axis and angle of the rotation in the upper-left block of a
 *        transform matrix
 * @tparam T The element type
 * @param[in] m The transform, whose upper-left 3x3 block is a rotation
 * @return The axis and an angle from 0 to pi, as for a 3x3 matrix.
 */
template <std::floating_point T>
inline AxisAngle<T> axis_angle(const Mat4<T>& m)
{
    return axis_angle(Mat3<T>{m});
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
