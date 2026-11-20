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

export namespace aest::math
{
template <typename T, std::size_t Rows, std::size_t Columns>
    requires(Rows >= 2 && Rows <= 4 && Columns >= 2 && Columns <= 4)
class Matrix;
} // namespace aest::math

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
 * @brief A column of an argument: the column of a matrix, or a scalar
 *        itself, which applies to every column.
 * @tparam T The element type of the matrix
 * @tparam Rows The number of rows of the matrix
 * @tparam Columns The number of columns of the matrix
 * @param[in] matrix The matrix
 * @param[in] index The index of the column
 * @return Column @p index of @p matrix.
 */
template <typename T, std::size_t Rows, std::size_t Columns>
constexpr const Vector<T, Rows>& column_or_scalar(const Matrix<T, Rows, Columns>& matrix,
                                                  const std::size_t index)
{
    return matrix[index];
}

/**
 * @brief A column of a scalar argument: the scalar itself, which applies to
 *        every column.
 * @tparam S The scalar type
 * @param[in] scalar The scalar
 * @return @p scalar.
 */
template <typename S>
constexpr S column_or_scalar(const S scalar, const std::size_t /*index*/)
{
    return scalar;
}

/**
 * @brief Applies a scalar operation element by element to a matrix and
 *        further arguments, column by column; a scalar argument applies to
 *        every element.
 * @tparam R The element type of the result
 * @tparam Operation A callable taking one element of each argument
 * @tparam T The element type of @p first
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam A The types of the further arguments: scalars and matrices of the
 *           shape of @p first
 * @param[in] operation The operation
 * @param[in] first The matrix
 * @param[in] rest The further arguments
 * @return The aest::math::Matrix of `operation(first(r, c), rest(r, c)...)`.
 */
template <typename R,
          typename Operation,
          typename T,
          std::size_t Rows,
          std::size_t Columns,
          typename... A>
constexpr Matrix<R, Rows, Columns> componentwise(const Operation operation,
                                                 const Matrix<T, Rows, Columns>& first,
                                                 const A&... rest)
{
    const auto columnAt = [&](const std::size_t index)
    {
        return componentwise<R>(operation, first[index], column_or_scalar(rest, index)...);
    };
    // Built from its columns at once, as the matrix product is: a loop into
    // a zeroed result leaves GCC storing the zeros first
    return [&]<std::size_t... Column>(std::index_sequence<Column...>)
    {
        return Matrix<R, Rows, Columns>{columnAt(Column)...};
    }(std::make_index_sequence<Columns>{});
}

/**
 * @brief Applies a scalar operation to a scalar and each element of a
 *        matrix, as `s - m` does.
 * @tparam R The element type of the result
 * @tparam Operation A callable taking the scalar and one element
 * @tparam S The scalar type
 * @tparam T The element type of @p matrix
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] operation The operation
 * @param[in] scalar The scalar
 * @param[in] matrix The matrix
 * @return The aest::math::Matrix of `operation(scalar, matrix(r, c))`.
 */
template <typename R,
          typename Operation,
          typename S,
          typename T,
          std::size_t Rows,
          std::size_t Columns>
    requires std::is_arithmetic_v<S>
constexpr Matrix<R, Rows, Columns> componentwise(const Operation operation,
                                                 const S scalar,
                                                 const Matrix<T, Rows, Columns>& matrix)
{
    return [&]<std::size_t... Column>(std::index_sequence<Column...>)
    {
        return Matrix<R, Rows, Columns>{componentwise<R>(operation, scalar, matrix[Column])...};
    }(std::make_index_sequence<Columns>{});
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
