/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Relational.cppm
 * @brief Partition `aest.math:relational`: the GLSL vector relational
 *        functions, less_than(), equal(), any(), all() and the others, and
 *        GLM's comparisons within a tolerance or a number of ULPs, of vectors
 *        and, column by column, of matrices.
 *
 * The plain comparisons take vectors, as in GLSL; on scalars use the C++
 * operators. Those with a tolerance or ULPs take scalars too. All are
 * `constexpr`.
 */
export module aest.math:relational;

import std;
import :componentwise;
import :epsilon;
import :matrix;
import :vector;
import :shape;

export namespace aest::math
{
/**
 * @brief Component-wise `<`, GLSL `lessThan`.
 * @tparam L The type of @p x, vector-like of integers or floating-point
 *           numbers
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The `bool` vector of `x[i] < y[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr Vector<bool, SIZE_OF<L>> less_than(const L& x, const R& y)
{
    return detail::componentwise<bool>(std::less{}, x, y);
}

/**
 * @brief Component-wise `<=`, GLSL `lessThanEqual`.
 * @tparam L The type of @p x, vector-like of integers or floating-point
 *           numbers
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The `bool` vector of `x[i] <= y[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr Vector<bool, SIZE_OF<L>> less_than_equal(const L& x, const R& y)
{
    return detail::componentwise<bool>(std::less_equal{}, x, y);
}

/**
 * @brief Component-wise `>`, GLSL `greaterThan`.
 * @tparam L The type of @p x, vector-like of integers or floating-point
 *           numbers
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The `bool` vector of `x[i] > y[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr Vector<bool, SIZE_OF<L>> greater_than(const L& x, const R& y)
{
    return detail::componentwise<bool>(std::greater{}, x, y);
}

/**
 * @brief Component-wise `>=`, GLSL `greaterThanEqual`.
 * @tparam L The type of @p x, vector-like of integers or floating-point
 *           numbers
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The `bool` vector of `x[i] >= y[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr Vector<bool, SIZE_OF<L>> greater_than_equal(const L& x, const R& y)
{
    return detail::componentwise<bool>(std::greater_equal{}, x, y);
}

/**
 * @brief Component-wise `==`; `==` itself compares whole
 *        vectors.
 * @tparam L The type of @p x, vector-like
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The `bool` vector of `x[i] == y[i]`.
 */
template <VectorLike L, VectorLike R>
    requires SameShape<L, R>
constexpr Vector<bool, SIZE_OF<L>> equal(const L& x, const R& y)
{
    return detail::componentwise<bool>(std::equal_to{}, x, y);
}

/**
 * @brief Component-wise `!=`, GLSL `notEqual`.
 * @tparam L The type of @p x, vector-like
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The `bool` vector of `x[i] != y[i]`.
 */
template <VectorLike L, VectorLike R>
    requires SameShape<L, R>
constexpr Vector<bool, SIZE_OF<L>> not_equal(const L& x, const R& y)
{
    return detail::componentwise<bool>(std::not_equal_to{}, x, y);
}

/**
 * @brief Whether two values differ by at most a tolerance.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @tparam E A floating-point scalar, or a vector like @p G
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] epsilon The tolerance, per component for a vector
 * @return Whether `|x - y| <= epsilon`, per component.
 */
template <GenFloat G, SameGenType<G> Y, EpsilonOf<G> E>
constexpr GenTypeOf<G, bool> equal(const G& x, const Y& y, const E& epsilon)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<bool>([](const T first, const T second, const T tolerance)
    {
        const T difference = first - second;
        return (difference < T{0} ? -difference : difference) <= tolerance;
    }, x, y, epsilon);
}

/**
 * @brief Whether two values differ by more than a tolerance.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @tparam E A floating-point scalar, or a vector like @p G
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] epsilon The tolerance, per component for a vector
 * @return Whether `|x - y| > epsilon`, per component.
 */
template <GenFloat G, SameGenType<G> Y, EpsilonOf<G> E>
constexpr GenTypeOf<G, bool> not_equal(const G& x, const Y& y, const E& epsilon)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<bool>([](const T first, const T second, const T tolerance)
    {
        const T difference = first - second;
        return (difference < T{0} ? -difference : difference) > tolerance;
    }, x, y, epsilon);
}

/**
 * @brief Whether two values are at most some ULPs apart.
 *
 * @remarks Unlike GLM, numbers of opposite signs count the steps across zero,
 *          so the smallest positive and negative subnormals are 2 ULPs apart.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @tparam U `std::int32_t`, or a `std::int32_t` vector for a vector @p G
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] maxUlps The largest distance allowed, per component for a vector
 * @return Whether aest::math::float_distance() is at most @p maxUlps, per
 *         component; false if either is NaN.
 */
template <GenFloat G, SameGenType<G> Y, UlpsOf<G> U>
constexpr GenTypeOf<G, bool> equal(const G& x, const Y& y, const U& maxUlps)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<bool>([](const T first, const T second, const std::int32_t ulps)
    {
        return first == first && second == second
            && std::cmp_less_equal(detail::ulp_distance(first, second), ulps);
    }, x, y, maxUlps);
}

/**
 * @brief Whether two values are more than some ULPs apart.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @tparam U `std::int32_t`, or a `std::int32_t` vector for a vector @p G
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] maxUlps The largest distance of equal values, per component for a vector
 * @return The negation of aest::math::equal() with @p maxUlps, per component; true if either is
 * NaN.
 */
template <GenFloat G, SameGenType<G> Y, UlpsOf<G> U>
constexpr GenTypeOf<G, bool> not_equal(const G& x, const Y& y, const U& maxUlps)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<bool>([](const T first, const T second, const std::int32_t ulps)
    {
        return !(first == first && second == second
                 && std::cmp_less_equal(detail::ulp_distance(first, second), ulps));
    }, x, y, maxUlps);
}

/**
 * @brief Whether any component is true.
 * @tparam V The vector-like type, of `bool` elements
 * @param[in] vector The vector
 * @return True if at least one component is true.
 */
template <VectorLike V>
    requires std::same_as<ValueTypeOf<V>, bool>
constexpr bool any(const V& vector)
{
    return std::ranges::any_of(vector, std::identity{});
}

/**
 * @brief Whether every component is true.
 * @tparam V The vector-like type, of `bool` elements
 * @param[in] vector The vector
 * @return True if no component is false.
 */
template <VectorLike V>
    requires std::same_as<ValueTypeOf<V>, bool>
constexpr bool all(const V& vector)
{
    return std::ranges::all_of(vector, std::identity{});
}

/**
 * @brief Component-wise logical negation
 * @tparam V The vector-like type, of `bool` elements
 * @param[in] vector The vector
 * @return The vector of `!vector[i]`.
 */
template <VectorLike V>
    requires std::same_as<ValueTypeOf<V>, bool>
constexpr Vector<bool, SIZE_OF<V>> logical_not(const V& vector)
{
    return detail::componentwise<bool>(std::logical_not{}, vector);
}

/// @name Column-wise comparisons
/// @{

/**
 * @brief Compares two matrices column by column; `==` compares them whole
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @return The `bool` vector of whether each column of @p x equals the one of @p y.
 */
template <typename T, std::size_t Rows, std::size_t Columns>
constexpr Vector<bool, Columns> equal(const Matrix<T, Rows, Columns>& x,
                                      const Matrix<T, Rows, Columns>& y)
{
    Vector<bool, Columns> result;
    std::ranges::transform(x, y, result.begin(), std::equal_to{});
    return result;
}

/**
 * @brief Compares two matrices column by column, GLM `notEqual`.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @return The `bool` vector of whether each column of @p x differs from
 *         the one of @p y in some element.
 */
template <typename T, std::size_t Rows, std::size_t Columns>
constexpr Vector<bool, Columns> not_equal(const Matrix<T, Rows, Columns>& x,
                                          const Matrix<T, Rows, Columns>& y)
{
    return logical_not(equal(x, y));
}

/**
 * @brief Compares two matrices column by column within a tolerance
 * @tparam T The element type, a floating-point type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam E A floating-point scalar, or a vector of one tolerance per column
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @param[in] epsilon The tolerance
 * @return The `bool` vector of whether every element of each column is
 *         within @p epsilon of the one of @p y, inclusive.
 */
template <std::floating_point T,
          std::size_t Rows,
          std::size_t Columns,
          EpsilonOf<Vector<T, Columns>> E>
constexpr Vector<bool, Columns> equal(const Matrix<T, Rows, Columns>& x,
                                      const Matrix<T, Rows, Columns>& y,
                                      const E& epsilon)
{
    Vector<bool, Columns> result;
    for (std::size_t column = 0; column < Columns; ++column)
        result[column] = all(equal(x[column], y[column], detail::part<1>(epsilon, column)));
    return result;
}

/**
 * @brief Compares two matrices column by column within a tolerance
 * @tparam T The element type, a floating-point type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam E A floating-point scalar, or a vector of one tolerance per column
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @param[in] epsilon The tolerance
 * @return The `bool` vector of whether some element of each column is
 *         farther than @p epsilon from the one of @p y.
 */
template <std::floating_point T,
          std::size_t Rows,
          std::size_t Columns,
          EpsilonOf<Vector<T, Columns>> E>
constexpr Vector<bool, Columns> not_equal(const Matrix<T, Rows, Columns>& x,
                                          const Matrix<T, Rows, Columns>& y,
                                          const E& epsilon)
{
    Vector<bool, Columns> result;
    for (std::size_t column = 0; column < Columns; ++column)
        result[column] = any(not_equal(x[column], y[column], detail::part<1>(epsilon, column)));
    return result;
}

/**
 * @brief Compares two matrices column by column within a number of ULPs
 * @tparam T The element type, a floating-point type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam U `std::int32_t`, or a `std::int32_t` vector of one count per column
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @param[in] maxUlps The largest distance allowed
 * @return The `bool` vector of whether every element of each column is at
 *         most @p maxUlps from the one of @p y.
 */
template <std::floating_point T,
          std::size_t Rows,
          std::size_t Columns,
          UlpsOf<Vector<T, Columns>> U>
constexpr Vector<bool, Columns> equal(const Matrix<T, Rows, Columns>& x,
                                      const Matrix<T, Rows, Columns>& y,
                                      const U& maxUlps)
{
    Vector<bool, Columns> result;
    for (std::size_t column = 0; column < Columns; ++column)
        result[column] = all(equal(x[column], y[column], detail::part<1>(maxUlps, column)));
    return result;
}

/**
 * @brief Compares two matrices column by column within a number of ULPs,
 *        GLM `notEqual` with an `int`.
 * @tparam T The element type, a floating-point type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam U `std::int32_t`, or a `std::int32_t` vector of one count per
 *           column
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @param[in] maxUlps The largest distance of equal elements
 * @return The `bool` vector of whether some element of each column is more
 *         than @p maxUlps from the one of @p y.
 */
template <std::floating_point T,
          std::size_t Rows,
          std::size_t Columns,
          UlpsOf<Vector<T, Columns>> U>
constexpr Vector<bool, Columns> not_equal(const Matrix<T, Rows, Columns>& x,
                                          const Matrix<T, Rows, Columns>& y,
                                          const U& maxUlps)
{
    Vector<bool, Columns> result;
    for (std::size_t column = 0; column < Columns; ++column)
        result[column] = any(not_equal(x[column], y[column], detail::part<1>(maxUlps, column)));
    return result;
}
/// @}
} // namespace aest::math
