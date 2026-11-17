/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file MatrixFunctions.cppm
 * @brief Partition `aest.math:matrix_functions`: transpose, determinant,
 *        inverse and other functions on whole matrices, after GLSL and
 *        GLM's `gtc/matrix_inverse`, `gtc/matrix_access` and
 *        `ext/matrix_relational`. All are `constexpr`.
 */
export module aest.math:matrix_functions;

import std;
import :epsilon;
import :matrix;
import :relational;
import :vector;
import :vector_like;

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
constexpr T cofactor3(const Mat3<T>& matrix, const std::size_t row, const std::size_t column)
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

namespace aest::math::detail
{
/**
 * @brief The 2x2 minors of a 4x4 matrix that its determinant and inverse
 *        share, by Laplace expansion along the first two rows.
 *
 * Each minor of the first two rows pairs with the complementary minor of
 * the last two, so 12 products of pairs replace the 4 nested 3x3 cofactors.
 *
 * @tparam T The element type
 */
template <typename T>
struct Minors4
{
    /** @brief The minors of rows 0 and 1, columns 01, 02, 03, 12, 13, 23. */
    std::array<T, 6> top{};
    /** @brief The minors of rows 2 and 3, columns 01, 02, 03, 12, 13, 23. */
    std::array<T, 6> bottom{};

    /**
     * @brief Computes the minors of a matrix.
     * @param[in] m The matrix
     */
    explicit constexpr Minors4(const Mat4<T>& m) noexcept
    {
        const auto minor =
            [&m](const std::size_t row, const std::size_t first, const std::size_t second)
        {
            return static_cast<T>(m(row, first) * m(row + 1, second)
                                  - m(row, second) * m(row + 1, first));
        };
        top    = {minor(0, 0, 1), minor(0, 0, 2), minor(0, 0, 3),
                  minor(0, 1, 2), minor(0, 1, 3), minor(0, 2, 3)};
        bottom = {minor(2, 0, 1), minor(2, 0, 2), minor(2, 0, 3),
                  minor(2, 1, 2), minor(2, 1, 3), minor(2, 2, 3)};
    }

    /**
     * @brief The determinant of the matrix.
     * @return The sum of the products of complementary minors, with their
     *         signs.
     */
    [[nodiscard]] constexpr T determinant() const noexcept
    {
        return static_cast<T>(top[0] * bottom[5] - top[1] * bottom[4] + top[2] * bottom[3]
                              + top[3] * bottom[2] - top[4] * bottom[1] + top[5] * bottom[0]);
    }
};

/**
 * @brief The adjugate of a 4x4 matrix times a factor, from the minors its
 *        determinant uses: inverse() and adjugate() in one.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @param[in] minors The minors of @p matrix
 * @param[in] scale The factor of every element
 * @return `adjugate(matrix) * scale`.
 */
template <typename T>
constexpr Mat4<T> scaled_adjugate(const Mat4<T>& matrix, const Minors4<T>& minors, const T scale)
{
    const auto& s = minors.top;
    const auto& c = minors.bottom;

    return Mat4<T>::from_rows(
        {(matrix(1, 1) * c[5] - matrix(1, 2) * c[4] + matrix(1, 3) * c[3]) * scale,
         (-matrix(0, 1) * c[5] + matrix(0, 2) * c[4] - matrix(0, 3) * c[3]) * scale,
         (matrix(3, 1) * s[5] - matrix(3, 2) * s[4] + matrix(3, 3) * s[3]) * scale,
         (-matrix(2, 1) * s[5] + matrix(2, 2) * s[4] - matrix(2, 3) * s[3]) * scale},
        {(-matrix(1, 0) * c[5] + matrix(1, 2) * c[2] - matrix(1, 3) * c[1]) * scale,
         (matrix(0, 0) * c[5] - matrix(0, 2) * c[2] + matrix(0, 3) * c[1]) * scale,
         (-matrix(3, 0) * s[5] + matrix(3, 2) * s[2] - matrix(3, 3) * s[1]) * scale,
         (matrix(2, 0) * s[5] - matrix(2, 2) * s[2] + matrix(2, 3) * s[1]) * scale},
        {(matrix(1, 0) * c[4] - matrix(1, 1) * c[2] + matrix(1, 3) * c[0]) * scale,
         (-matrix(0, 0) * c[4] + matrix(0, 1) * c[2] - matrix(0, 3) * c[0]) * scale,
         (matrix(3, 0) * s[4] - matrix(3, 1) * s[2] + matrix(3, 3) * s[0]) * scale,
         (-matrix(2, 0) * s[4] + matrix(2, 1) * s[2] - matrix(2, 3) * s[0]) * scale},
        {(-matrix(1, 0) * c[3] + matrix(1, 1) * c[1] - matrix(1, 2) * c[0]) * scale,
         (matrix(0, 0) * c[3] - matrix(0, 1) * c[1] + matrix(0, 2) * c[0]) * scale,
         (-matrix(3, 0) * s[3] + matrix(3, 1) * s[1] - matrix(3, 2) * s[0]) * scale,
         (matrix(2, 0) * s[3] - matrix(2, 1) * s[1] + matrix(2, 2) * s[0]) * scale});
}
} // namespace aest::math::detail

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
        result(index, index) = vector[index];
    return result;
}

/**
 * @brief Determinant of a 2x2 matrix.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @return The determinant of @p matrix.
 */
template <Arithmetic T>
constexpr T determinant(const Mat2<T>& matrix)
{
    return static_cast<T>(matrix(0, 0) * matrix(1, 1) - matrix(0, 1) * matrix(1, 0));
}

/**
 * @brief Determinant of a 3x3 matrix, by cofactor expansion along the first row.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @return The determinant of @p matrix.
 */
template <typename T>
constexpr T determinant(const Mat3<T>& matrix)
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
constexpr Mat3<T> inverse(const Mat3<T>& matrix)
{
    const T matrixDeterminant = determinant(matrix);

    Mat3<T> result;
    for (std::size_t row = 0; row < 3; ++row)
        for (std::size_t column = 0; column < 3; ++column)
            result(row, column) = cofactor3(matrix, column, row) / matrixDeterminant;
    return result;
}
/**
 * @brief Determinant of a 4x4 matrix, by Laplace expansion along the first
 *        two rows.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @return The determinant of @p matrix.
 */
template <Arithmetic T>
constexpr T determinant(const Mat4<T>& matrix)
{
    return detail::Minors4<T>{matrix}.determinant();
}

/**
 * @brief Inverts a 2x2 matrix.
 * @tparam T The element type, a floating-point type
 * @param[in] matrix The matrix to invert
 * @return The inverse of @p matrix.
 * @pre @p matrix is invertible: its determinant is not 0. At compile time a
 *      singular matrix fails to compile; at run time it gives infinities or NaN.
 */
template <std::floating_point T>
constexpr Mat2<T> inverse(const Mat2<T>& matrix)
{
    const T matrixDeterminant = determinant(matrix);
    return Mat2<T>::from_rows(
        {matrix(1, 1) / matrixDeterminant, -matrix(0, 1) / matrixDeterminant},
        {-matrix(1, 0) / matrixDeterminant, matrix(0, 0) / matrixDeterminant});
}

/**
 * @brief Inverts a 4x4 matrix through its adjugate, from the minors its
 *        determinant uses.
 *
 * Like GLM, it multiplies by the reciprocal of the determinant rather than
 * dividing 16 times.
 *
 * @tparam T The element type, a floating-point type
 * @param[in] matrix The matrix to invert
 * @return The inverse of @p matrix.
 * @pre @p matrix is invertible: its determinant is not 0. At compile time a
 *      singular matrix fails to compile; at run time it gives infinities or NaN.
 */
template <std::floating_point T>
constexpr Mat4<T> inverse(const Mat4<T>& matrix)
{
    const detail::Minors4<T> minors{matrix};
    return detail::scaled_adjugate(matrix, minors, T{1} / minors.determinant());
}

/**
 * @brief The adjugate of a 2x2 matrix, GLM `adjugate` (GTX
 *        matrix_operation): the transpose of its cofactors.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @return The matrix that times @p matrix gives `determinant(matrix)` times
 *         the identity, defined even when @p matrix is singular.
 */
template <Arithmetic T>
constexpr Mat2<T> adjugate(const Mat2<T>& matrix)
{
    return Mat2<T>::from_rows({matrix(1, 1), static_cast<T>(-matrix(0, 1))},
                              {static_cast<T>(-matrix(1, 0)), matrix(0, 0)});
}

/**
 * @brief The adjugate of a 3x3 matrix, GLM `adjugate` (GTX
 *        matrix_operation): the transpose of its cofactors.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @return The matrix that times @p matrix gives `determinant(matrix)` times
 *         the identity, defined even when @p matrix is singular.
 */
template <Arithmetic T>
constexpr Mat3<T> adjugate(const Mat3<T>& matrix)
{
    Mat3<T> result;
    for (std::size_t row = 0; row < 3; ++row)
        for (std::size_t column = 0; column < 3; ++column)
            result(row, column) = static_cast<T>(cofactor3(matrix, column, row));
    return result;
}

/**
 * @brief The adjugate of a 4x4 matrix, GLM `adjugate` (GTX
 *        matrix_operation): the transpose of its cofactors.
 * @tparam T The element type
 * @param[in] matrix The matrix
 * @return The matrix that times @p matrix gives `determinant(matrix)` times
 *         the identity, defined even when @p matrix is singular.
 */
template <Arithmetic T>
constexpr Mat4<T> adjugate(const Mat4<T>& matrix)
{
    return detail::scaled_adjugate(matrix, detail::Minors4<T>{matrix}, T{1});
}

/**
 * @brief The matrix of the cross product with a vector, GLM `matrixCross3`
 *        and `matrixCross4` (GTX matrix_cross_product).
 *
 * `matrix_cross(a) * b == cross(a, b)`: the skew-symmetric matrix of @p a.
 *
 * @tparam Size The size of the result: 3, the default, or 4 for the same
 *              matrix padded with zeros
 * @tparam V The type of @p vector, vector-like of 3 elements
 * @param[in] vector The vector
 * @return The skew-symmetric matrix of @p vector.
 */
template <std::size_t Size = 3, VectorLike V>
    requires((Size == 3 || Size == 4) && SIZE_OF<V> == 3 && Arithmetic<ValueTypeOf<V>>)
constexpr Matrix<ValueTypeOf<V>, Size, Size> matrix_cross(const V& vector)
{
    using T   = ValueTypeOf<V>;
    const T x = vector[0];
    const T y = vector[1];
    const T z = vector[2];
    Matrix<T, Size, Size> result;
    result(1, 0) = z;
    result(0, 1) = static_cast<T>(-z);
    result(2, 0) = static_cast<T>(-y);
    result(0, 2) = y;
    result(2, 1) = x;
    result(1, 2) = static_cast<T>(-x);
    return result;
}

/**
 * @brief Inverts an affine transform faster than inverse(), GLM
 *        `affineInverse`: a 3x3 matrix of 2D transforms or a 4x4 matrix of
 *        3D ones.
 *
 * It inverts the linear part, the upper-left block, and moves the
 * translation, the last column, through it.
 *
 * @tparam T The element type, a floating-point type
 * @tparam Size The size of the matrix, 3 or 4
 * @param[in] matrix The transform, whose last row is (0, ..., 0, 1)
 * @return The inverse of @p matrix.
 * @pre The linear part of @p matrix is invertible.
 */
template <std::floating_point T, std::size_t Size>
    requires(Size == 3 || Size == 4)
constexpr Matrix<T, Size, Size> affine_inverse(const Matrix<T, Size, Size>& matrix)
{
    const Matrix<T, Size - 1, Size - 1> linear = inverse(Matrix<T, Size - 1, Size - 1>{matrix});
    const Vector<T, Size - 1> translation{matrix[Size - 1]};

    Matrix<T, Size, Size> result{linear};
    result[Size - 1] = Vector<T, Size>{-(linear * translation), T{1}};
    return result;
}

/**
 * @brief The transpose of the inverse, GLM `inverseTranspose`: the matrix
 *        that transforms normals for a matrix that transforms points.
 * @tparam T The element type, a floating-point type
 * @tparam Size The size of the matrix, 2 to 4
 * @param[in] matrix The matrix
 * @return `transpose(inverse(matrix))`.
 * @pre @p matrix is invertible.
 */
template <std::floating_point T, std::size_t Size>
constexpr Matrix<T, Size, Size> inverse_transpose(const Matrix<T, Size, Size>& matrix)
{
    return transpose(inverse(matrix));
}

/**
 * @brief Outer product of two vectors, GLSL `outerProduct`.
 * @tparam C The type of @p column, vector-like of 2 to 4 components
 * @tparam R The type of @p row, vector-like of 2 to 4 components of the
 *           same element type
 * @param[in] column The column vector, whose size is the number of rows
 * @param[in] row The row vector, whose size is the number of columns
 * @return The matrix whose element `(i, j)` is `column[i] * row[j]`.
 */
template <VectorLike C, VectorLike R>
    requires(std::same_as<ValueTypeOf<C>, ValueTypeOf<R>> && Arithmetic<ValueTypeOf<C>>
             && SIZE_OF<C> >= 2 && SIZE_OF<R> >= 2)
constexpr Matrix<ValueTypeOf<C>, SIZE_OF<C>, SIZE_OF<R>> outer_product(const C& column,
                                                                       const R& row)
{
    using T = ValueTypeOf<C>;
    Matrix<T, SIZE_OF<C>, SIZE_OF<R>> result;
    for (const auto [out, weight] : std::views::zip(result, row))
        for (const auto [element, value] : std::views::zip(out, column))
            element = static_cast<T>(value * weight);
    return result;
}

/**
 * @brief Multiplies two matrices element by element, GLSL `matrixCompMult`;
 *        `*` is the matrix product.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @return The matrix of `x(i, j) * y(i, j)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> matrix_comp_mult(const Matrix<T, Rows, Columns>& x,
                                                    const Matrix<T, Rows, Columns>& y)
{
    Matrix<T, Rows, Columns> result;
    std::ranges::transform(x, y, result.begin(), std::multiplies{});
    return result;
}

/// @name Rows and columns (GLM `gtc/matrix_access`)
/// @{

/**
 * @brief Reads a row of a matrix, GLM `row`.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] matrix The matrix
 * @param[in] index The index of the row, less than @p Rows
 * @return The row as a vector of @p Columns components.
 */
template <typename T, std::size_t Rows, std::size_t Columns>
constexpr Vector<T, Columns> row(const Matrix<T, Rows, Columns>& matrix, const std::size_t index)
{
    Vector<T, Columns> result;
    std::ranges::transform(matrix, result.begin(), [index](const Vector<T, Rows>& column)
    {
        return column[index];
    });
    return result;
}

/**
 * @brief Replaces a row of a matrix, GLM `row` with three arguments.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam V The type of @p values, vector-like of @p Columns elements of
 *           type @p T
 * @param[in] matrix The matrix
 * @param[in] index The index of the row, less than @p Rows
 * @param[in] values The new row
 * @return A copy of @p matrix with row @p index set to @p values.
 */
template <typename T, std::size_t Rows, std::size_t Columns, VectorLike V>
    requires(std::same_as<ValueTypeOf<V>, T> && SIZE_OF<V> == Columns)
constexpr Matrix<T, Rows, Columns> row(const Matrix<T, Rows, Columns>& matrix,
                                       const std::size_t index,
                                       const V& values)
{
    Matrix<T, Rows, Columns> result = matrix;
    for (const auto [column, value] : std::views::zip(result, values))
        column[index] = value;
    return result;
}

/**
 * @brief Reads a column of a matrix, GLM `column`; `matrix[index]` also
 *        does, by reference.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] matrix The matrix
 * @param[in] index The index of the column, less than @p Columns
 * @return A copy of the column.
 */
template <typename T, std::size_t Rows, std::size_t Columns>
constexpr Vector<T, Rows> column(const Matrix<T, Rows, Columns>& matrix, const std::size_t index)
{
    return matrix[index];
}

/**
 * @brief Replaces a column of a matrix, GLM `column` with three arguments.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam V The type of @p values, vector-like of @p Rows elements of type
 *           @p T
 * @param[in] matrix The matrix
 * @param[in] index The index of the column, less than @p Columns
 * @param[in] values The new column
 * @return A copy of @p matrix with column @p index set to @p values.
 */
template <typename T, std::size_t Rows, std::size_t Columns, VectorLike V>
    requires(std::same_as<ValueTypeOf<V>, T> && SIZE_OF<V> == Rows)
constexpr Matrix<T, Rows, Columns> column(const Matrix<T, Rows, Columns>& matrix,
                                          const std::size_t index,
                                          const V& values)
{
    Matrix<T, Rows, Columns> result = matrix;
    std::ranges::copy(values, result[index].begin());
    return result;
}
/// @}

/// @name Column-wise comparisons (GLM `ext/matrix_relational`)
/// @{

/**
 * @brief Compares two matrices column by column, GLM `equal`; `==`
 *        compares them whole.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] x The first matrix
 * @param[in] y The second matrix
 * @return The `bool` vector of whether each column of @p x equals the one
 *         of @p y.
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
 * @brief Compares two matrices column by column within a tolerance, GLM
 *        `equal`.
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
        result[column] = all(equal(x[column], y[column], detail::component(epsilon, column)));
    return result;
}

/**
 * @brief Compares two matrices column by column within a tolerance, GLM
 *        `notEqual`.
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
        result[column] = any(not_equal(x[column], y[column], detail::component(epsilon, column)));
    return result;
}

/**
 * @brief Compares two matrices column by column within a number of ULPs,
 *        GLM `equal` with an `int`.
 * @tparam T The element type, a floating-point type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam U `std::int32_t`, or a `std::int32_t` vector of one count per
 *           column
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
        result[column] = all(equal(x[column], y[column], detail::component(maxUlps, column)));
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
        result[column] = any(not_equal(x[column], y[column], detail::component(maxUlps, column)));
    return result;
}
/// @}
} // namespace aest::math
