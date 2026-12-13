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
    const VectorOf<V> xScaled = x * length(y);
    const VectorOf<V> yScaled = y * length(x);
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
inline ValueTypeOf<V> signed_angle(const V& x, const Y& y)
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
inline ValueTypeOf<V> signed_angle(const V& x, const Y& y, const R& reference)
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
 * @return The interpolated vector. Spherical interpolation preserves unit length.
 *         When the sine of the angle is too small, linear interpolation is used
 *         for stable spherical weights.
 */
template <FloatVectorLike V, SameShape<V> Y>
inline VectorOf<V> slerp(const V& from, const Y& to, const std::type_identity_t<ValueTypeOf<V>> t)
{
    using T = ValueTypeOf<V>;

    // The dot-product formulation is faster for most angles but becomes inaccurate
    // near pi. Switch to the half-angle formulation only for turns greater than
    // approximately 154 degrees.
    constexpr T farthestByCosine{-0.9F};

    // For unit vectors, the dot product gives cos(turn). It is clamped to account
    // for rounding errors that might otherwise take it outside [-1, 1].
    T cosine = std::clamp(dot(from, to), T{-1}, T{1});
    T sine   = T{0};
    T turn   = T{0};

    // Using sin((1 - t) turn) = sin(turn) cos(t turn) - cos(turn) sin(t turn)
    // avoids a second sine evaluation when computing the interpolation weights.
    if (cosine >= farthestByCosine)
    {
        // acos of the cosine loses digits for small turns but the weights
        // then barely depend on the turn, so they keep theirs.
        sine = std::sqrt((T{1} - cosine) * (T{1} + cosine));
        turn = std::acos(cosine);
    }
    else
    {
        // Near pi, cos(turn) differs from -1 only quadratically in pi - turn,
        // making the small sine sensitive to rounding errors.
        //
        // For unit vectors, these lengths encode the half-angle directly:
        //   apart    = 2 sin(turn / 2)
        //   together = 2 cos(turn / 2)
        //
        // They allow us to recover the angle and its sine and cosine without
        // relying on the poorly conditioned dot product.
        const T apart          = length(from - to);
        const T together       = length(from + to);
        const T inverseSquares = T{1} / (apart * apart + together * together);

        sine   = T{2} * apart * together * inverseSquares;
        cosine = (together - apart) * (together + apart) * inverseSquares;
        turn   = T{2} * std::atan2(apart, together);
    }

    if (sine <= EPSILON<T>)
        return from * (T{1} - t) + to * t;

    const T toWeight = std::sin(t * turn) / sine;
    return from * (std::cos(t * turn) - cosine * toWeight) + to * toWeight;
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
    return onto * (dot(x, onto) / dot(onto, onto));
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
    return x - proj(x, normal);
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
