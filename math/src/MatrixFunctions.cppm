/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file MatrixFunctions.cppm
 * @brief Partition `aest.math:matrix_functions`: transpose, determinant,
 *        inverse and other functions on whole matrices.
 */
module;
#include <concepts>
#include <cstddef>
export module aest.math:matrix_functions;

import :matrix;
import :vector;
import :vector_traits;

namespace aest::math
{
/**
 * @brief Cofactor of one element of a 3x3 matrix, sign included.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @param[in] row Row of the element
 * @param[in] column Column of the element
 * @return The determinant of the minor without @p row and @p column, with
 *         the sign of the element's position.
 */
template <typename T>
constexpr T cofactor3(const Matrix<T, 3, 3>& matrix,
                      const std::size_t row,
                      const std::size_t column)
{
    // Taking the other rows and columns in cyclic order folds the sign in
    const std::size_t row1    = (row + 1) % 3;
    const std::size_t row2    = (row + 2) % 3;
    const std::size_t column1 = (column + 1) % 3;
    const std::size_t column2 = (column + 2) % 3;
    return matrix(row1, column1) * matrix(row2, column2)
         - matrix(row1, column2) * matrix(row2, column1);
}
} // namespace aest::math

export namespace aest::math
{
/**
 * @brief Swaps the rows and columns of a matrix.
 * @tparam T The element type
 * @tparam Rows The number of rows of @p matrix
 * @tparam Columns The number of columns of @p matrix
 * @param[in] matrix The matrix to transpose
 * @return The matrix whose rows are the columns of @p matrix.
 */
template <typename T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Columns, Rows> transpose(const Matrix<T, Rows, Columns>& matrix)
{
    Matrix<T, Columns, Rows> result;
    for (std::size_t row = 0; row < Rows; ++row)
        for (std::size_t column = 0; column < Columns; ++column)
            result(column, row) = matrix(row, column);
    return result;
}

/**
 * @brief Builds a square matrix with a vector on its diagonal and 0 elsewhere.
 * @tparam V The type of @p vector, vector-like with 2 to 4 components
 * @param[in] vector The diagonal
 * @return The matrix that scales each component of a vector by the matching
 *         component of @p vector.
 */
template <VectorLike V>
constexpr Matrix<ValueTypeOf<V>, SIZE_OF<V>, SIZE_OF<V>> diagonal(const V& vector)
{
    Matrix<ValueTypeOf<V>, SIZE_OF<V>, SIZE_OF<V>> result;
    for (std::size_t index = 0; index < SIZE_OF<V>; ++index)
        result(index, index) = element(vector, index);
    return result;
}

/**
 * @brief Determinant of a 3x3 matrix, by cofactor expansion along the first row.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @return The determinant of @p matrix.
 */
template <typename T>
constexpr T determinant(const Matrix<T, 3, 3>& matrix)
{
    T result{};
    for (std::size_t column = 0; column < 3; ++column)
        result += matrix(0, column) * cofactor3(matrix, 0, column);
    return result;
}

/**
 * @brief Inverts a 3x3 matrix through its adjugate.
 * @tparam T The element type, a floating-point type
 * @param[in] matrix The matrix to invert
 * @return The inverse of @p matrix.
 * @pre @p matrix is invertible: its determinant is not 0. At compile time a
 *      singular matrix fails to compile; at run time it gives infinities or NaN.
 */
template <std::floating_point T>
constexpr Matrix<T, 3, 3> inverse(const Matrix<T, 3, 3>& matrix)
{
    const T matrixDeterminant = determinant(matrix);

    Matrix<T, 3, 3> result;
    for (std::size_t row = 0; row < 3; ++row)
        for (std::size_t column = 0; column < 3; ++column)
            result(row, column) = cofactor3(matrix, column, row) / matrixDeterminant;
    return result;
}
} // namespace aest::math
