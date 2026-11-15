/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file VectorLike.cppm
 * @brief Partition `aest.math:vector_like`: the VectorLike concept every
 *        vector operation accepts, aest::math::Vector and its Swizzle views.
 */
export module aest.math:vector_like;

import std;

export namespace aest::math
{
template <typename T, std::size_t Size>
struct Vector;
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The element type and size of a vector-like type, for the types
 *        of `aest.math` only: aest::math::Vector here, aest::math::Swizzle in
 *        `:swizzle`. Other types have neither member.
 * @tparam V The type to describe
 */
template <typename V>
struct VectorShape
{};

/**
 * @brief The element type and size of aest::math::Vector.
 * @tparam T The element type
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
struct VectorShape<Vector<T, Size>>
{
    /** @brief The element type. */
    using ValueType = T;

    /** @brief The number of components. */
    static constexpr std::size_t SIZE = Size;
};
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief An aest::math::Vector or a Swizzle view of one: what the vector
 *        operations accept.
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept VectorLike = requires { typename detail::VectorShape<std::remove_cvref_t<V>>::ValueType; };

/**
 * @brief The element type of a vector-like type.
 * @tparam V The vector-like type
 */
template <VectorLike V>
using ValueTypeOf = typename detail::VectorShape<std::remove_cvref_t<V>>::ValueType;

/**
 * @brief The number of elements of a vector-like type.
 * @tparam V The vector-like type
 */
template <VectorLike V>
inline constexpr std::size_t SIZE_OF = detail::VectorShape<std::remove_cvref_t<V>>::SIZE;

/**
 * @brief The aest::math::Vector with the element type and size of a
 *        vector-like type: what operations on it return.
 * @tparam V The vector-like type
 */
template <VectorLike V>
using VectorOf = Vector<ValueTypeOf<V>, SIZE_OF<V>>;

/**
 * @brief Two vector-like types with the same element type and size, which
 *        the component-wise operations combine.
 * @tparam L The first type
 * @tparam R The second type
 */
template <typename L, typename R>
concept SameShape = VectorLike<L> && VectorLike<R> && std::same_as<ValueTypeOf<L>, ValueTypeOf<R>>
                 && SIZE_OF<L> == SIZE_OF<R>;
} // namespace aest::math
