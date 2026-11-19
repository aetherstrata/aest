/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Bitfield.cppm
 * @brief Partition `aest.math:bitfield`: GLM's bitfield functions, mask(),
 *        bitfield_fill_one(), the rotations and the Morton-code
 *        interleaving.
 *
 * The rotations rotl() and rotr() are the vector forms of `std::rotl` and
 * `std::rotr`, and take vectors only. All are constexpr.
 */
export module aest.math:bitfield;

import std;
import :common;
import :integer;
import :vector;
import :vector_like;

namespace aest::math::detail
{
/**
 * @brief The unsigned type that holds the interleaved bits of @p Size
 *        components of type @p T, the narrowest of 16, 32 and 64 bits.
 * @tparam T The unsigned element type
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
using InterleavedOf = std::conditional_t<
    Size * std::numeric_limits<T>::digits <= 16,
    std::uint16_t,
    std::conditional_t<Size * std::numeric_limits<T>::digits <= 32, std::uint32_t, std::uint64_t>>;

/**
 * @brief The unsigned type half as wide as @p C: the components of a
 *        Morton code of type @p C with two of them.
 * @tparam C The code type: `std::uint16_t`, `std::uint32_t` or `std::uint64_t`
 */
template <typename C>
using HalfOf = std::conditional_t<
    std::same_as<C, std::uint16_t>,
    std::uint8_t,
    std::conditional_t<std::same_as<C, std::uint32_t>, std::uint16_t, std::uint32_t>>;

/**
 * @brief Spreads the low bits of @p value so that @p Size - 1 zero bits
 *        separate each from the next: the bits of one component of a
 *        Morton code.
 * @tparam Size The number of interleaved components, 2 to 4
 * @param[in] value The bits, at most 32, 21 or 16 of them for 2, 3 or 4
 *                  components
 * @return Bit `i` of @p value at bit `i * Size`.
 */
template <std::size_t Size>
constexpr std::uint64_t spread_bits(std::uint64_t value)
{
    if constexpr (Size == 2)
    {
        value = (value | (value << 16U)) & 0x0000'FFFF'0000'FFFFU;
        value = (value | (value << 8U)) & 0x00FF'00FF'00FF'00FFU;
        value = (value | (value << 4U)) & 0x0F0F'0F0F'0F0F'0F0FU;
        value = (value | (value << 2U)) & 0x3333'3333'3333'3333U;
        return (value | (value << 1U)) & 0x5555'5555'5555'5555U;
    }
    else if constexpr (Size == 3)
    {
        value &= 0x1F'FFFFU;
        value = (value | (value << 32U)) & 0x001F'0000'0000'FFFFU;
        value = (value | (value << 16U)) & 0x001F'0000'FF00'00FFU;
        value = (value | (value << 8U)) & 0x100F'00F0'0F00'F00FU;
        value = (value | (value << 4U)) & 0x10C3'0C30'C30C'30C3U;
        return (value | (value << 2U)) & 0x1249'2492'4924'9249U;
    }
    else if constexpr (Size == 4)
    {
        value &= 0xFFFFU;
        value = (value | (value << 24U)) & 0x0000'00FF'0000'00FFU;
        value = (value | (value << 12U)) & 0x000F'000F'000F'000FU;
        value = (value | (value << 6U)) & 0x0303'0303'0303'0303U;
        return (value | (value << 3U)) & 0x1111'1111'1111'1111U;
    }
    else
    {
        static_assert(false, "spread_bits() takes 2 to 4 components");
    }
}

/**
 * @brief Gathers every other bit of @p value into its low half: the
 *        inverse of spread_bits() for 2 components.
 * @param[in] value The bits, at even positions
 * @return Bit `2 * i` of @p value at bit `i`.
 */
constexpr std::uint64_t compact_bits(std::uint64_t value)
{
    value &= 0x5555'5555'5555'5555U;
    value = (value | (value >> 1U)) & 0x3333'3333'3333'3333U;
    value = (value | (value >> 2U)) & 0x0F0F'0F0F'0F0F'0F0FU;
    value = (value | (value >> 4U)) & 0x00FF'00FF'00FF'00FFU;
    value = (value | (value >> 8U)) & 0x0000'FFFF'0000'FFFFU;
    return (value | (value >> 16U)) & 0x0000'0000'FFFF'FFFFU;
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief A mask of the lowest bits, GLM `mask`.
 * @tparam G A scalar or vector of integers
 * @param[in] bits The number of bits to set, from 0, per component; all of
 *                 them from the width of the element type up
 * @return The value with the lowest @p bits bits set, per component.
 */
template <GenInteger G>
constexpr GenTypeOf<G> mask(const G& bits)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T count)
    {
        return static_cast<T>(
            detail::low_mask<detail::UnsignedOf<T>>(static_cast<std::int32_t>(count)));
    }, bits);
}

/**
 * @brief Rotates the bits towards the most significant one, `std::rotl`
 *        per component, GLM `bitfieldRotateLeft`.
 *
 * Like `std::rotl`, it takes unsigned elements.
 *
 * @tparam V A vector-like type of unsigned integer elements
 * @param[in] value The value
 * @param[in] shift The number of bits to rotate by; negative rotates right
 * @return @p value with its bits rotated, per component.
 */
template <UnsignedVectorLike V>
constexpr VectorOf<V> rotl(const V& value, const std::int32_t shift)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([shift](const T component)
    {
        return std::rotl(component, shift);
    }, value);
}

/**
 * @brief Rotates the bits towards the least significant one, `std::rotr`
 *        per component, GLM `bitfieldRotateRight`.
 *
 * Like `std::rotr`, it takes unsigned elements.
 *
 * @tparam V A vector-like type of unsigned integer elements
 * @param[in] value The value
 * @param[in] shift The number of bits to rotate by; negative rotates left
 * @return @p value with its bits rotated, per component.
 */
template <UnsignedVectorLike V>
constexpr VectorOf<V> rotr(const V& value, const std::int32_t shift)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([shift](const T component)
    {
        return std::rotr(component, shift);
    }, value);
}

/**
 * @brief Sets a range of bits, GLM `bitfieldFillOne`.
 * @tparam G A scalar or vector of integers
 * @param[in] value The value
 * @param[in] firstBit The first bit of the range, from 0
 * @param[in] bitCount The number of bits; `firstBit + bitCount` at most the
 *                     width of the element type
 * @return @p value with the bits of the range set, per component.
 */
template <GenInteger G>
constexpr GenTypeOf<G> bitfield_fill_one(const G& value,
                                         const std::int32_t firstBit,
                                         const std::int32_t bitCount)
{
    using T = ElementTypeOf<G>;
    using U = detail::UnsignedOf<T>;
    return detail::componentwise<T>([firstBit, bitCount](const T component)
    {
        const U range = static_cast<U>(detail::low_mask<U>(bitCount) << firstBit);
        return static_cast<T>(static_cast<U>(component) | range);
    }, value);
}

/**
 * @brief Clears a range of bits, GLM `bitfieldFillZero`.
 * @tparam G A scalar or vector of integers
 * @param[in] value The value
 * @param[in] firstBit The first bit of the range, from 0
 * @param[in] bitCount The number of bits; `firstBit + bitCount` at most the
 *                     width of the element type
 * @return @p value with the bits of the range clear, per component.
 */
template <GenInteger G>
constexpr GenTypeOf<G> bitfield_fill_zero(const G& value,
                                          const std::int32_t firstBit,
                                          const std::int32_t bitCount)
{
    using T = ElementTypeOf<G>;
    using U = detail::UnsignedOf<T>;
    return detail::componentwise<T>([firstBit, bitCount](const T component)
    {
        const U range = static_cast<U>(detail::low_mask<U>(bitCount) << firstBit);
        return static_cast<T>(static_cast<U>(component) & static_cast<U>(~range));
    }, value);
}

/**
 * @brief Interleaves the bits of the components into a Morton code, GLM
 *        `bitfieldInterleave`: bit `i` of component `c` goes to bit
 *        `i * size + c`.
 *
 * The code is the narrowest of 16, 32 and 64 bits that holds all the bits,
 * except for three 32-bit components, which keep their lowest 21 bits each
 * in 64; GLM also keeps bit 21 of the first component, in bit 63.
 *
 * @tparam V A vector-like type of 2 to 4 unsigned integers, of at most 64
 *           bits together, or of three `std::uint32_t`
 * @param[in] value The components
 * @return The Morton code.
 */
template <VectorLike V>
    requires(std::unsigned_integral<ValueTypeOf<V>> && !std::same_as<ValueTypeOf<V>, bool>
             && SIZE_OF<V> >= 2 && SIZE_OF<V> <= 4
             && (SIZE_OF<V> * std::numeric_limits<ValueTypeOf<V>>::digits <= 64
                 || (SIZE_OF<V> == 3 && std::same_as<ValueTypeOf<V>, std::uint32_t>)))
constexpr detail::InterleavedOf<ValueTypeOf<V>, SIZE_OF<V>> bitfield_interleave(const V& value)
{
    std::uint64_t code = 0;
    for (std::size_t index = 0; index < SIZE_OF<V>; ++index)
        code |= detail::spread_bits<SIZE_OF<V>>(value[index]) << index;
    return static_cast<detail::InterleavedOf<ValueTypeOf<V>, SIZE_OF<V>>>(code);
}

/**
 * @brief Splits a Morton code of two components, GLM `bitfieldDeinterleave`:
 *        the inverse of bitfield_interleave().
 * @tparam C The code type: `std::uint16_t`, `std::uint32_t` or
 *           `std::uint64_t`
 * @param[in] code The Morton code
 * @return The two components, each half as wide as @p code: the even bits,
 *         then the odd bits.
 */
template <std::unsigned_integral C>
    requires(std::same_as<C, std::uint16_t> || std::same_as<C, std::uint32_t>
             || std::same_as<C, std::uint64_t>)
constexpr Vec2<detail::HalfOf<C>> bitfield_deinterleave(const C code)
{
    using T = detail::HalfOf<C>;
    return {static_cast<T>(detail::compact_bits(code)),
            static_cast<T>(detail::compact_bits(std::uint64_t{code} >> 1U))};
}
} // namespace aest::math
