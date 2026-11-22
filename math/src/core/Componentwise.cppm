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
import :shape;

namespace aest::math::detail
{
/**
 * @brief The first of some types with rank @p Rank: the argument that sets
 *        the shape of the result.
 * @tparam Rank The rank to find
 * @tparam First The first type
 * @tparam Rest The other types
 * @return `std::type_identity` of the first type of rank @p Rank.
 */
template <std::size_t Rank, typename First, typename... Rest>
consteval auto leading_type()
{
    if constexpr (rank_or_zero<First>() == Rank)
        return std::type_identity<First>{};
    else
        return leading_type<Rank, Rest...>();
}

/**
 * @brief A part of an argument of the result's rank @p Rank: the component
 *        of a vector, the column of a matrix; an argument of lower rank, a
 *        scalar, is itself, which applies to every part.
 * @tparam Rank The rank of the result
 * @tparam A The argument type
 * @param[in] argument The argument
 * @param[in] index The index of the part
 * @return The part.
 */
template <std::size_t Rank, typename A>
constexpr decltype(auto) part(const A& argument, const std::size_t index)
{
    if constexpr (rank_or_zero<A>() == Rank)
        return argument[index];
    else
        return argument;
}

/**
 * @brief Applies a scalar operation element by element, as the operators
 *        and GLSL functions do: on scalars alone it is just the operation, on
 *        vectors it applies per component, on matrices per column and then
 *        per component. A scalar argument applies to every element.
 * @tparam R The element type of the result
 * @tparam Operation A callable taking one element of each argument
 * @tparam A The argument types: scalars, and vector-like or matrix types of
 *           one shape
 * @param[in] operation The operation
 * @param[in] arguments The arguments
 * @return `operation(arguments...)` as an @p R when all are scalars,
 *         otherwise the aest::math::Vector or aest::math::Matrix of it for
 *         each element.
 */
template <typename R, typename Operation, typename... A>
constexpr auto componentwise(const Operation operation, const A&... arguments)
{
    constexpr std::size_t rank = std::max({std::size_t{0}, rank_or_zero<A>()...});
    static_assert(((rank_or_zero<A>() == 0 || rank_or_zero<A>() == rank) && ...),
                  "the arguments are scalars and values of one rank");

    if constexpr (rank == 0)
    {
        return static_cast<R>(operation(arguments...));
    }
    else
    {
        using Leading                = typename decltype(leading_type<rank, A...>())::type;
        using Result                 = GenTypeOf<Leading, R>;
        constexpr std::size_t length = ShapeOf<Leading>::EXTENTS[rank - 1];

        if constexpr (rank == 1)
        {
            Result result;
            for (std::size_t index = 0; index < length; ++index)
                result[index] = static_cast<R>(operation(part<rank>(arguments, index)...));
            return result;
        }
        else
        {
            const auto columnAt = [&](const std::size_t index)
            {
                return componentwise<R>(operation, part<rank>(arguments, index)...);
            };
            // Built from its columns at once, as the matrix product is: a
            // loop into a zeroed result leaves GCC storing the zeros first
            return [&]<std::size_t... Column>(std::index_sequence<Column...>)
            {
                return Result{columnAt(Column)...};
            }(std::make_index_sequence<length>{});
        }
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
