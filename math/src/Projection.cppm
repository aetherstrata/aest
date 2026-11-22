/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Projection.cppm
 * @brief Partition `aest.math:projection`: angles between vectors, their
 *        spherical interpolation, projections and orthonormal bases
 *
 * Unlike GLM, the vectors need no unit length, except for slerp(). proj()
 * and perp() are `constexpr`; the others need `<cmath>` and run at run time.
 */
export module aest.math:projection;

import std;
import :constants;
import :geometric;
import :matrix;
import :vector;
import :shape;

export namespace aest::math
{
/// @name Angles
/// @{

/**
 * @brief The angle between two vectors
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
 * @brief The signed angle from one 2D vector to another
 * @tparam V The type of @p x, vector-like of 2 floating-point elements
 * @tparam Y The type of @p y, of the same shape
 * @param[in] x The vector to turn from, not zero
 * @param[in] y The vector to turn to, not zero
 * @return The angle in radians, -pi to pi, positive counterclockwise.
 */
template <FloatVectorLike V, SameShape<V> Y>
    requires VectorOfSize<V, 2>
inline ValueTypeOf<V> oriented_angle(const V& x, const Y& y)
{
    return std::atan2(x[0] * y[1] - x[1] * y[0], dot(x, y));
}

/**
 * @brief The signed angle from one 3D vector to another about a reference axis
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
    requires VectorOfSize<V, 3>
inline ValueTypeOf<V> oriented_angle(const V& x, const Y& y, const R& reference)
{
    using T                = ValueTypeOf<V>;
    const VectorOf<V> axis = cross(x, y);
    const T magnitude      = std::atan2(length(axis), dot(x, y));
    return dot(reference, axis) < T{0} ? -magnitude : magnitude;
}

/// @}
/// @name Spherical interpolation
/// @{

/**
 * @brief Spherical interpolation between two unit vectors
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
 * @brief The projection of a vector onto another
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
 * @brief The part of a vector perpendicular to another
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
 *        one: a step of Gram-Schmidt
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
 * @brief The nearest orthonormal basis by Gram-Schmidt: column 0 keeps
 *        its direction, column 1 its plane with column 0.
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
