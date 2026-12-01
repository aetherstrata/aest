/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Coordinates.cppm
 * @brief Partition `aest.math:coordinates`: polar coordinates of 2D and
 *        3D points, and the points of polar coordinates.
 *
 * All need `<cmath>` and run at run time.
 */
export module aest.math:coordinates;

import std;
import :geometric;
import :vector;
import :shape;

export namespace aest::math
{
/**
 * @brief Polar coordinates of a 2D point
 * @tparam V The type of @p p, vector-like of 2 floating-point elements
 * @param[in] p The point
 * @return The angle from +x toward +y, -pi to pi, and the distance from the origin
 */
template <FloatVectorLike V>
    requires VectorOfSize<V, 2>
inline VectorOf<V> polar(const V& p)
{
    const auto [x, y] = p;
    return {std::atan2(y, x), length(p)};
}

/**
 * @brief The 2D point of polar coordinates
 * @tparam V The type of @p coordinates, vector-like of 2 floating-point elements
 * @param[in] coordinates The angle from +x toward +y, in radians, and the
 *                        distance from the origin
 * @return The point.
 */
template <FloatVectorLike V>
    requires VectorOfSize<V, 2>
inline VectorOf<V> euclidean(const V& coordinates)
{
    const auto [angle, radius] = VectorOf<V>{coordinates};
    return {radius * std::cos(angle), radius * std::sin(angle)};
}

/**
 * @brief Polar coordinates of a 3D point
 *
 * @remarks Unlike GLM, whose third component is the xz distance of the unit vector,
 *          here it is the length, so `euclidean(polar(p)) == p`.
 *
 * @tparam V The type of @p p, vector-like of 3 floating-point elements
 * @param[in] p The point, not the origin
 * @return The latitude, the angle above the xz plane, -pi/2 to pi/2; the
 *         longitude, the angle about y from +z toward +x, -pi to pi; and the
 *         distance from the origin.
 */
template <FloatVectorLike V>
    requires VectorOfSize<V, 3>
inline VectorOf<V> polar(const V& p)
{
    using T              = ValueTypeOf<V>;
    const auto [x, y, z] = VectorOf<V>{p};
    const T radius       = length(p);
    return {std::asin(std::clamp(y / radius, T{-1}, T{1})), std::atan2(x, z), radius};
}

/**
 * @brief The unit vector of a latitude and a longitude
 *
 * The point on the unit sphere, same as `euclidean(Vec3{latitude, longitude, 1})`.
 *
 * @tparam V The type of @p angles, vector-like of 2 floating-point elements
 * @param[in] angles The latitude and the longitude, in radians, as polar()
 *                   gives them
 * @return The point on the unit sphere.
 */
template <FloatVectorLike V>
    requires VectorOfSize<V, 2>
inline Vec3<ValueTypeOf<V>> unit_sphere(const V& angles)
{
    using T                          = ValueTypeOf<V>;
    const auto [latitude, longitude] = VectorOf<V>{angles};
    const T cosLatitude              = std::cos(latitude);
    return {cosLatitude * std::sin(longitude), std::sin(latitude),
            cosLatitude * std::cos(longitude)};
}

/**
 * @brief The point of polar coordinates, as polar() gives them.
 * @tparam V The type of @p coordinates, vector-like of 3 floating-point elements
 * @param[in] coordinates The latitude and the longitude, in radians, and the
 *                        distance from the origin
 * @return The point.
 */
template <FloatVectorLike V>
    requires VectorOfSize<V, 3>
inline VectorOf<V> euclidean(const V& coordinates)
{
    using T                                  = ValueTypeOf<V>;
    const auto [latitude, longitude, radius] = coordinates;
    return unit_sphere(Vec2<T>{latitude, longitude}) * radius;
}
} // namespace aest::math
