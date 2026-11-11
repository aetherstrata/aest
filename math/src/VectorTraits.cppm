/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file VectorTraits.cppm
 * @brief Partition `aest.math:vector_traits`: the VectorLike concept every
 *        vector operation accepts.
 */
module;
#include <concepts>
#include <cstddef>
#include <type_traits>
export module aest.math:vector_traits;

export namespace aest::math
{
template <typename T, std::size_t Size>
struct Vector;

/**
 * @brief Describes a vector-like type to the operations of `aest.math`, in
 *        the manner of Boost.QVM's `vec_traits`.
 *
 * A specialisation provides:
 * - `ValueType`, the element type;
 * - `SIZE`, the number of elements, 1 to 4;
 * - `static read(const V&, std::size_t)`, returning an element;
 * - optionally `static write(V&, std::size_t)`, returning a reference to an
 *   element, for types that can be assigned through.
 *
 * aest::math::Vector and aest::math::Swizzle come with one. Specialise it
 * for your own types to pass them to any operation; the operators are then
 * found when one operand is an aest type, or with `using namespace aest::math`.
 *
 * @tparam V The type to describe
 */
template <typename V>
struct VectorTraits
{};

/**
 * @brief A type described by aest::math::VectorTraits: anything the vector
 *        operations accept.
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept VectorLike = requires(const std::remove_cvref_t<V>& vector, const std::size_t index) {
    typename VectorTraits<std::remove_cvref_t<V>>::ValueType;
    { VectorTraits<std::remove_cvref_t<V>>::SIZE } -> std::convertible_to<std::size_t>;
    VectorTraits<std::remove_cvref_t<V>>::read(vector, index);
};

/**
 * @brief The element type of a vector-like type.
 * @tparam V The vector-like type
 */
template <VectorLike V>
using ValueTypeOf = typename VectorTraits<std::remove_cvref_t<V>>::ValueType;

/**
 * @brief The number of elements of a vector-like type.
 * @tparam V The vector-like type
 */
template <VectorLike V>
inline constexpr std::size_t SIZE_OF = VectorTraits<std::remove_cvref_t<V>>::SIZE;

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

/**
 * @brief Reads an element of a vector-like value.
 * @tparam V The vector-like type
 * @param[in] vector The value
 * @param[in] index The index of the element
 * @return The element, as aest::math::VectorTraits reads it.
 */
template <VectorLike V>
constexpr ValueTypeOf<V> element(const V& vector, const std::size_t index)
{
    return VectorTraits<std::remove_cvref_t<V>>::read(vector, index);
}

/**
 * @brief A vector-like type whose elements can be assigned through, because
 *        its aest::math::VectorTraits provides `write`. A const type is not
 *        writable.
 * @tparam V The type to check, ignoring references
 */
template <typename V>
concept WritableVectorLike = VectorLike<V> && !std::is_const_v<std::remove_reference_t<V>>
                          && requires(std::remove_reference_t<V>& vector, const std::size_t index) {
                                 {
                                     VectorTraits<std::remove_cvref_t<V>>::write(vector, index)
                                 } -> std::same_as<ValueTypeOf<V>&>;
                             };

} // namespace aest::math
