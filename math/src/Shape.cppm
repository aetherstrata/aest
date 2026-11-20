/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Shape.cppm
 * @brief Partition `aest.math:shape`: the element type, rank and extents of
 *        scalars, vectors and matrices, and the concepts built on them, such
 *        as VectorLike, which every vector operation accepts.
 */
export module aest.math:shape;

import std;

export namespace aest::math
{
template <typename T, std::size_t Size>
struct Vector;

template <typename T, std::size_t Rows, std::size_t Columns>
    requires(Rows >= 2 && Rows <= 4 && Columns >= 2 && Columns <= 4)
class Matrix;
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The element type, rank and extents of a type of `aest.math`: a
 *        scalar here, aest::math::Vector and aest::math::Matrix here,
 *        aest::math::Swizzle in `:swizzle`, the transform kinds in
 *        `:transform`. Other types have no members.
 *
 * Each specialization has `Element`, `RANK` (0 for a scalar, 1 for a vector,
 * 2 for a matrix) and `EXTENTS`, a `std::array` of `RANK` sizes: the size of
 * a vector, the rows and columns of a matrix.
 *
 * @tparam T The type to describe
 */
template <typename T>
struct Shape
{};

/**
 * @brief The shape of a scalar: rank 0, no extents.
 * @tparam T The scalar type, `bool` included
 */
template <typename T>
    requires std::is_arithmetic_v<T>
struct Shape<T>
{
    /** @brief The element type: the scalar itself. */
    using Element = T;

    /** @brief The rank: 0. */
    static constexpr std::size_t RANK = 0;

    /** @brief The extents: none. */
    static constexpr std::array<std::size_t, 0> EXTENTS{};
};

/**
 * @brief The shape of aest::math::Vector: rank 1, its size.
 * @tparam T The element type
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
struct Shape<Vector<T, Size>>
{
    /** @brief The element type. */
    using Element = T;

    /** @brief The rank: 1. */
    static constexpr std::size_t RANK = 1;

    /** @brief The extents: the number of components. */
    static constexpr std::array<std::size_t, 1> EXTENTS{Size};
};

/**
 * @brief The shape of aest::math::Matrix: rank 2, its rows and columns.
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 */
template <typename T, std::size_t Rows, std::size_t Columns>
struct Shape<Matrix<T, Rows, Columns>>
{
    /** @brief The element type. */
    using Element = T;

    /** @brief The rank: 2. */
    static constexpr std::size_t RANK = 2;

    /** @brief The extents: the rows, then the columns. */
    static constexpr std::array<std::size_t, 2> EXTENTS{Rows, Columns};
};

/**
 * @brief The shape of a type, ignoring references and cv-qualifiers.
 * @tparam T The type
 */
template <typename T>
using ShapeOf = Shape<std::remove_cvref_t<T>>;

/**
 * @brief A type with a shape: a scalar, or a vector or matrix of `aest.math`.
 * @tparam T The type to check, ignoring references and cv-qualifiers
 */
template <typename T>
concept Shaped = requires { typename ShapeOf<T>::Element; };

/**
 * @brief The rank of a type, 0 for a type without a shape, which applies
 *        like a scalar.
 * @tparam T The type
 * @return ShapeOf<T>::RANK for a shaped type, otherwise 0.
 */
template <typename T>
consteval std::size_t rank_or_zero()
{
    if constexpr (Shaped<T>)
        return ShapeOf<T>::RANK;
    else
        return 0;
}

/**
 * @brief The type of the shape of @p T with element type @p U.
 * @tparam T The shaped type
 * @tparam U The element type
 * @return `std::type_identity` of @p U for a scalar, of
 *         aest::math::Vector for a vector, of aest::math::Matrix for a matrix.
 */
template <Shaped T, typename U>
consteval auto rebind_shape()
{
    constexpr auto extents = ShapeOf<T>::EXTENTS;
    if constexpr (ShapeOf<T>::RANK == 0)
        return std::type_identity<U>{};
    else if constexpr (ShapeOf<T>::RANK == 1)
        return std::type_identity<Vector<U, extents[0]>>{};
    else
        return std::type_identity<Matrix<U, extents[0], extents[1]>>{};
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief An aest::math::Vector, or a type that reads as one, such as a
 *        Swizzle view: what the vector operations accept.
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept VectorLike = detail::Shaped<V> && detail::ShapeOf<V>::RANK == 1;

/**
 * @brief An aest::math::Matrix.
 * @tparam M The type to check, ignoring references and cv-qualifiers
 */
template <typename M>
concept MatrixLike = detail::Shaped<M> && detail::ShapeOf<M>::RANK == 2;

/**
 * @brief The element type of a vector-like type.
 * @tparam V The vector-like type
 */
template <VectorLike V>
using ValueTypeOf = typename detail::ShapeOf<V>::Element;

/**
 * @brief The number of elements of a vector-like type.
 * @tparam V The vector-like type
 */
template <VectorLike V>
inline constexpr std::size_t SIZE_OF = detail::ShapeOf<V>::EXTENTS[0];

/**
 * @brief The aest::math::Vector with the element type and size of a
 *        vector-like type: what operations on it return.
 * @tparam V The vector-like type
 */
template <VectorLike V>
using VectorOf = Vector<ValueTypeOf<V>, SIZE_OF<V>>;

/**
 * @brief Two types of the same rank and extents, whatever their element
 *        types: two scalars, two vectors of one size, or two matrices of one
 *        size.
 * @tparam A The first type
 * @tparam B The second type
 */
template <typename A, typename B>
concept SameSize =
    detail::Shaped<A> && detail::Shaped<B> && detail::ShapeOf<A>::RANK == detail::ShapeOf<B>::RANK
    && detail::ShapeOf<A>::EXTENTS == detail::ShapeOf<B>::EXTENTS;

/**
 * @brief Two vector-like or two matrix types with the same element type and
 *        size, which the component-wise operations combine.
 * @tparam L The first type
 * @tparam R The second type
 */
template <typename L, typename R>
concept SameShape =
    (VectorLike<L> || MatrixLike<L>) && SameSize<L, R>
    && std::same_as<typename detail::ShapeOf<L>::Element, typename detail::ShapeOf<R>::Element>;

/**
 * @brief A vector-like type of one of the sizes @p Sizes.
 * @tparam V The type to check, ignoring references and cv-qualifiers
 * @tparam Sizes The accepted sizes
 */
template <typename V, std::size_t... Sizes>
concept VectorOfSize = VectorLike<V> && ((SIZE_OF<V> == Sizes) || ...);
} // namespace aest::math

// Internal to the module: the element and result types of the functions
// that take scalars and vectors alike.
namespace aest::math
{
/**
 * @brief The element type of a scalar, vector-like or matrix type: `float`
 *        for `float`, `Vec3<float>` and `Mat3<float>` alike.
 * @tparam G The type, ignoring references and cv-qualifiers
 */
template <detail::Shaped G>
using ElementTypeOf = typename detail::ShapeOf<G>::Element;

/**
 * @brief The plain type a function on @p G returns: the scalar for scalars,
 *        the aest::math::Vector of the same size for vector-like types, the
 *        aest::math::Matrix of the same size for matrices.
 * @tparam G The scalar, vector-like or matrix type
 * @tparam U The element type of the result, by default the one of @p G
 */
template <detail::Shaped G, typename U = ElementTypeOf<G>>
using GenTypeOf = typename decltype(detail::rebind_shape<G, U>())::type;
} // namespace aest::math
