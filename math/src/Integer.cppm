/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Integer.cppm
 * @brief Partition `aest.math:integer`: the GLSL integer functions,
 *        uadd_carry(), bitfield_extract(), find_msb() and the others.
 *
 * They take scalars and vectors, except popcount(), the vector form of
 * `std::popcount`. All are constexpr.
 */
export module aest.math:integer;

import std;
import :common;
import :vector;
import :vector_like;

namespace aest::math::detail
{
/**
 * @brief The unsigned integer type of the width of @p T, which the bit
 *        operations work in so that shifts never touch a sign bit.
 * @tparam T The integer type
 */
template <typename T>
using UnsignedOf = std::make_unsigned_t<T>;

/**
 * @brief The number of bits of an integer type.
 * @tparam T The integer type
 */
template <typename T>
inline constexpr std::int32_t BITS_OF = std::numeric_limits<UnsignedOf<T>>::digits;

/**
 * @brief A mask of the lowest @p bits bits.
 * @tparam U The unsigned integer type
 * @param[in] bits The number of bits to set, from 0; all of them from the
 *                 width of @p U up
 * @return The mask, with the lowest @p bits bits set.
 */
template <std::unsigned_integral U>
constexpr U low_mask(const std::int32_t bits)
{
    return bits >= BITS_OF<U> ? static_cast<U>(~U{0}) : static_cast<U>((U{1} << bits) - 1U);
}
} // namespace aest::math::detail

export namespace aest::math
{
// Extended arithmetic

/**
 * @brief Adds with a carry, GLSL `uaddCarry`.
 * @tparam G A scalar or vector of unsigned integers
 * @tparam Y The type of @p y, like @p G
 * @param[in] x The first addend
 * @param[in] y The second addend
 * @param[out] carry 1 where the sum wraps around, otherwise 0, per component
 * @return The sum modulo 2 to the width of the element type, per component.
 */
template <GenUnsigned G, SameGenType<G> Y>
constexpr GenTypeOf<G> uadd_carry(const G& x, const Y& y, GenTypeOf<G>& carry)
{
    using T                 = ElementTypeOf<G>;
    const GenTypeOf<G> sums = detail::componentwise<T>(std::plus{}, x, y);
    carry                   = detail::componentwise<T>([](const T sum, const T addend)
    {
        return sum < addend ? T{1} : T{0};
    }, sums, x);
    return sums;
}

/**
 * @brief Subtracts with a borrow, GLSL `usubBorrow`.
 * @tparam G A scalar or vector of unsigned integers
 * @tparam Y The type of @p y, like @p G
 * @param[in] x The minuend
 * @param[in] y The subtrahend
 * @param[out] borrow 1 where @p y is greater than @p x, otherwise 0, per
 *                    component
 * @return The difference modulo 2 to the width of the element type, per
 *         component.
 */
template <GenUnsigned G, SameGenType<G> Y>
constexpr GenTypeOf<G> usub_borrow(const G& x, const Y& y, GenTypeOf<G>& borrow)
{
    using T = ElementTypeOf<G>;
    borrow  = detail::componentwise<T>([](const T minuend, const T subtrahend)
    {
        return minuend < subtrahend ? T{1} : T{0};
    }, x, y);
    return detail::componentwise<T>(std::minus{}, x, y);
}

/**
 * @brief Multiplies into a 64-bit product, GLSL `umulExtended`.
 * @tparam G A scalar or vector of `std::uint32_t`
 * @tparam Y The type of @p y, like @p G
 * @param[in] x The first factor
 * @param[in] y The second factor
 * @param[out] msb The high 32 bits of the product, per component
 * @param[out] lsb The low 32 bits of the product, per component
 */
template <GenType G, SameGenType<G> Y>
    requires std::same_as<ElementTypeOf<G>, std::uint32_t>
constexpr void umul_extended(const G& x, const Y& y, GenTypeOf<G>& msb, GenTypeOf<G>& lsb)
{
    using T = std::uint32_t;
    msb     = detail::componentwise<T>([](const T lhs, const T rhs)
    {
        return static_cast<T>((std::uint64_t{lhs} * rhs) >> 32U);
    }, x, y);
    lsb     = detail::componentwise<T>([](const T lhs, const T rhs)
    {
        return static_cast<T>(std::uint64_t{lhs} * rhs);
    }, x, y);
}

/**
 * @brief Multiplies into a 64-bit product, GLSL `imulExtended`.
 * @tparam G A scalar or vector of `std::int32_t`
 * @tparam Y The type of @p y, like @p G
 * @param[in] x The first factor
 * @param[in] y The second factor
 * @param[out] msb The high 32 bits of the product, per component
 * @param[out] lsb The low 32 bits of the product, per component
 */
template <GenType G, SameGenType<G> Y>
    requires std::same_as<ElementTypeOf<G>, std::int32_t>
constexpr void imul_extended(const G& x, const Y& y, GenTypeOf<G>& msb, GenTypeOf<G>& lsb)
{
    using T = std::int32_t;
    msb     = detail::componentwise<T>([](const T lhs, const T rhs)
    {
        return static_cast<T>((std::int64_t{lhs} * rhs) >> 32);
    }, x, y);
    lsb     = detail::componentwise<T>([](const T lhs, const T rhs)
    {
        return static_cast<T>(std::int64_t{lhs} * rhs);
    }, x, y);
}

// Bitfields

/**
 * @brief Extracts a range of bits, GLSL `bitfieldExtract`.
 *
 * Unlike GLM, a signed result is sign-extended from the top bit of the
 * range, as GLSL specifies.
 *
 * @tparam G A scalar or vector of integers
 * @param[in] value The value
 * @param[in] offset The first bit of the range, from 0
 * @param[in] bits The number of bits; `offset + bits` at most the width of
 *                 the element type
 * @return The range in the lowest bits, the others zero, or copies of the
 *         top bit of the range for signed elements; 0 for 0 bits.
 */
template <GenInteger G>
constexpr GenTypeOf<G> bitfield_extract(const G& value,
                                        const std::int32_t offset,
                                        const std::int32_t bits)
{
    using T = ElementTypeOf<G>;
    using U = detail::UnsignedOf<T>;
    return detail::componentwise<T>([offset, bits](const T component)
    {
        if (bits == 0)
            return T{0};
        const U mask    = detail::low_mask<U>(bits);
        U field         = static_cast<U>(static_cast<U>(component) >> offset) & mask;
        const U top     = static_cast<U>(U{1} << (bits - 1));
        const bool fill = std::is_signed_v<T> && (field & top) != 0;
        if (fill)
            field = static_cast<U>(field | static_cast<U>(~mask));
        return static_cast<T>(field);
    }, value);
}

/**
 * @brief Replaces a range of bits, GLSL `bitfieldInsert`.
 * @tparam G A scalar or vector of integers
 * @tparam I The type of @p insert, like @p G
 * @param[in] base The value to insert into
 * @param[in] insert The bits to insert, in its lowest bits
 * @param[in] offset The first bit of the range, from 0
 * @param[in] bits The number of bits; `offset + bits` at most the width of
 *                 the element type
 * @return @p base with the range replaced by the lowest @p bits bits of
 *         @p insert, per component.
 */
template <GenInteger G, SameGenType<G> I>
constexpr GenTypeOf<G> bitfield_insert(const G& base,
                                       const I& insert,
                                       const std::int32_t offset,
                                       const std::int32_t bits)
{
    using T = ElementTypeOf<G>;
    using U = detail::UnsignedOf<T>;
    return detail::componentwise<T>([offset, bits](const T into, const T from)
    {
        if (bits == 0)
            return into;
        const U mask = static_cast<U>(detail::low_mask<U>(bits) << offset);
        return static_cast<T>((static_cast<U>(into) & static_cast<U>(~mask))
                              | (static_cast<U>(static_cast<U>(from) << offset) & mask));
    }, base, insert);
}

/**
 * @brief Reverses the order of the bits, GLSL `bitfieldReverse`.
 * @tparam G A scalar or vector of integers
 * @param[in] value The value
 * @return @p value with bit `i` moved to bit `width - 1 - i`, per component.
 */
template <GenInteger G>
constexpr GenTypeOf<G> bitfield_reverse(const G& value)
{
    using T = ElementTypeOf<G>;
    using U = detail::UnsignedOf<T>;
    return detail::componentwise<T>([](const T component)
    {
        // Swaps ever larger groups: neighbours, pairs, nibbles, bytes...
        constexpr std::array<std::uint64_t, 6> masks{0x5555'5555'5555'5555, 0x3333'3333'3333'3333,
                                                     0x0F0F'0F0F'0F0F'0F0F, 0x00FF'00FF'00FF'00FF,
                                                     0x0000'FFFF'0000'FFFF, 0x0000'0000'FFFF'FFFF};
        U bits = static_cast<U>(component);
        for (std::int32_t step = 0, shift = 1; shift < detail::BITS_OF<T>; ++step, shift *= 2)
        {
            const U mask = static_cast<U>(masks[static_cast<std::size_t>(step)]);
            bits =
                static_cast<U>(static_cast<U>((bits & mask) << shift) | ((bits >> shift) & mask));
        }
        return static_cast<T>(bits);
    }, value);
}

/**
 * @brief Counts the bits set, `std::popcount` per component, GLSL
 *        `bitCount`.
 *
 * Like `std::popcount`, it takes unsigned elements; for a scalar, call
 * `std::popcount`.
 *
 * @tparam V A vector-like type of unsigned integer elements
 * @param[in] value The value
 * @return The number of bits set, per component.
 */
template <UnsignedVectorLike V>
constexpr Vector<std::int32_t, SIZE_OF<V>> popcount(const V& value)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<std::int32_t>([](const T component)
    {
        return std::popcount(component);
    }, value);
}

/**
 * @brief Finds the lowest bit set, GLSL `findLSB`.
 * @tparam G A scalar or vector of integers
 * @param[in] value The value
 * @return The index of the lowest bit set, per component; -1 for 0.
 */
template <GenInteger G>
constexpr GenTypeOf<G, std::int32_t> find_lsb(const G& value)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<std::int32_t>([](const T component)
    {
        return component == T{0} ? -1
                                 : std::countr_zero(static_cast<detail::UnsignedOf<T>>(component));
    }, value);
}

/**
 * @brief Finds the highest bit that differs from the sign, GLSL `findMSB`.
 * @tparam G A scalar or vector of integers
 * @param[in] value The value
 * @return The index of the highest bit set, or for a negative value the
 *         highest bit clear, per component; -1 for 0 and -1.
 */
template <GenInteger G>
constexpr GenTypeOf<G, std::int32_t> find_msb(const G& value)
{
    using T = ElementTypeOf<G>;
    using U = detail::UnsignedOf<T>;
    return detail::componentwise<std::int32_t>([](const T component)
    {
        U bits = static_cast<U>(component);
        if constexpr (std::is_signed_v<T>)
            if (component < T{0})
                bits = static_cast<U>(~bits);
        return static_cast<std::int32_t>(std::bit_width(bits)) - 1;
    }, value);
}
} // namespace aest::math
