/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Rotation.cppm
 * @brief Partition `aest.math:rotation`: angles between vectors, the
 *        rotation between two directions, projections and orthonormal
 *        bases, after GLM's `gtx/vector_angle`, `gtx/quaternion`,
 *        `gtx/rotate_vector`, `gtx/matrix_interpolation`,
 *        `gtx/orthonormalize`, `gtx/projection` and `gtx/perpendicular`.
 *
 * Unlike GLM, the vectors need no unit length, except for slerp(). proj()
 * and perp() are `constexpr`; the others need `<cmath>` and run at run time.
 */
export module aest.math:rotation;

import std;
import :common;
import :constants;
import :geometric;
import :matrix;
import :quaternion;
import :vector;
import :vector_like;

export namespace aest::math
{
/// @name Angles
/// @{

/**
 * @brief The angle between two vectors, GLM `angle`.
 *
 * Kahan's formula, `2 atan2(|x |y| - y |x||, |x |y| + y |x||)`, keeps it
 * accurate near 0 and pi, where GLM's `acos` of the dot product loses half
 * the digits.
 *
 * @tparam V A vector-like type of floating-point elements
 * @tparam Y The type of @p y, like @p V
 * @param[in] x The first vector, not zero
 * @param[in] y The second vector, not zero
 * @return The angle in radians, 0 to pi.
 */
template <FloatVectorLike V, SameShape<V> Y>
inline ValueTypeOf<V> angle(const V& x, const Y& y)
{
    using T                   = ValueTypeOf<V>;
    const VectorOf<V> xScaled = VectorOf<V>{x} * length(y);
    const VectorOf<V> yScaled = VectorOf<V>{y} * length(x);
    return T{2} * std::atan2(length(xScaled - yScaled), length(xScaled + yScaled));
}

/**
 * @brief The signed angle from one 2D vector to another, GLM
 *        `orientedAngle`.
 * @tparam V The type of @p x, vector-like of 2 floating-point elements
 * @tparam Y The type of @p y, of the same shape
 * @param[in] x The vector to turn from, not zero
 * @param[in] y The vector to turn to, not zero
 * @return The angle in radians, -pi to pi, positive counterclockwise.
 */
template <FloatVectorLike V, SameShape<V> Y>
    requires(SIZE_OF<V> == 2)
inline ValueTypeOf<V> oriented_angle(const V& x, const Y& y)
{
    return std::atan2(x[0] * y[1] - x[1] * y[0], dot(x, y));
}

/**
 * @brief The signed angle from one 3D vector to another about a reference
 *        axis, GLM `orientedAngle`.
 * @tparam V The type of @p x, vector-like of 3 floating-point elements
 * @tparam Y The type of @p y, of the same shape
 * @tparam R The type of @p reference, of the same shape
 * @param[in] x The vector to turn from, not zero
 * @param[in] y The vector to turn to, not zero
 * @param[in] reference The axis that gives the sign, of any length
 * @return The angle in radians, -pi to pi, positive counterclockwise
 *         looking down @p reference toward the origin.
 */
template <FloatVectorLike V, SameShape<V> Y, SameShape<V> R>
    requires(SIZE_OF<V> == 3)
inline ValueTypeOf<V> oriented_angle(const V& x, const Y& y, const R& reference)
{
    using T                = ValueTypeOf<V>;
    const VectorOf<V> axis = cross(x, y);
    const T magnitude      = std::atan2(length(axis), dot(x, y));
    return dot(reference, axis) < T{0} ? -magnitude : magnitude;
}
/// @}

/// @name Rotations
/// @{

/**
 * @brief The shortest rotation that turns one direction into another, GLM
 *        `rotation`.
 * @tparam V The type of @p from, vector-like of 3 floating-point elements
 * @tparam U The type of @p to, of the same shape
 * @param[in] from The direction to turn, not zero
 * @param[in] to The direction to turn it to, not zero
 * @return The rotation, unit length; for opposite directions, a half turn
 *         about an axis perpendicular to them.
 */
template <FloatVectorLike V, SameShape<V> U>
    requires(SIZE_OF<V> == 3)
inline Quaternion<ValueTypeOf<V>> rotation(const V& from, const U& to)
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
    const Vec3<T> magnitude = abs(f);
    const Vec3<T> other     = magnitude.x() <= magnitude.y() && magnitude.x() <= magnitude.z()
                                ? Vec3<T>{T{1}, T{0}, T{0}}
                                : (magnitude.y() <= magnitude.z() ? Vec3<T>{T{0}, T{1}, T{0}}
                                                                  : Vec3<T>{T{0}, T{0}, T{1}});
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
 * @brief The axis and angle of a rotation matrix, GLM `axisAngle`.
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
 *        transform matrix, GLM `axisAngle`.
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
 * @brief Interpolates between two rigid transforms, GLM `interpolate`: the
 *        rotations by slerp(), the translations linearly.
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

/**
 * @brief Spherical interpolation between two unit vectors, GLM `slerp`.
 * @tparam V A vector-like type of floating-point elements
 * @tparam Y The type of @p to, like @p V
 * @param[in] from The vector at 0, unit length
 * @param[in] to The vector at 1, unit length, not opposite @p from
 * @param[in] t The fraction of the angle from @p from to @p to
 * @return The vector turned by that fraction, unit length; linear for
 *         nearly equal vectors, where the turn is too small to divide by.
 */
template <FloatVectorLike V, SameShape<V> Y>
inline VectorOf<V> slerp(const V& from, const Y& to, const std::type_identity_t<ValueTypeOf<V>> t)
{
    using T            = ValueTypeOf<V>;
    const T turn       = angle(from, to);
    const T sine       = std::sin(turn);
    const bool tiny    = sine <= EPSILON<T>;
    const T fromWeight = tiny ? T{1} - t : std::sin((T{1} - t) * turn) / sine;
    const T toWeight   = tiny ? t : std::sin(t * turn) / sine;
    return VectorOf<V>{from} * fromWeight + VectorOf<V>{to} * toWeight;
}
/// @}

/// @name Projections and orthonormal bases
/// @{

/**
 * @brief The projection of a vector onto another, GLM `proj`.
 * @tparam V A vector-like type of floating-point elements
 * @tparam N The type of @p onto, like @p V
 * @param[in] x The vector to project
 * @param[in] onto The vector to project onto, not zero
 * @return The part of @p x along @p onto.
 */
template <FloatVectorLike V, SameShape<V> N>
constexpr VectorOf<V> proj(const V& x, const N& onto)
{
    return VectorOf<V>{onto} * (dot(x, onto) / dot(onto, onto));
}

/**
 * @brief The part of a vector perpendicular to another, GLM `perp`.
 * @tparam V A vector-like type of floating-point elements
 * @tparam N The type of @p normal, like @p V
 * @param[in] x The vector
 * @param[in] normal The vector to remove the part along, not zero
 * @return `x - proj(x, normal)`.
 */
template <FloatVectorLike V, SameShape<V> N>
constexpr VectorOf<V> perp(const V& x, const N& normal)
{
    return VectorOf<V>{x} - proj(x, normal);
}

/**
 * @brief A unit vector perpendicular to another, in the plane of a second
 *        one: a step of Gram-Schmidt, GLM `orthonormalize`.
 * @tparam V A vector-like type of floating-point elements
 * @tparam N The type of @p normal, like @p V
 * @param[in] x The vector to straighten, not parallel to @p normal
 * @param[in] normal The vector to make it perpendicular to, not zero
 * @return `normalize(perp(x, normal))`.
 */
template <FloatVectorLike V, SameShape<V> N>
inline VectorOf<V> orthonormalize(const V& x, const N& normal)
{
    return normalize(perp(x, normal));
}

/**
 * @brief The nearest orthonormal basis by Gram-Schmidt, GLM
 *        `orthonormalize`: column 0 keeps its direction, column 1 its plane
 *        with column 0.
 * @tparam T The element type
 * @param[in] m The matrix, its columns linearly independent
 * @return The orthonormal matrix.
 */
template <std::floating_point T>
inline Mat3<T> orthonormalize(const Mat3<T>& m)
{
    const Vec3<T> x = normalize(m[0]);
    const Vec3<T> y = orthonormalize(m[1], x);
    const Vec3<T> z = normalize(m[2] - x * dot(x, m[2]) - y * dot(y, m[2]));
    return {x, y, z};
}
/// @}
} // namespace aest::math
