/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file StructuredBinding.cppm
 * @brief Partition `aest.math:structured_binding`: the tuple protocol for
 *        vectors, points, directions, normals and quaternions, so that
 *        structured bindings take them apart: `auto [x, y, z] = v;`.
 *
 * The components are an array behind accessors, which a structured binding
 * cannot reach on its own: `std::tuple_size` and `std::tuple_element` here,
 * and the `get<I>()` members of aest::math::Storage, opt them in, as
 * `std::array` does. Binding by reference writes through,
 * `auto& [x, y] = v; x = 1;`, and a quaternion binds in memory order,
 * `auto [x, y, z, w] = q;`.
 */
export module aest.math:structured_binding;

import std;
import :quaternion;
import :transform;
import :vector;

/**
 * @brief The number of components of aest::math::Vector, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
struct std::tuple_size<aest::math::Vector<T, Size>> : std::integral_constant<std::size_t, Size>
{};

/**
 * @brief The type of a component of aest::math::Vector, for structured
 *        bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam Size The number of components
 */
template <std::size_t I, typename T, std::size_t Size>
struct std::tuple_element<I, aest::math::Vector<T, Size>>
{
    using type = T; ///< The element type.
};

/**
 * @brief The number of components of aest::math::Point, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Point<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Point, for structured
 *        bindings.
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
 * @brief The number of components of aest::math::Direction, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Direction<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Direction, for structured
 *        bindings.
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
 * @brief The number of components of aest::math::Normal, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Normal<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Normal, for structured
 *        bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam N The number of components
 */
template <std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, aest::math::Normal<T, N>>
{
    using type = T; ///< The element type.
};

/**
 * @brief The number of components of aest::math::Quaternion, 4, for
 *        structured bindings in memory order.
 * @tparam T The element type
 */
template <typename T>
struct std::tuple_size<aest::math::Quaternion<T>> : std::integral_constant<std::size_t, 4>
{};

/**
 * @brief The type of a component of aest::math::Quaternion, for
 *        structured bindings.
 * @tparam I The index of the component, in memory order: `x`, `y`, `z`, `w`
 * @tparam T The element type
 */
template <std::size_t I, typename T>
struct std::tuple_element<I, aest::math::Quaternion<T>>
{
    using type = T; ///< The element type.
};
