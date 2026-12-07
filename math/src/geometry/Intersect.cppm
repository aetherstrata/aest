/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Intersect.cppm
 * @brief Partition `aest.math:intersect`: rays, lines, segments, planes,
 *        spheres and triangles, where they meet and their closest points.
 *
 * `intersect(ray, shape)` returns a `std::optional`: empty on a miss,
 * otherwise where along the ray the hit is. Positions along rays and lines
 * are parameters `t` of `origin + t * direction`, so they are distances when
 * the direction has unit length, and need no unit length otherwise. Those
 * that need a square root, the spheres and Triangle::normal(), run at run
 * time; the others are `constexpr`.
 */
export module aest.math:intersect;

import std;
import :geometric;
import :kinds;
import :vector;

export namespace aest::math
{
/// @name Shapes
/// @{

/**
 * @brief A ray: the points `origin + t * direction` for `t >= 0`.
 *
 * Its origin is an aest::math::Point and its direction an
 * aest::math::Direction, so each moves by its kind; plain vectors build it.
 *
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension, 3 by default
 */
template <std::floating_point T, std::size_t N = 3>
struct Ray
{
    Point<T, N> origin;        ///< Where it starts.
    Direction<T, N> direction; ///< Where it heads, of any non-zero length.

    /** @brief The ray from the origin along no direction. */
    constexpr Ray() noexcept = default;

    /**
     * @brief The ray from a point along a direction.
     * @param[in] from Where it starts
     * @param[in] heading Where it heads, of any non-zero length
     */
    constexpr Ray(const Vector<T, N>& from, const Vector<T, N>& heading) noexcept
        : origin(from)
        , direction(heading)
    {}

    /**
     * @brief A point along the ray. @param[in] t The parameter
     * @return `origin + t * direction`.
     */
    [[nodiscard]] constexpr Point<T, N> at(const T t) const noexcept
    {
        return origin + direction * t;
    }
};

/**
 * @brief A line: the points `origin + t * direction` for every `t`.
 *
 * Its origin is an aest::math::Point and its direction an
 * aest::math::Direction, so each moves by its kind; plain vectors build it.
 *
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension, 3 by default
 */
template <std::floating_point T, std::size_t N = 3>
struct Line
{
    Point<T, N> origin;        ///< A point on it.
    Direction<T, N> direction; ///< Its direction, of any non-zero length.

    /** @brief The line through the origin along no direction. */
    constexpr Line() noexcept = default;

    /**
     * @brief The line through a point along a direction.
     * @param[in] through A point on it
     * @param[in] heading Its direction, of any non-zero length
     */
    constexpr Line(const Vector<T, N>& through, const Vector<T, N>& heading) noexcept
        : origin(through)
        , direction(heading)
    {}

    /**
     * @brief A point on the line. @param[in] t The parameter
     * @return `origin + t * direction`.
     */
    [[nodiscard]] constexpr Point<T, N> at(const T t) const noexcept
    {
        return origin + direction * t;
    }
};

/**
 * @brief A segment: the points between two ends.
 *
 * Its ends are aest::math::Point; plain vectors build it.
 *
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension, 3 by default
 */
template <std::floating_point T, std::size_t N = 3>
struct Segment
{
    Point<T, N> start; ///< One end.
    Point<T, N> end;   ///< The other end.

    /** @brief The segment of both ends at the origin. */
    constexpr Segment() noexcept = default;

    /**
     * @brief The segment between two points.
     * @param[in] from One end
     * @param[in] to The other end
     */
    constexpr Segment(const Vector<T, N>& from, const Vector<T, N>& to) noexcept
        : start(from)
        , end(to)
    {}
};

/**
 * @brief A plane, a line in 2D: the points `p` with `dot(normal, p) == distance`.
 *
 * Its normal is an aest::math::Normal; plain vectors build it.
 *
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension, 3 by default
 */
template <std::floating_point T, std::size_t N = 3>
struct Plane
{
    Normal<T, N> normal; ///< Its normal, of any non-zero length.
    T distance{};        ///< Its distance from the origin along the normal, in units of its length.

    /** @brief The plane of no normal. */
    constexpr Plane() noexcept = default;

    /**
     * @brief The plane of a normal at a distance from the origin.
     * @param[in] facing Its normal, of any non-zero length
     * @param[in] offset Its distance from the origin along @p facing, in
     *            units of its length
     */
    constexpr Plane(const Vector<T, N>& facing, const T offset) noexcept
        : normal(facing)
        , distance(offset)
    {}

    /**
     * @brief The plane through a point. @param[in] point A point on it
     * @param[in] normal Its normal, of any non-zero length
     * @return The plane.
     */
    [[nodiscard]] static constexpr Plane through(const Vector<T, N>& point,
                                                 const Vector<T, N>& normal) noexcept
    {
        return {normal, dot(normal, point)};
    }

    /**
     * @brief A normal then a point, the wrong way round: does not compile.
     *        Only marked kinds pick it, never plain vectors or braces.
     * @tparam M The type of @p normal, aest::math::Normal
     * @tparam P The type of @p point, aest::math::Point
     * @param[in] normal The normal, given first
     * @param[in] point The point, given second
     * @return Nothing: deleted.
     */
    template <typename M, typename P>
    requires(std::same_as<M, Normal<T, N>> && std::same_as<P, Point<T, N>>)
    static Plane through(const M& normal, const P& point) = delete;
};

/**
 * @brief A sphere, a circle in 2D.
 *
 * Its center is an aest::math::Point; a plain vector builds it.
 *
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension, 3 by default
 */
template <std::floating_point T, std::size_t N = 3>
struct Sphere
{
    Point<T, N> center; ///< Its center.
    T radius{};         ///< Its radius.

    /** @brief The sphere of no radius at the origin. */
    constexpr Sphere() noexcept = default;

    /**
     * @brief The sphere about a point.
     * @param[in] middle Its center
     * @param[in] size Its radius
     */
    constexpr Sphere(const Vector<T, N>& middle, const T size) noexcept
        : center(middle)
        , radius(size)
    {}
};

/**
 * @brief A triangle in 3D, counterclockwise from the side its normal faces.
 *
 * Its corners are aest::math::Point, so their differences are directions;
 * plain vectors build it.
 *
 * @tparam T The element type, a floating-point type
 */
template <std::floating_point T>
struct Triangle
{
    Point<T, 3> a; ///< The first corner.
    Point<T, 3> b; ///< The second corner.
    Point<T, 3> c; ///< The third corner.

    /** @brief The triangle of all its corners at the origin. */
    constexpr Triangle() noexcept = default;

    /**
     * @brief The triangle of three corners.
     * @param[in] first The first corner
     * @param[in] second The second corner
     * @param[in] third The third corner
     */
    constexpr Triangle(const Vec3<T>& first, const Vec3<T>& second, const Vec3<T>& third) noexcept
        : a(first)
        , b(second)
        , c(third)
    {}

    /**
     * @brief The unit normal of the triangle, not degenerate.
     *
     * Where the length does not matter, or should weigh by area, the cross
     * product of two edges is the same normal without the square root,
     * twice the area long: `cross(b - a, c - a)`.
     *
     * @return The unit normal, facing the side the corners turn counterclockwise from.
     */
    [[nodiscard]] inline Normal<T, 3> normal() const noexcept
    {
        return normalize(cross(b - a, c - a));
    }
};

/// @}
/// @name Intersections
/// @{

/**
 * @brief Where a ray or a line meets a triangle.
 * @tparam T The element type
 */
template <std::floating_point T>
struct TriangleHit
{
    T distance{};        ///< The parameter `t` of the point along the ray or line.
    Vec2<T> barycentric; ///< The weights `u` of `b` and `v` of `c`: the point is `(1 - u - v) a + u
                         ///< b + v c`.
};

/**
 * @brief Where a line crosses a sphere, entering and leaving; both are the
 *        same where it touches it.
 * @tparam T The element type
 */
template <std::floating_point T>
struct SphereHits
{
    T entry{}; ///< The parameter `t` where it enters, the smaller one.
    T exit{};  ///< The parameter `t` where it leaves.
};

/**
 * @brief Where a line meets a plane
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] line The line
 * @param[in] plane The plane
 * @return The parameter `t` of the point, or nothing if they are parallel.
 */
template <std::floating_point T, std::size_t N>
constexpr std::optional<T> intersect(const Line<T, N>& line, const Plane<T, N>& plane)
{
    const T facing = dot(plane.normal, line.direction);
    if (facing == T{0})
        return std::nullopt;
    return (plane.distance - dot(plane.normal, line.origin)) / facing;
}

/**
 * @brief Where a ray meets a plane
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] ray The ray
 * @param[in] plane The plane
 * @return The parameter `t >= 0` of the point, or nothing if the ray is
 *         parallel to the plane or heads away from it.
 */
template <std::floating_point T, std::size_t N>
constexpr std::optional<T> intersect(const Ray<T, N>& ray, const Plane<T, N>& plane)
{
    const T facing = dot(plane.normal, ray.direction);
    if (facing == T{0})
        return std::nullopt;
    const T t = (plane.distance - dot(plane.normal, ray.origin)) / facing;
    if (t < T{0})
        return std::nullopt;
    return t;
}

/**
 * @brief Where a line crosses a sphere
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] line The line
 * @param[in] sphere The sphere
 * @return The parameters where it enters and leaves, or nothing if it
 *         passes by.
 */
template <std::floating_point T, std::size_t N>
inline std::optional<SphereHits<T>> intersect(const Line<T, N>& line, const Sphere<T, N>& sphere)
{
    // |origin + t direction - center|^2 = radius^2, a quadratic in t
    const Vector<T, N> toCenter = sphere.center - line.origin;
    const T a                   = dot(line.direction, line.direction);
    const T halfB               = dot(line.direction, toCenter);
    const T c                   = dot(toCenter, toCenter) - sphere.radius * sphere.radius;
    const T discriminant        = halfB * halfB - a * c;
    if (discriminant < T{0})
        return std::nullopt;
    const T root    = std::sqrt(discriminant);
    const T inverse = T{1} / a;
    return SphereHits<T>{(halfB - root) * inverse, (halfB + root) * inverse};
}

/**
 * @brief Where a ray first meets a sphere
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] ray The ray
 * @param[in] sphere The sphere
 * @return The parameter `t >= 0` of the first point, where it leaves if it
 *         starts inside, or nothing if it misses.
 */
template <std::floating_point T, std::size_t N>
inline std::optional<T> intersect(const Ray<T, N>& ray, const Sphere<T, N>& sphere)
{
    // As for a line, without building its two hits: GCC keeps a nested
    // std::optional in memory, which costs more than the test itself
    const Vector<T, N> toCenter = sphere.center - ray.origin;
    const T a                   = dot(ray.direction, ray.direction);
    const T halfB               = dot(ray.direction, toCenter);
    const T c                   = dot(toCenter, toCenter) - sphere.radius * sphere.radius;
    const T discriminant        = halfB * halfB - a * c;
    if (discriminant < T{0})
        return std::nullopt;
    const T root  = std::sqrt(discriminant);
    const T entry = halfB - root;
    const T exit  = halfB + root;
    if (exit < T{0})
        return std::nullopt;
    return (entry >= T{0} ? entry : exit) / a;
}
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief Where a line or a ray meets a triangle, from either side, by
 *        Möller and Trumbore's method: what both intersect() overloads run,
 *        so neither unwraps the other's std::optional.
 * @tparam RAY Whether to miss points behind the origin
 * @tparam T The element type
 * @param[in] origin The origin of the line or ray
 * @param[in] direction Its direction
 * @param[in] triangle The triangle
 * @return The parameter and the barycentric coordinates of the point, or
 *         nothing if they miss.
 */
template <bool RAY, std::floating_point T>
constexpr std::optional<TriangleHit<T>> meet_triangle(const Vec3<T>& origin,
                                                      const Vec3<T>& direction,
                                                      const Triangle<T>& triangle)
{
    const Direction edge1 = triangle.b - triangle.a;
    const Direction edge2 = triangle.c - triangle.a;
    const Vec3<T> pVector = cross(direction, edge2);
    const T determinant   = dot(edge1, pVector);
    if (determinant == T{0})
        return std::nullopt;

    // The bounds are tested on u and v scaled by |determinant|, so a miss
    // returns before the division; the sign makes them positive either side
    const T sign          = determinant < T{0} ? T{-1} : T{1};
    const T size          = determinant * sign;
    const Vec3<T> tVector = origin - triangle.a;
    const T u             = dot(tVector, pVector) * sign;
    if (u < T{0} || u > size)
        return std::nullopt;
    const Vec3<T> qVector = cross(tVector, edge1);
    const T v             = dot(direction, qVector) * sign;
    if (v < T{0} || u + v > size)
        return std::nullopt;
    const T scaledT = dot(edge2, qVector) * sign;
    if (RAY && scaledT < T{0})
        return std::nullopt;
    const T inverse = T{1} / size;
    return TriangleHit<T>{scaledT * inverse, Vec2<T>{u * inverse, v * inverse}};
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief Where a line meets a triangle from either side, by Möller and Trumbore's method.
 * @tparam T The element type
 * @param[in] line The line
 * @param[in] triangle The triangle
 * @return The parameter and the barycentric coordinates of the point, or
 *         nothing if they miss or are parallel.
 */
template <std::floating_point T>
constexpr std::optional<TriangleHit<T>> intersect(const Line<T, 3>& line,
                                                  const Triangle<T>& triangle)
{
    return detail::meet_triangle<false>(line.origin, line.direction, triangle);
}

/**
 * @brief Where a ray meets a triangle, from either side
 * @tparam T The element type
 * @param[in] ray The ray
 * @param[in] triangle The triangle
 * @return The parameter `t >= 0` and the barycentric coordinates of the
 *         point, or nothing if it misses.
 */
template <std::floating_point T>
constexpr std::optional<TriangleHit<T>> intersect(const Ray<T, 3>& ray, const Triangle<T>& triangle)
{
    return detail::meet_triangle<true>(ray.origin, ray.direction, triangle);
}

/// @}
/// @name Closest points
/// @{

/**
 * @brief The point of a line closest to a point
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] line The line
 * @param[in] point The point
 * @return The foot of the perpendicular from @p point.
 */
template <std::floating_point T, std::size_t N>
constexpr Point<T, N> closest_point(const Line<T, N>& line, const Vector<T, N>& point)
{
    return line.at(dot(point - line.origin, line.direction) / dot(line.direction, line.direction));
}

/**
 * @brief The point of a ray closest to a point
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] ray The ray
 * @param[in] point The point
 * @return The foot of the perpendicular from @p point, or the origin if it
 *         falls behind it.
 */
template <std::floating_point T, std::size_t N>
constexpr Point<T, N> closest_point(const Ray<T, N>& ray, const Vector<T, N>& point)
{
    const T t = dot(point - ray.origin, ray.direction) / dot(ray.direction, ray.direction);
    return ray.at(std::max(t, T{0}));
}

/**
 * @brief The point of a segment closest to a point
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] segment The segment, its ends apart
 * @param[in] point The point
 * @return The foot of the perpendicular from @p point, or the nearer end if
 *         it falls outside.
 */
template <std::floating_point T, std::size_t N>
constexpr Point<T, N> closest_point(const Segment<T, N>& segment, const Vector<T, N>& point)
{
    const Direction<T, N> along = segment.end - segment.start;
    const T t                   = dot(point - segment.start, along) / dot(along, along);
    return segment.start + along * std::clamp(t, T{0}, T{1});
}

/**
 * @brief The point of a plane closest to a point
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] plane The plane
 * @param[in] point The point
 * @return The foot of the perpendicular from @p point.
 */
template <std::floating_point T, std::size_t N>
constexpr Point<T, N> closest_point(const Plane<T, N>& plane, const Vector<T, N>& point)
{
    const T above = (dot(plane.normal, point) - plane.distance) / dot(plane.normal, plane.normal);
    return Point<T, N>{point - plane.normal * above};
}
/// @}
} // namespace aest::math
