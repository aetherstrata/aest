/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Kinds.cppm
 * @brief Partition `aest.math:kinds`: what a vector stands for in a
 *        transform, aest::math::Point, aest::math::Direction or
 *        aest::math::Normal; point(), direction() and normal(), which
 *        mark one; and the arithmetic whose result keeps a kind.
 */
export module aest.math:kinds;

import std;
import :geometric;
import :vector;
import :shape;

namespace aest::math::detail
{
/**
 * @brief A kind as the vector it is, for the arithmetic of kinds to reach
 *        that of vectors without picking its own overloads again.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] value The point, direction or normal
 * @return The same value, as an aest::math::Vector.
 */
template <typename T, std::size_t N>
constexpr const Vector<T, N>& as_vector(const Vector<T, N>& value) noexcept
{
    return value;
}
} // namespace aest::math::detail

export namespace aest::math
{
/// @name What a vector stands for in a transform
/// @{

/**
 * @brief A position, which translations move: what point() returns.
 *
 * A plain vector does not say whether a transform should move it, so the
 * pipeline takes points, directions and normals marked as such, and keeps
 * the mark through a chain: `point(p) | model | view` is a point. Each kind
 * is an aest::math::Vector, with its members, `x()`, `y()`, `z()`, swizzles and
 * iteration, and works wherever a vector does. Arithmetic keeps a kind where
 * the result always has one, `b - a` of two points is a direction, and
 * gives a plain vector otherwise.
 *
 * A kind exists in any dimension, as the parts of shapes do, and its
 * arithmetic with it; only 2D and 3D kinds pipe, as the stages do, and a
 * 4D one is never taken for 3D homogeneous coordinates.
 *
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
struct Point : Vector<T, N>
{
    /** @brief The constructors of aest::math::Vector: `Point<float, 3>{1, 2, 3}`. */
    using Vector<T, N>::Vector;

    /** @brief The origin. */
    constexpr Point() noexcept = default;

    /**
     * @brief Marks a vector as a point, as point() does.
     * @param[in] vector The components
     */
    explicit constexpr Point(const Vector<T, N>& vector) noexcept
        : Vector<T, N>(vector)
    {}
};

/**
 * @brief Deduces a point from its components, as `Vec3` does:
 *        `Point{0.F, 0.F, -5.F}` is a `Point<float, 3>`.
 * @tparam T The type of the first component
 * @tparam U The types of the others, the same
 */
template <Arithmetic T, std::same_as<T>... U>
Point(T, U...) -> Point<T, 1 + sizeof...(U)>;

/**
 * @brief Deduces a point from a vector, or from another kind.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
Point(const Vector<T, N>&) -> Point<T, N>;

/**
 * @brief Deduces a point from a swizzle.
 * @tparam V The type of the swizzle
 */
template <VectorLike V>
requires(!std::derived_from<V, VectorOf<V>>)
Point(const V&) -> Point<ValueTypeOf<V>, SIZE_OF<V>>;

/**
 * @brief A direction or displacement, such as a velocity, which
 *        translations leave alone: what direction() returns.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
struct Direction : Vector<T, N>
{
    /** @brief The constructors of aest::math::Vector: `Direction<float, 3>{1, 2, 3}`. */
    using Vector<T, N>::Vector;

    /** @brief The zero direction. */
    constexpr Direction() noexcept = default;

    /**
     * @brief Marks a vector as a direction, as direction() does.
     * @param[in] vector The components
     */
    explicit constexpr Direction(const Vector<T, N>& vector) noexcept
        : Vector<T, N>(vector)
    {}
};

/**
 * @brief Deduces a direction from its components, as `Vec3` does:
 *        `Direction{0.F, 1.F}` is a `Direction<float, 2>`.
 * @tparam T The type of the first component
 * @tparam U The types of the others, the same
 */
template <Arithmetic T, std::same_as<T>... U>
Direction(T, U...) -> Direction<T, 1 + sizeof...(U)>;

/**
 * @brief Deduces a direction from a vector, or from another kind.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
Direction(const Vector<T, N>&) -> Direction<T, N>;

/**
 * @brief Deduces a direction from a swizzle.
 * @tparam V The type of the swizzle
 */
template <VectorLike V>
requires(!std::derived_from<V, VectorOf<V>>)
Direction(const V&) -> Direction<ValueTypeOf<V>, SIZE_OF<V>>;

/**
 * @brief A surface normal, which transforms by the inverse transpose so
 *        that it stays perpendicular to the surface: what normal() returns.
 *
 * Transforms do not renormalize it; call normalize() on the result when a
 * scale or shear took part.
 *
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
struct Normal : Vector<T, N>
{
    /** @brief The constructors of aest::math::Vector: `Normal<float, 3>{1, 2, 3}`. */
    using Vector<T, N>::Vector;

    /** @brief The zero normal. */
    constexpr Normal() noexcept = default;

    /**
     * @brief Marks a vector as a normal, as normal() does.
     * @param[in] vector The components
     */
    explicit constexpr Normal(const Vector<T, N>& vector) noexcept
        : Vector<T, N>(vector)
    {}
};

/**
 * @brief Deduces a normal from its components, as `Vec3` does:
 *        `Normal{0.F, 1.F, 0.F}` is a `Normal<float, 3>`.
 * @tparam T The type of the first component
 * @tparam U The types of the others, the same
 */
template <Arithmetic T, std::same_as<T>... U>
Normal(T, U...) -> Normal<T, 1 + sizeof...(U)>;

/**
 * @brief Deduces a normal from a vector, or from another kind.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
Normal(const Vector<T, N>&) -> Normal<T, N>;

/**
 * @brief Deduces a normal from a swizzle.
 * @tparam V The type of the swizzle
 */
template <VectorLike V>
requires(!std::derived_from<V, VectorOf<V>>)
Normal(const V&) -> Normal<ValueTypeOf<V>, SIZE_OF<V>>;

/**
 * @brief Marks a vector-like value as a point, for the pipeline.
 * @tparam V The vector-like type, of 2 or 3 components
 * @param[in] value The coordinates
 * @return The point.
 */
template <VectorOfSize<2, 3> V>
constexpr Point<ValueTypeOf<V>, SIZE_OF<V>> point(const V& value)
{
    return Point<ValueTypeOf<V>, SIZE_OF<V>>{value};
}

/**
 * @brief Marks a vector-like value as a direction, for the pipeline.
 * @tparam V The vector-like type, of 2 or 3 components
 * @param[in] value The components
 * @return The direction.
 */
template <VectorOfSize<2, 3> V>
constexpr Direction<ValueTypeOf<V>, SIZE_OF<V>> direction(const V& value)
{
    return Direction<ValueTypeOf<V>, SIZE_OF<V>>{value};
}

/**
 * @brief Marks a vector-like value as a surface normal, for the pipeline.
 * @tparam V The vector-like type, of 2 or 3 components
 * @param[in] value The components
 * @return The normal.
 */
template <VectorOfSize<2, 3> V>
constexpr Normal<ValueTypeOf<V>, SIZE_OF<V>> normal(const V& value)
{
    return Normal<ValueTypeOf<V>, SIZE_OF<V>>{value};
}
/// @}
/// @name Arithmetic that keeps the kind
/// Where the result of an operation is always of one kind, it is of that
/// kind, and pipes as such: `(b - a) | model` moves the difference of two
/// points as a direction. Any other arithmetic on kinds, such as the sum of
/// two points, gives a plain vector, as it does on vectors.
/// @{

/**
 * @brief The displacement from one point to another.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The point to reach
 * @param[in] rhs The point to start from
 * @return The direction from @p rhs to @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N> operator-(const Point<T, N>& lhs, const Point<T, N>& rhs) noexcept
{
    return Direction<T, N>{detail::as_vector(lhs) - detail::as_vector(rhs)};
}

/**
 * @brief A point moved by a displacement.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The point
 * @param[in] rhs The displacement
 * @return The moved point.
 */
template <Arithmetic T, std::size_t N>
constexpr Point<T, N> operator+(const Point<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return Point<T, N>{detail::as_vector(lhs) + detail::as_vector(rhs)};
}

/**
 * @brief A point moved by a displacement, the displacement first.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The displacement
 * @param[in] rhs The point
 * @return The moved point.
 */
template <Arithmetic T, std::size_t N>
constexpr Point<T, N> operator+(const Direction<T, N>& lhs, const Point<T, N>& rhs) noexcept
{
    return Point<T, N>{detail::as_vector(lhs) + detail::as_vector(rhs)};
}

/**
 * @brief A point moved back by a displacement.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The point
 * @param[in] rhs The displacement
 * @return The moved point.
 */
template <Arithmetic T, std::size_t N>
constexpr Point<T, N> operator-(const Point<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return Point<T, N>{detail::as_vector(lhs) - detail::as_vector(rhs)};
}

/**
 * @brief Moves a point by a displacement, in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The point to move
 * @param[in] rhs The displacement
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Point<T, N>& operator+=(Point<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return lhs = lhs + rhs;
}

/**
 * @brief Moves a point back by a displacement, in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The point to move
 * @param[in] rhs The displacement
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Point<T, N>& operator-=(Point<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return lhs = lhs - rhs;
}

/**
 * @brief The sum of two displacements.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The first displacement
 * @param[in] rhs The second displacement
 * @return Both displacements, one after the other.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N> operator+(const Direction<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return Direction<T, N>{detail::as_vector(lhs) + detail::as_vector(rhs)};
}

/**
 * @brief The difference of two displacements.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The displacement to subtract from
 * @param[in] rhs The displacement to subtract
 * @return The displacement from @p rhs to @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N> operator-(const Direction<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return Direction<T, N>{detail::as_vector(lhs) - detail::as_vector(rhs)};
}

/**
 * @brief Adds a displacement to another, in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The displacement to update
 * @param[in] rhs The displacement to add
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N>& operator+=(Direction<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return lhs = lhs + rhs;
}

/**
 * @brief Subtracts a displacement from another, in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The displacement to update
 * @param[in] rhs The displacement to subtract
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N>& operator-=(Direction<T, N>& lhs, const Direction<T, N>& rhs) noexcept
{
    return lhs = lhs - rhs;
}

/**
 * @brief The opposite direction.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] value The direction
 * @return The direction of every component negated.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N> operator-(const Direction<T, N>& value) noexcept
{
    return Direction<T, N>{-detail::as_vector(value)};
}

/**
 * @brief Scales a direction.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The direction
 * @param[in] rhs The factor
 * @return The scaled direction.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N> operator*(const Direction<T, N>& lhs,
                                    const std::type_identity_t<T> rhs) noexcept
{
    return Direction<T, N>{detail::as_vector(lhs) * rhs};
}

/**
 * @brief Scales a direction, the factor first.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The factor
 * @param[in] rhs The direction
 * @return The scaled direction.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N> operator*(const std::type_identity_t<T> lhs,
                                    const Direction<T, N>& rhs) noexcept
{
    return Direction<T, N>{lhs * detail::as_vector(rhs)};
}

/**
 * @brief Divides a direction by a factor.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The direction
 * @param[in] rhs The factor, not zero
 * @return The scaled direction.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N> operator/(const Direction<T, N>& lhs,
                                    const std::type_identity_t<T> rhs) noexcept
{
    return Direction<T, N>{detail::as_vector(lhs) / rhs};
}

/**
 * @brief Scales a direction in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The direction to scale
 * @param[in] rhs The factor
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N>& operator*=(Direction<T, N>& lhs,
                                      const std::type_identity_t<T> rhs) noexcept
{
    return lhs = lhs * rhs;
}

/**
 * @brief Divides a direction by a factor in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The direction to scale
 * @param[in] rhs The factor, not zero
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Direction<T, N>& operator/=(Direction<T, N>& lhs,
                                      const std::type_identity_t<T> rhs) noexcept
{
    return lhs = lhs / rhs;
}

/**
 * @brief The unit direction of the same orientation.
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension
 * @param[in] value The direction, not zero
 * @return @p value divided by its length.
 */
template <std::floating_point T, std::size_t N>
inline Direction<T, N> normalize(const Direction<T, N>& value)
{
    return Direction<T, N>{normalize(detail::as_vector(value))};
}

/**
 * @brief The opposite normal.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] value The normal
 * @return The normal of every component negated.
 */
template <Arithmetic T, std::size_t N>
constexpr Normal<T, N> operator-(const Normal<T, N>& value) noexcept
{
    return Normal<T, N>{-detail::as_vector(value)};
}

/**
 * @brief Scales a normal.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The normal
 * @param[in] rhs The factor
 * @return The scaled normal.
 */
template <Arithmetic T, std::size_t N>
constexpr Normal<T, N> operator*(const Normal<T, N>& lhs,
                                 const std::type_identity_t<T> rhs) noexcept
{
    return Normal<T, N>{detail::as_vector(lhs) * rhs};
}

/**
 * @brief Scales a normal, the factor first.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The factor
 * @param[in] rhs The normal
 * @return The scaled normal.
 */
template <Arithmetic T, std::size_t N>
constexpr Normal<T, N> operator*(const std::type_identity_t<T> lhs,
                                 const Normal<T, N>& rhs) noexcept
{
    return Normal<T, N>{lhs * detail::as_vector(rhs)};
}

/**
 * @brief Divides a normal by a factor.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in] lhs The normal
 * @param[in] rhs The factor, not zero
 * @return The scaled normal.
 */
template <Arithmetic T, std::size_t N>
constexpr Normal<T, N> operator/(const Normal<T, N>& lhs,
                                 const std::type_identity_t<T> rhs) noexcept
{
    return Normal<T, N>{detail::as_vector(lhs) / rhs};
}

/**
 * @brief Scales a normal in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The normal to scale
 * @param[in] rhs The factor
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Normal<T, N>& operator*=(Normal<T, N>& lhs, const std::type_identity_t<T> rhs) noexcept
{
    return lhs = lhs * rhs;
}

/**
 * @brief Divides a normal by a factor in place.
 * @tparam T The element type
 * @tparam N The dimension
 * @param[in,out] lhs The normal to scale
 * @param[in] rhs The factor, not zero
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t N>
constexpr Normal<T, N>& operator/=(Normal<T, N>& lhs, const std::type_identity_t<T> rhs) noexcept
{
    return lhs = lhs / rhs;
}

/**
 * @brief The unit normal of the same orientation.
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension
 * @param[in] value The normal, not zero
 * @return @p value divided by its length.
 */
template <std::floating_point T, std::size_t N>
inline Normal<T, N> normalize(const Normal<T, N>& value)
{
    return Normal<T, N>{normalize(detail::as_vector(value))};
}

/**
 * @brief The cross product of two directions, a normal: moved as one, it
 *        stays perpendicular to both through any transform.
 *
 * Only its sign can differ from the cross product of the moved directions:
 * a mirror image reverses that one, but not the moved normal.
 *
 * @tparam T The element type
 * @param[in] lhs The first direction
 * @param[in] rhs The second direction
 * @return The normal to both, of length the area of the parallelogram they
 *         span, by the right-hand rule.
 */
template <Arithmetic T>
constexpr Normal<T, 3> cross(const Direction<T, 3>& lhs, const Direction<T, 3>& rhs) noexcept
{
    return Normal<T, 3>{cross(detail::as_vector(lhs), detail::as_vector(rhs))};
}
/// @}
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief Whether a type is a kind of the pipeline: aest::math::Point,
 *        aest::math::Direction or aest::math::Normal.
 * @tparam K The type
 */
template <typename K>
inline constexpr bool IS_KIND = false;

/**
 * @brief A point is a kind.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr bool IS_KIND<Point<T, N>> = true;

/**
 * @brief A direction is a kind.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr bool IS_KIND<Direction<T, N>> = true;

/**
 * @brief A normal is a kind.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr bool IS_KIND<Normal<T, N>> = true;

/**
 * @brief The shape of aest::math::Point, aest::math::Direction and
 *        aest::math::Normal, which read as vectors: that of the vector each
 *        one is.
 * @tparam K The kind
 */
template <typename K>
requires IS_KIND<K>
struct Shape<K>
{
    /** @brief The element type. */
    using Element = K::ValueType;

    /** @brief The rank: 1. */
    static constexpr std::size_t RANK = 1;

    /** @brief The extents: the number of components. */
    static constexpr std::array<std::size_t, 1> EXTENTS{K::size()};
};
} // namespace aest::math::detail

/**
 * @brief The number of components of aest::math::Point, for structured bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Point<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Point, for structured bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam N The number of components
 */
template <std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, aest::math::Point<T, N>>
{
    using type = T; ///< The element type.
};

/**
 * @brief The number of components of aest::math::Direction, for structured bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Direction<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Direction, for structured bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam N The number of components
 */
template <std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, aest::math::Direction<T, N>>
{
    using type = T; ///< The element type.
};

/**
 * @brief The number of components of aest::math::Normal, for structured bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Normal<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Normal, for structured bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam N The number of components
 */
template <std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, aest::math::Normal<T, N>>
{
    using type = T; ///< The element type.
};
