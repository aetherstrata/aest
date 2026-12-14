/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Shape.cppm
 * @brief Partition `aest.math:shape`: the element type, rank and extents of
 *        scalars, vectors and matrices, and the concepts built on them, such
 *        as VectorLike, which every vector operation accepts, and Arithmetic,
 *        which their element types satisfy.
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
 *        `:kinds`. Other types have no members.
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
 * @brief The shape of a scalar: rank 0, no extents
 * @tparam T The scalar type, `bool` included
 */
template <typename T>
requires std::is_arithmetic_v<T>
struct Shape<T>
{
    using Element = T; ///< The element type: the scalar itself

    /** @brief A scalar has no rank */
    static constexpr std::size_t RANK = 0;

    /** @brief A scalar has no extent */
    static constexpr std::array<std::size_t, 0> EXTENTS{};
};

/**
 * @brief The shape of aest::math::Vector: rank 1, its size
 * @tparam T The element type
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
struct Shape<Vector<T, Size>>
{
    using Element = T; ///< The element type

    /** @brief Vectors have rank 1 */
    static constexpr std::size_t RANK = 1;

    /** @brief The extent is the number of components */
    static constexpr std::array<std::size_t, 1> EXTENTS{Size};
};

/**
 * @brief The shape of aest::math::Matrix: rank 2, its rows and columns
 * @tparam T The element type
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 */
template <typename T, std::size_t Rows, std::size_t Columns>
struct Shape<Matrix<T, Rows, Columns>>
{
    using Element = T; ///<  The element type

    /** @brief Matrices have rank 2 */
    static constexpr std::size_t RANK = 2;

    /** @brief The extents are the rows, then the columns */
    static constexpr std::array<std::size_t, 2> EXTENTS{Rows, Columns};
};

/**
 * @brief The shape of a type, ignoring references and cv-qualifiers
 * @tparam T The type
 */
template <typename T>
using ShapeOf = Shape<std::remove_cvref_t<T>>;

/**
 * @brief A type with a shape: a scalar, or a vector or matrix of `aest.math`
 * @tparam T The type to check, ignoring references and cv-qualifiers
 */
template <typename T>
concept Shaped = requires { typename ShapeOf<T>::Element; };

/**
 * @brief The rank of a type, 0 for a type without a shape,
 *        which applies like a scalar
 * @tparam T The type
 * @return ShapeOf<T>::RANK for a shaped type, otherwise 0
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
 * @brief The type of the shape of @p T with element type @p U
 * @tparam T The shaped type
 * @tparam U The element type
 * @return `std::type_identity` of @p U for a scalar, of
 *         aest::math::Vector for a vector, of aest::math::Matrix for a matrix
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
 * @brief An aest::math::Matrix
 * @tparam M The type to check, ignoring references and cv-qualifiers
 */
template <typename M>
concept MatrixLike = detail::Shaped<M> && detail::ShapeOf<M>::RANK == 2;

/**
 * @brief The element type of a vector-like type
 * @tparam V The vector-like type
 */
template <VectorLike V>
using ValueTypeOf = detail::ShapeOf<V>::Element;

/**
 * @brief The number of elements of a vector-like type
 * @tparam V The vector-like type
 */
template <VectorLike V>
inline constexpr std::size_t SIZE_OF = detail::ShapeOf<V>::EXTENTS[0];

/**
 * @brief The aest::math::Vector with the element type and size of a
 *        vector-like type: what operations on it return
 * @tparam V The vector-like type
 */
template <VectorLike V>
using VectorOf = Vector<ValueTypeOf<V>, SIZE_OF<V>>;

/**
 * @brief Two types of the same rank and extents, whatever their element types:
 *        two scalars, two vectors of one size, or two matrices of one size
 * @tparam A The first type
 * @tparam B The second type
 */
template <typename A, typename B>
concept SameSize =
    detail::Shaped<A> && detail::Shaped<B> && detail::ShapeOf<A>::RANK == detail::ShapeOf<B>::RANK
    && detail::ShapeOf<A>::EXTENTS == detail::ShapeOf<B>::EXTENTS;

/**
 * @brief Two vector-like or two matrix types with the same element type and size,
 *        which the component-wise operations combine
 * @tparam L The first type
 * @tparam R The second type
 */
template <typename L, typename R>
concept SameShape =
    (VectorLike<L> || MatrixLike<L>) && SameSize<L, R>
    && std::same_as<typename detail::ShapeOf<L>::Element, typename detail::ShapeOf<R>::Element>;

/**
 * @brief A vector-like type of one of the sizes @p Sizes
 * @tparam V The type to check, ignoring references and cv-qualifiers
 * @tparam Sizes The accepted sizes
 */
template <typename V, std::size_t... Sizes>
concept VectorOfSize = VectorLike<V> && ((SIZE_OF<V> == Sizes) || ...);

/**
 * @brief An element type with arithmetic: an integer or floating-point type
 *        other than `bool`
 * @tparam T The type to check
 */
template <typename T>
concept Arithmetic = (std::integral<T> || std::floating_point<T>) && !std::same_as<T, bool>;

/**
 * @brief An integer element type other than `bool`, which has the bitwise
 *        operators and `%`
 * @tparam T The type to check
 */
template <typename T>
concept Integer = std::integral<T> && !std::same_as<T, bool>;

// The element and result types of the functions that take scalars and vectors alike,
// after GLSL's genType, and the vector-only arguments of the others.

/**
 * @brief The element type of a scalar, vector-like or matrix type:
 *        `float` for `float`, `Vec3<float>` and `Mat3<float>` alike
 * @tparam G The type, ignoring references and cv-qualifiers
 */
template <detail::Shaped G>
using ElementTypeOf = detail::ShapeOf<G>::Element;

/**
 * @brief The plain type a function on @p G returns: the scalar for scalars,
 *        the aest::math::Vector of the same size for vector-like types,
 *        the aest::math::Matrix of the same size for matrices.
 * @tparam G The scalar, vector-like or matrix type
 * @tparam U The element type of the result, by default the one of @p G
 */
template <detail::Shaped G, typename U = ElementTypeOf<G>>
using GenTypeOf = decltype(detail::rebind_shape<G, U>())::type;

/**
 * @brief GLSL's genType: a scalar or a vector-like type, which the GLSL
 *        functions take alike and apply component by component
 * @tparam G The type to check, ignoring references and cv-qualifiers
 */
template <typename G>
concept GenType = detail::Shaped<G> && detail::ShapeOf<G>::RANK <= 1;

/*
@TODO: Switch to concept template parameters (P2841R7) when supported by all major compilers

template <typename G, template <typename> concept Element = Arithmetic>
concept Gen = GenType<G> && Element<ElementTypeOf<G>>;

template <typename G, template <typename> concept Element = Arithmetic>
concept Plain = Gen<G, Element> && std::same_as<G, GenTypeOf<G>>;
 */

/**
 * @brief A GenType of floating-point elements, GLSL genFType
 * @tparam G The type to check
 */
template <typename G>
concept GenFloat = GenType<G> && std::floating_point<ElementTypeOf<G>>;

/**
 * @brief A GenType of integer or floating-point elements, except `bool`
 * @tparam G The type to check
 */
template <typename G>
concept GenArithmetic = GenType<G> && Arithmetic<ElementTypeOf<G>>;

/**
 * @brief A GenArithmetic that accepts only an arithmetic scalar
 *        or an aest::math::Vector, which a type may keep as a member.
 *
 * It rules out views such as aest::math::Swizzle, which the functions take
 * but which would tie a stored value to the vector they view.
 *
 * @tparam G The type to check
 */
template <typename G>
concept PlainValue = GenArithmetic<G> && std::same_as<G, GenTypeOf<G>>;

/**
 * @brief A PlainValue of floating-point elements: a floating-point scalar or
 *        an aest::math::Vector of floating-point elements
 * @tparam G The type to check
 */
template <typename G>
concept PlainFloat = PlainValue<G> && GenFloat<G>;

/**
 * @brief A GenType of integer elements, not `bool`, GLSL genIType and
 *        genUType together
 * @tparam G The type to check
 */
template <typename G>
concept GenInteger = GenType<G> && Integer<ElementTypeOf<G>>;

/**
 * @brief A GenType of unsigned integer elements, GLSL genUType
 * @tparam G The type to check
 */
template <typename G>
concept GenUnsigned = GenInteger<G> && std::unsigned_integral<ElementTypeOf<G>>;

/**
 * @brief A GenType of `bool` elements, GLSL genBType
 * @tparam G The type to check
 */
template <typename G>
concept GenBool = GenType<G> && std::same_as<ElementTypeOf<G>, bool>;

/**
 * @brief An operand of the same type as @p G: a scalar of the same type,
 *        or a vector-like value of the same element type and size.
 * @tparam A The operand type
 * @tparam G The type of the main argument
 */
template <typename A, typename G>
concept SameGenType =
    (VectorLike<G> && SameShape<A, G>)
    || (!VectorLike<G> && std::same_as<std::remove_cvref_t<A>, std::remove_cvref_t<G>>);

/**
 * @brief An operand that combines with @p G component by component: one of
 *        the same type, or for a vector @p G also a scalar, which applies to
 *        every component (`clamp(v, 0, 1)`). `bool` is no such scalar.
 * @tparam A The operand type
 * @tparam G The type of the main argument
 */
template <typename A, typename G>
concept OperandOf =
    SameGenType<A, G>
    || (VectorLike<G> && std::is_arithmetic_v<std::remove_cvref_t<A>>
        && !std::same_as<std::remove_cvref_t<A>, bool> && std::convertible_to<A, ElementTypeOf<G>>);

/**
 * @brief A vector-like type of floating-point elements
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept FloatVectorLike = VectorLike<V> && std::floating_point<ValueTypeOf<V>>;

/**
 * @brief A vector-like type of integer or floating-point elements
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept ArithmeticVectorLike = VectorLike<V> && Arithmetic<ValueTypeOf<V>>;

/**
 * @brief A vector-like type of unsigned integer elements, except `bool`
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept UnsignedVectorLike =
    VectorLike<V> && Integer<ValueTypeOf<V>> && std::unsigned_integral<ValueTypeOf<V>>;
} // namespace aest::math
