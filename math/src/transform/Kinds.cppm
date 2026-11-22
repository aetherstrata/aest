/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Kinds.cppm
 * @brief Partition `aest.math:kinds`: what a vector stands for in a
 *        transform, aest::math::Point, aest::math::Direction or
 *        aest::math::Normal, and point(), direction() and normal(), which
 *        mark one.
 */
export module aest.math:kinds;

import std;
import :vector;
import :shape;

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
 * iteration, and works wherever a vector does; arithmetic on it gives a
 * plain vector.
 *
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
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
 * @brief A direction or displacement, such as a velocity, which
 *        translations leave alone: what direction() returns.
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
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
 * @brief A surface normal, which transforms by the inverse transpose so
 *        that it stays perpendicular to the surface: what normal() returns.
 *
 * Transforms do not renormalize it; call normalize() on the result when a
 * scale or shear took part.
 *
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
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
 * @brief Marks a vector-like value as a point, for the pipeline.
 * @tparam V The vector-like type, of 2 or 3 components
 * @param[in] value The coordinates
 * @return The point.
 */
template <VectorOfSize<2, 3> V>
constexpr Point<ValueTypeOf<V>, SIZE_OF<V>> point(const V& value)
{
    return Point<ValueTypeOf<V>, SIZE_OF<V>>{VectorOf<V>{value}};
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
    return Direction<ValueTypeOf<V>, SIZE_OF<V>>{VectorOf<V>{value}};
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
    return Normal<ValueTypeOf<V>, SIZE_OF<V>>{VectorOf<V>{value}};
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
    using Element = typename K::ValueType;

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
