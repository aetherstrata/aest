/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Matrix.cppm
 * @brief Partition `aest.math:matrix`: column-major matrices of 2 to 4 rows
 *        and columns, GLSL style, and their operators.
 */
export module aest.math:matrix;

import std;
import :vector;
import :shape;

export namespace aest::math
{
/**
 * @brief A matrix of @p Rows by @p Columns, stored column-major as in GLSL:
 *        `m[c]` is column `c` and `m[c][r]`, or `m(r, c)`, is the element at
 *        row `r` of it.
 *
 * Its bytes are the columns one after the other, the layout GLSL, SPIR-V and
 * HLSL buffers use by default, so a matrix copies to the GPU as is.
 * Vectors are columns: `m * v` transforms @p v, and `a * b` applies `b` first.
 *
 * @tparam T The element type
 * @tparam Rows The number of rows, 2 to 4
 * @tparam Columns The number of columns, 2 to 4
 */
template <typename T, std::size_t Rows, std::size_t Columns>
requires(Rows >= 2 && Rows <= 4 && Columns >= 2 && Columns <= 4)
class Matrix
{
public:
    /** @brief The type of a column. */
    using ColumnType = Vector<T, Rows>;

    /** @brief The type of a row. */
    using RowType = Vector<T, Columns>;

    /** @brief Builds the zero matrix. */
    constexpr Matrix() noexcept = default;

    /**
     * @brief Builds a matrix with @p diagonal on its main diagonal and 0
     *        elsewhere, so `Mat4<float>(1)` is the identity.
     * @param[in] diagonal The value of each diagonal element
     */
    explicit constexpr Matrix(const T diagonal) noexcept
    {
        for (std::size_t index = 0; index < std::min(Rows, Columns); ++index)
            _columns[index][index] = diagonal;
    }

    /**
     * @brief The identity matrix
     *
     * A non-square matrix gets 1 on its main diagonal, as in GLSL.
     *
     * @return The matrix with 1 on its main diagonal and 0 elsewhere, the
     *         same as `Matrix(T{1})`.
     */
    [[nodiscard]] static constexpr Matrix identity() noexcept { return Matrix(T{1}); }

    /**
     * @brief Builds a 2-column matrix from its columns.
     * @param[in] column0 The first column
     * @param[in] column1 The second column
     */
    constexpr Matrix(const ColumnType& column0, const ColumnType& column1) noexcept
    requires(Columns == 2)
        : _columns{column0, column1}
    {}

    /**
     * @brief Builds a 3-column matrix from its columns.
     * @param[in] column0 The first column
     * @param[in] column1 The second column
     * @param[in] column2 The third column
     */
    constexpr Matrix(const ColumnType& column0,
                     const ColumnType& column1,
                     const ColumnType& column2) noexcept
    requires(Columns == 3)
        : _columns{column0, column1, column2}
    {}

    /**
     * @brief Builds a 4-column matrix from its columns.
     * @param[in] column0 The first column
     * @param[in] column1 The second column
     * @param[in] column2 The third column
     * @param[in] column3 The fourth column
     */
    constexpr Matrix(const ColumnType& column0,
                     const ColumnType& column1,
                     const ColumnType& column2,
                     const ColumnType& column3) noexcept
    requires(Columns == 4)
        : _columns{column0, column1, column2, column3}
    {}

    /**
     * @brief Builds a matrix from all its elements, listed column after column, as in GLSL.
     * @tparam Scalars The types of the elements, each convertible to @p T
     * @param[in] scalars The `Rows * Columns` elements, column-major
     */
    template <typename... Scalars>
    requires(sizeof...(Scalars) == Rows * Columns && (std::convertible_to<Scalars, T> && ...))
    constexpr Matrix(const Scalars... scalars) noexcept
        : Matrix(std::span<const T, Rows * Columns>{
              std::array<T, Rows * Columns>{static_cast<T>(scalars)...}})
    {}

    /**
     * @brief Copies the elements from memory, such as an array or a GPU
     *        buffer, column after column as a matrix stores them.
     * @param[in] values The `Rows * Columns` elements, column-major
     */
    explicit constexpr Matrix(const std::span<const T, Rows * Columns> values) noexcept
    {
        for (std::size_t column = 0; column < Columns; ++column)
            for (std::size_t row = 0; row < Rows; ++row)
                _columns[column][row] = values[column * Rows + row];
    }

    /**
     * @brief Converts a matrix of another element type or size, as in GLSL:
     *        the elements both sizes share are copied, the others come from
     *        the identity.
     * @tparam U The element type of @p other
     * @tparam OtherRows The number of rows of @p other
     * @tparam OtherColumns The number of columns of @p other
     * @param[in] other The matrix to convert
     */
    template <typename U, std::size_t OtherRows, std::size_t OtherColumns>
    explicit constexpr Matrix(const Matrix<U, OtherRows, OtherColumns>& other) noexcept
        : Matrix(T{1})
    {
        for (std::size_t column = 0; column < std::min(Columns, OtherColumns); ++column)
            for (std::size_t row = 0; row < std::min(Rows, OtherRows); ++row)
                _columns[column][row] = static_cast<T>(other(row, column));
    }

    /**
     * @brief Builds a 2-row matrix from its rows, the order matrices are written in on paper.
     * @param[in] row0 The first row
     * @param[in] row1 The second row
     * @return The matrix with rows @p row0 and @p row1.
     */
    [[nodiscard]] static constexpr Matrix from_rows(const RowType& row0,
                                                    const RowType& row1) noexcept
    requires(Rows == 2)
    {
        return from_row_array({row0, row1});
    }

    /**
     * @brief Builds a 3-row matrix from its rows, the order matrices are written in on paper.
     * @param[in] row0 The first row
     * @param[in] row1 The second row
     * @param[in] row2 The third row
     * @return The matrix with rows @p row0, @p row1 and @p row2.
     */
    [[nodiscard]] static constexpr Matrix from_rows(const RowType& row0,
                                                    const RowType& row1,
                                                    const RowType& row2) noexcept
    requires(Rows == 3)
    {
        return from_row_array({row0, row1, row2});
    }

    /**
     * @brief Builds a 4-row matrix from its rows, the order matrices are written in on paper.
     * @param[in] row0 The first row
     * @param[in] row1 The second row
     * @param[in] row2 The third row
     * @param[in] row3 The fourth row
     * @return The matrix with rows @p row0 to @p row3.
     */
    [[nodiscard]] static constexpr Matrix from_rows(const RowType& row0,
                                                    const RowType& row1,
                                                    const RowType& row2,
                                                    const RowType& row3) noexcept
    requires(Rows == 4)
    {
        return from_row_array({row0, row1, row2, row3});
    }

    /**
     * @brief Accesses a column.
     * @param[in] column The index of the column, 0 to `Columns - 1`
     * @return The column.
     */
    [[nodiscard]] constexpr ColumnType& operator[](const std::size_t column) noexcept
    {
        return _columns[column];
    }

    /**
     * @brief Reads a column.
     * @param[in] column The index of the column, 0 to `Columns - 1`
     * @return The column.
     */
    [[nodiscard]] constexpr const ColumnType& operator[](const std::size_t column) const noexcept
    {
        return _columns[column];
    }

    /**
     * @brief The first column, for ranged-for and the standard algorithms:
     *        `for (Vec4<float>& column : m) column *= 2;`.
     * @return A pointer to it: the columns are an array, so it is a
     *         contiguous iterator.
     */
    [[nodiscard]] constexpr ColumnType* begin() noexcept { return _columns; }

    /** @brief One past the last column. @return A pointer past it. */
    [[nodiscard]] constexpr ColumnType* end() noexcept { return _columns + Columns; }

    /** @brief The first column, read-only. @return A pointer to it. */
    [[nodiscard]] constexpr const ColumnType* begin() const noexcept { return _columns; }

    /** @brief One past the last column, read-only. @return A pointer past it. */
    [[nodiscard]] constexpr const ColumnType* end() const noexcept { return _columns + Columns; }

    /** @brief The number of columns. @return @p Columns. */
    [[nodiscard]] static constexpr std::size_t size() noexcept { return Columns; }

    /**
     * @brief The elements in memory for the APIs that take a pointer:
     *        `glUniformMatrix4fv(location, 1, GL_FALSE, m.elements())`
     *
     * @return A pointer to the first element packed in column-major order
     */
    [[nodiscard]] constexpr T* elements() noexcept { return _columns[0].data(); }

    /**
     * @brief The elements in memory as read-only
     * @return A pointer to the first element packed in column-major order
     */
    [[nodiscard]] constexpr const T* elements() const noexcept { return _columns[0].data(); }

    /**
     * @brief Accesses an element by row and column, in the order of mathematical notation.
     * @param[in] row The index of the row, 0 to `Rows - 1`
     * @param[in] column The index of the column, 0 to `Columns - 1`
     * @return The element, `(*this)[column][row]`.
     */
    [[nodiscard]] constexpr T& operator()(const std::size_t row, const std::size_t column) noexcept
    {
        return _columns[column][row];
    }

    /**
     * @brief Reads an element by row and column, in the order of mathematical notation.
     * @param[in] row The index of the row, 0 to `Rows - 1`
     * @param[in] column The index of the column, 0 to `Columns - 1`
     * @return The element, `(*this)[column][row]`.
     */
    [[nodiscard]] constexpr const T& operator()(const std::size_t row,
                                                const std::size_t column) const noexcept
    {
        return _columns[column][row];
    }

    /**
     * @brief Applies a function to each element, as aest::math::map().
     * @tparam F The function type
     * @param[in] function The function, called with each element in
     *            column-major order
     * @return The matrix of what @p function returns, of that element type.
     */
    template <typename F>
    requires std::invocable<F&, const T&>
    [[nodiscard]] constexpr auto map(F function) const
        noexcept(std::is_nothrow_invocable_v<F&, const T&>)
    {
        Matrix<std::remove_cvref_t<std::invoke_result_t<F&, const T&>>, Rows, Columns> result;
        for (std::size_t column = 0; column < Columns; ++column)
            for (std::size_t row = 0; row < Rows; ++row)
                result[column][row] = std::invoke(function, _columns[column][row]);
        return result;
    }

private:
    /**
     * @brief Builds a matrix from an array of its rows.
     * @param[in] rows The rows, top to bottom
     * @return The matrix with these rows.
     */
    [[nodiscard]] static constexpr Matrix from_row_array(const RowType (&rows)[Rows]) noexcept
    {
        Matrix result;
        for (std::size_t row = 0; row < Rows; ++row)
            for (std::size_t column = 0; column < Columns; ++column)
                result._columns[column][row] = rows[row][column];
        return result;
    }

    ColumnType _columns[Columns]{}; ///< The columns, left to right.
};
} // namespace aest::math

export namespace aest::math
{
/**
 * @brief Compares two matrices element by element.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The left-hand matrix
 * @param[in] rhs The right-hand matrix
 * @return Whether every element of @p lhs equals the one of @p rhs.
 */
template <typename T, std::size_t Rows, std::size_t Columns>
constexpr bool operator==(const Matrix<T, Rows, Columns>& lhs, const Matrix<T, Rows, Columns>& rhs)
{
    return std::ranges::equal(lhs, rhs);
}

/**
 * @brief Adds two matrices element-wise.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The left-hand matrix
 * @param[in] rhs The right-hand matrix
 * @return The matrix of `lhs(r, c) + rhs(r, c)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator+(const Matrix<T, Rows, Columns>& lhs,
                                             const Matrix<T, Rows, Columns>& rhs)
{
    return detail::componentwise<T>(std::plus{}, lhs, rhs);
}

/**
 * @brief Subtracts two matrices element-wise.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The left-hand matrix
 * @param[in] rhs The right-hand matrix
 * @return The matrix of `lhs(r, c) - rhs(r, c)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator-(const Matrix<T, Rows, Columns>& lhs,
                                             const Matrix<T, Rows, Columns>& rhs)
{
    return detail::componentwise<T>(std::minus{}, lhs, rhs);
}

/**
 * @brief Adds a scalar to each element.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The matrix
 * @param[in] rhs The scalar
 * @return The matrix of `lhs(r, c) + rhs`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator+(const Matrix<T, Rows, Columns>& lhs,
                                             const std::type_identity_t<T> rhs)
{
    return detail::componentwise<T>(std::plus{}, lhs, rhs);
}

/**
 * @brief Subtracts a scalar from each element.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The matrix
 * @param[in] rhs The scalar
 * @return The matrix of `lhs(r, c) - rhs`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator-(const Matrix<T, Rows, Columns>& lhs,
                                             const std::type_identity_t<T> rhs)
{
    return detail::componentwise<T>(std::minus{}, lhs, rhs);
}

/**
 * @brief Multiplies each element by a scalar.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The matrix
 * @param[in] rhs The scalar
 * @return The matrix of `lhs(r, c) * rhs`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator*(const Matrix<T, Rows, Columns>& lhs,
                                             const std::type_identity_t<T> rhs)
{
    return detail::componentwise<T>(std::multiplies{}, lhs, rhs);
}

/**
 * @brief Divides each element by a scalar.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The matrix
 * @param[in] rhs The scalar
 * @return The matrix of `lhs(r, c) / rhs`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator/(const Matrix<T, Rows, Columns>& lhs,
                                             const std::type_identity_t<T> rhs)
{
    return detail::componentwise<T>(std::divides{}, lhs, rhs);
}

/**
 * @brief Adds each element to a scalar.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The scalar
 * @param[in] rhs The matrix
 * @return The matrix of `lhs + rhs(r, c)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator+(const std::type_identity_t<T> lhs,
                                             const Matrix<T, Rows, Columns>& rhs)
{
    return detail::componentwise<T>(std::plus{}, lhs, rhs);
}

/**
 * @brief Subtracts each element from a scalar.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The scalar
 * @param[in] rhs The matrix
 * @return The matrix of `lhs - rhs(r, c)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator-(const std::type_identity_t<T> lhs,
                                             const Matrix<T, Rows, Columns>& rhs)
{
    return detail::componentwise<T>(std::minus{}, lhs, rhs);
}

/**
 * @brief Multiplies a scalar by each element.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The scalar
 * @param[in] rhs The matrix
 * @return The matrix of `lhs * rhs(r, c)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator*(const std::type_identity_t<T> lhs,
                                             const Matrix<T, Rows, Columns>& rhs)
{
    return detail::componentwise<T>(std::multiplies{}, lhs, rhs);
}

/**
 * @brief Divides a scalar by each element.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] lhs The scalar
 * @param[in] rhs The matrix
 * @return The matrix of `lhs / rhs(r, c)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator/(const std::type_identity_t<T> lhs,
                                             const Matrix<T, Rows, Columns>& rhs)
{
    return detail::componentwise<T>(std::divides{}, lhs, rhs);
}

/**
 * @brief Returns a copy of a matrix.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] matrix The matrix
 * @return @p matrix.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator+(const Matrix<T, Rows, Columns>& matrix)
{
    return matrix;
}

/**
 * @brief Negates each element.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] matrix The matrix
 * @return The matrix of `-matrix(r, c)`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator-(const Matrix<T, Rows, Columns>& matrix)
{
    return detail::componentwise<T>(std::negate{}, matrix);
}

/**
 * @brief Transforms a column vector by a matrix.
 * @tparam T The element type
 * @tparam Rows The number of rows of @p matrix and components of the result
 * @tparam Columns The number of columns of @p matrix and components of @p vector
 * @tparam V The type of @p vector, vector-like
 * @param[in] matrix The matrix
 * @param[in] vector The column vector
 * @return The product `matrix * vector`: the columns of @p matrix weighted
 *         by the components of @p vector.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns, VectorLike V>
requires SameShape<V, Vector<T, Columns>>
constexpr Vector<T, Rows> operator*(const Matrix<T, Rows, Columns>& matrix, const V& vector)
{
    // A fold over the columns rather than a loop into a zeroed sum, which
    // GCC keeps in memory: (c0 v0 + c1 v1) + ... in order, as the loop did
    return [&]<std::size_t... Column>(std::index_sequence<Column...>)
    {
        return (... + Vector<T, Rows>{matrix[Column] * vector[Column]});
    }(std::make_index_sequence<Columns>{});
}

/**
 * @brief Multiplies a row vector by a matrix, as in GLSL `v * m`.
 * @tparam T The element type
 * @tparam Rows The number of rows of @p matrix and components of @p vector
 * @tparam Columns The number of columns of @p matrix and components of the result
 * @tparam V The type of @p vector, vector-like
 * @param[in] vector The row vector
 * @param[in] matrix The matrix
 * @return The product `vector * matrix`, equal to `transpose(matrix) * vector`.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns, VectorLike V>
requires SameShape<V, Vector<T, Rows>>
constexpr Vector<T, Columns> operator*(const V& vector, const Matrix<T, Rows, Columns>& matrix)
{
    Vector<T, Columns> product;
    for (const auto [result, column] : std::views::zip(product, matrix))
        for (const auto [weight, element] : std::views::zip(vector, column))
            result += weight * element;
    return product;
}

/**
 * @brief Multiplies two matrices.
 * @tparam T The element type
 * @tparam Rows The number of rows of @p lhs and of the result
 * @tparam Inner The number of columns of @p lhs and rows of @p rhs
 * @tparam Columns The number of columns of @p rhs and of the result
 * @param[in] lhs The left-hand matrix
 * @param[in] rhs The right-hand matrix
 * @return The product `lhs * rhs`, which applies @p rhs first when used on a vector.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Inner, std::size_t Columns>
constexpr Matrix<T, Rows, Columns> operator*(const Matrix<T, Rows, Inner>& lhs,
                                             const Matrix<T, Inner, Columns>& rhs)
{
    // Each element is one sum, in the order of lhs * rhs[column]
    // Clang does not vectorize the product built from chained vector temporaries
    const auto element = [&](const std::size_t row, const std::size_t column)
    {
        return [&]<std::size_t... Inners>(std::index_sequence<Inners...>)
        {
            return static_cast<T>((... + (lhs[Inners][row] * rhs[column][Inners])));
        }(std::make_index_sequence<Inner>{});
    };
    const auto columnAt = [&](const std::size_t column)
    {
        return [&]<std::size_t... Row>(std::index_sequence<Row...>)
        {
            return Vector<T, Rows>{element(Row, column)...};
        }(std::make_index_sequence<Rows>{});
    };
    // Built from its columns at once: a loop into a zeroed result leaves
    // GCC storing the zeros, then each column, through memory
    return [&]<std::size_t... Column>(std::index_sequence<Column...>)
    {
        return Matrix<T, Rows, Columns>{columnAt(Column)...};
    }(std::make_index_sequence<Columns>{});
}

/**
 * @brief Adds @p rhs to @p lhs element-wise.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in,out] lhs The matrix to update
 * @param[in] rhs The matrix to add
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns>& operator+=(Matrix<T, Rows, Columns>& lhs,
                                               const Matrix<T, Rows, Columns>& rhs)
{
    return lhs = lhs + rhs;
}

/**
 * @brief Subtracts @p rhs from @p lhs element-wise.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in,out] lhs The matrix to update
 * @param[in] rhs The matrix to subtract
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns>& operator-=(Matrix<T, Rows, Columns>& lhs,
                                               const Matrix<T, Rows, Columns>& rhs)
{
    return lhs = lhs - rhs;
}

/**
 * @brief Multiplies @p lhs by @p rhs on the right, so the result applies @p rhs first.
 * @tparam T The element type
 * @tparam Size The number of rows and columns
 * @param[in,out] lhs The matrix to update
 * @param[in] rhs The matrix to multiply by
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Matrix<T, Size, Size>& operator*=(Matrix<T, Size, Size>& lhs,
                                            const Matrix<T, Size, Size>& rhs)
{
    return lhs = lhs * rhs;
}

/**
 * @brief Adds a scalar to each element of @p lhs.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in,out] lhs The matrix to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns>& operator+=(Matrix<T, Rows, Columns>& lhs,
                                               const std::type_identity_t<T> rhs)
{
    return lhs = lhs + rhs;
}

/**
 * @brief Subtracts a scalar from each element of @p lhs.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in,out] lhs The matrix to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns>& operator-=(Matrix<T, Rows, Columns>& lhs,
                                               const std::type_identity_t<T> rhs)
{
    return lhs = lhs - rhs;
}

/**
 * @brief Multiplies each element of @p lhs by a scalar.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in,out] lhs The matrix to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns>& operator*=(Matrix<T, Rows, Columns>& lhs,
                                               const std::type_identity_t<T> rhs)
{
    return lhs = lhs * rhs;
}

/**
 * @brief Divides each element of @p lhs by a scalar.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in,out] lhs The matrix to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Rows, std::size_t Columns>
constexpr Matrix<T, Rows, Columns>& operator/=(Matrix<T, Rows, Columns>& lhs,
                                               const std::type_identity_t<T> rhs)
{
    return lhs = lhs / rhs;
}

/**
 * @brief Applies a function to each element of a matrix.
 *
 * The element type of the result is what @p function returns, so a
 * predicate gives a `bool` matrix: `map(m, [](float e) { return e > 0; })`.
 *
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @tparam F The function type
 * @param[in] matrix The matrix
 * @param[in] function The function, called with each element in column-major order
 * @return The matrix of `function(matrix(r, c))`.
 */
template <typename T, std::size_t Rows, std::size_t Columns, typename F>
requires std::invocable<F&, const T&>
constexpr Matrix<std::remove_cvref_t<std::invoke_result_t<F&, const T&>>, Rows, Columns> map(
    const Matrix<T, Rows, Columns>& matrix,
    F function)
{
    return matrix.map(std::move(function));
}

/// @name Matrix aliases
/// MatCxR has C columns and R rows.
/// @{

/**
 * @brief A 2x2 matrix, GLM `mat2`.
 * @tparam T The element type
 */
template <typename T>
using Mat2 = Matrix<T, 2, 2>;

/**
 * @brief A 3x3 matrix, GLM `mat3`.
 * @tparam T The element type
 */
template <typename T>
using Mat3 = Matrix<T, 3, 3>;

/**
 * @brief A 4x4 matrix, GLM `mat4`.
 * @tparam T The element type
 */
template <typename T>
using Mat4 = Matrix<T, 4, 4>;

/**
 * @brief A matrix of 2 columns and 2 rows, GLM `mat2x2`.
 * @tparam T The element type
 */
template <typename T>
using Mat2x2 = Matrix<T, 2, 2>;

/**
 * @brief A matrix of 2 columns and 3 rows, GLM `mat2x3`.
 * @tparam T The element type
 */
template <typename T>
using Mat2x3 = Matrix<T, 3, 2>;

/**
 * @brief A matrix of 2 columns and 4 rows, GLM `mat2x4`.
 * @tparam T The element type
 */
template <typename T>
using Mat2x4 = Matrix<T, 4, 2>;

/**
 * @brief A matrix of 3 columns and 2 rows, GLM `mat3x2`.
 * @tparam T The element type
 */
template <typename T>
using Mat3x2 = Matrix<T, 2, 3>;

/**
 * @brief A matrix of 3 columns and 3 rows, GLM `mat3x3`.
 * @tparam T The element type
 */
template <typename T>
using Mat3x3 = Matrix<T, 3, 3>;

/**
 * @brief A matrix of 3 columns and 4 rows, GLM `mat3x4`.
 * @tparam T The element type
 */
template <typename T>
using Mat3x4 = Matrix<T, 4, 3>;

/**
 * @brief A matrix of 4 columns and 2 rows, GLM `mat4x2`.
 * @tparam T The element type
 */
template <typename T>
using Mat4x2 = Matrix<T, 2, 4>;

/**
 * @brief A matrix of 4 columns and 3 rows, GLM `mat4x3`.
 * @tparam T The element type
 */
template <typename T>
using Mat4x3 = Matrix<T, 3, 4>;

/**
 * @brief A matrix of 4 columns and 4 rows, GLM `mat4x4`.
 * @tparam T The element type
 */
template <typename T>
using Mat4x4 = Matrix<T, 4, 4>;

/// @}
} // namespace aest::math
