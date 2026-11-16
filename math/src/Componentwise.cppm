/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Componentwise.cppm
 * @brief Partition `aest.math:componentwise`: the engine behind the
 *        component-wise operators and functions, and the pairwise sum of
 *        dot(), below aest::math::Vector so its members can use them.
 */
export module aest.math:componentwise;

import std;
import :vector_like;

namespace aest::math::detail
{
/**
 * @brief The number of components of an argument, 0 for a scalar.
 * @tparam A The argument type
 * @return SIZE_OF<A> for a vector-like type, otherwise 0.
 */
template <typename A>
consteval std::size_t size_or_zero()
{
    if constexpr (VectorLike<A>)
        return SIZE_OF<A>;
    else
        return 0;
}

/**
 * @brief A component of an argument: the element of a vector-like value,
 *        or a scalar itself, which applies to every component.
 * @tparam A The argument type
 * @param[in] argument The argument
 * @param[in] index The index of the component
 * @return The component.
 */
template <typename A>
constexpr auto component(const A& argument, const std::size_t index)
{
    if constexpr (VectorLike<A>)
        return argument[index];
    else
        return argument;
}

/**
 * @brief Applies a scalar operation component by component, as the
 *        operators and GLSL functions do; a scalar argument applies to every
 *        component, and on scalars alone it is just the operation.
 * @tparam R The element type of the result
 * @tparam Operation A callable taking one component of each argument
 * @tparam A The argument types: scalars and vector-like types of one size
 * @param[in] operation The operation
 * @param[in] arguments The arguments
 * @return `operation(arguments...)` as an @p R when all are scalars,
 *         otherwise the aest::math::Vector of it for each component.
 */
template <typename R, typename Operation, typename... A>
constexpr auto componentwise(const Operation operation, const A&... arguments)
{
    constexpr std::size_t size = std::max({std::size_t{0}, size_or_zero<A>()...});

    if constexpr (size == 0)
    {
        return static_cast<R>(operation(arguments...));
    }
    else
    {
        Vector<R, size> result;
        for (std::size_t index = 0; index < size; ++index)
            result[index] = static_cast<R>(operation(component(arguments, index)...));
        return result;
    }
}

/**
 * @brief The dot product of two vector-like values, summed in pairs,
 *        `(x0 y0 + x1 y1) + (x2 y2 + x3 y3)`, as GLM does: the two halves add
 *        independently, and the results match GLM's.
 * @tparam V The type of @p x
 * @tparam Y The type of @p y, of the same shape
 * @param[in] x The first value
 * @param[in] y The second value
 * @return The sum of the products of the components.
 */
template <typename V, typename Y>
constexpr ValueTypeOf<V> pairwise_dot(const V& x, const Y& y)
{
    using T = ValueTypeOf<V>;
    std::array<T, 2> halves{};
    for (std::size_t index = 0; index < SIZE_OF<V>; ++index)
        halves[index / 2] = static_cast<T>(halves[index / 2] + x[index] * y[index]);
    return static_cast<T>(halves[0] + halves[1]);
}
} // namespace aest::math::detail
