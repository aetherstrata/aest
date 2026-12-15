/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Round.cppm
 * @brief Partition `aest.math:round`: rounding to powers of two and to multiples.
 *
 * has_single_bit(), bit_ceil() and bit_floor() are the vector forms of
 * the `<bit>` functions of the same names: they take vectors of unsigned
 * elements only. The others take scalars and vectors. All are constexpr
 * for integers; the multiples of floating-point numbers call `std::fmod`
 * and run at run time.
 *
 * round_power_of_two() rounds signed values by magnitude and keeps their
 * sign: the nearest power of two of -5 is -4.
 */
export module aest.math:round;

import std;
import :integer;
import :vector;
import :shape;

namespace aest::math::detail
{
/**
 * @brief The magnitude of an integer, as its unsigned type so that the
 *        lowest signed value has one.
 * @tparam T The integer type
 * @param[in] value The value
 * @return `|value|`.
 */
template <Integer T>
constexpr std::make_unsigned_t<T> magnitude(const T value)
{
    const auto bits = static_cast<std::make_unsigned_t<T>>(value);
    if constexpr (std::is_signed_v<T>)
        return value < T{0} ? static_cast<std::make_unsigned_t<T>>(0U - bits) : bits;
    else
        return bits;
}

/**
 * @brief Gives a magnitude the sign of @p value.
 * @tparam T The integer type
 * @param[in] value The value whose sign to keep
 * @param[in] result The magnitude of the result
 * @return @p result, negated when @p value is negative.
 */
template <Integer T>
constexpr T with_sign_of(const T value, const std::make_unsigned_t<T> result)
{
    // Since C++20 the conversion to T is modular, so negating the magnitude
    // in unsigned arithmetic gives the negative value
    if constexpr (std::is_signed_v<T>)
        if (value < T{0})
            return static_cast<T>(0U - result);
    return static_cast<T>(result);
}

/**
 * @brief Rounds @p value down to a multiple of @p multiple, given the
 *        remainder of their division.
 * @tparam T The element type
 * @param[in] value The value
 * @param[in] multiple The multiple, positive
 * @param[in] remainder `value % multiple`, or `std::fmod(value, multiple)`
 * @return The largest multiple not greater than @p value.
 */
template <typename T>
constexpr T floor_multiple_from(const T value, const T multiple, const T remainder)
{
    return remainder < T{0} ? static_cast<T>(value - remainder - multiple)
                            : static_cast<T>(value - remainder);
}

/**
 * @brief Rounds @p value up to a multiple of @p multiple, given the
 *        remainder of their division.
 * @tparam T The element type
 * @param[in] value The value
 * @param[in] multiple The multiple, positive
 * @param[in] remainder `value % multiple`, or `std::fmod(value, multiple)`
 * @return The smallest multiple not less than @p value.
 */
template <typename T>
constexpr T ceil_multiple_from(const T value, const T multiple, const T remainder)
{
    return remainder > T{0} ? static_cast<T>(value - remainder + multiple)
                            : static_cast<T>(value - remainder);
}

/**
 * @brief Rounds @p value to the nearest multiple of @p multiple, halves
 *        away from zero, given the remainder of their division.
 * @tparam T The element type
 * @param[in] value The value
 * @param[in] multiple The multiple, positive
 * @param[in] remainder `value % multiple`, or `std::fmod(value, multiple)`
 * @return The nearest multiple.
 */
template <typename T>
constexpr T round_multiple_from(const T value, const T multiple, const T remainder)
{
    const T below = floor_multiple_from(value, multiple, remainder);
    // Compared without doubling, which could overflow
    const T past  = static_cast<T>(value - below);
    const T left  = static_cast<T>(multiple - past);
    const bool up = past > left || (past == left && value >= T{0});
    return up ? static_cast<T>(below + multiple) : below;
}
} // namespace aest::math::detail

export namespace aest::math
{

/// @name Powers of two
/// @{

/**
 * @brief Whether exactly one bit is set, `std::has_single_bit` per component.
 *
 * Like `std::has_single_bit`, it takes unsigned elements, and 0 has no bit set.
 *
 * @tparam V A vector-like type of unsigned integer elements
 * @param[in] value The value
 * @return Whether @p value is a power of two, per component.
 */
template <UnsignedVectorLike V>
constexpr Vector<bool, SIZE_OF<V>> has_single_bit(const V& value)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<bool>([](const T component)
    {
        return std::has_single_bit(component);
    }, value);
}

/**
 * @brief Rounds up to a power of two, `std::bit_ceil` per component.
 *
 * Like `std::bit_ceil`, it takes unsigned elements, and 0 gives 1.
 *
 * @tparam V A vector-like type of unsigned integer elements
 * @param[in] value The value, whose power of two fits the element type
 * @return The smallest power of two not less than @p value, per component.
 */
template <UnsignedVectorLike V>
constexpr VectorOf<V> bit_ceil(const V& value)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T component)
    {
        return std::bit_ceil(component);
    }, value);
}

/**
 * @brief Rounds down to a power of two, `std::bit_floor` per component.
 *
 * Like `std::bit_floor`, it takes unsigned elements, and 0 gives 0.
 *
 * @tparam V A vector-like type of unsigned integer elements
 * @param[in] value The value
 * @return The largest power of two not greater than @p value, per
 *         component; 0 for 0.
 */
template <UnsignedVectorLike V>
constexpr VectorOf<V> bit_floor(const V& value)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T component)
    {
        return std::bit_floor(component);
    }, value);
}

/**
 * @brief Rounds the magnitude to the nearest power of two; halfway between two, the smaller one.
 * @tparam G A scalar or vector of integers
 * @param[in] value The value, whose rounded magnitude fits the element type
 * @return The power of two nearest to `|value|`, with the sign of @p value, per component; 0 for 0.
 */
template <GenInteger G>
constexpr GenTypeOf<G> round_power_of_two(const G& value)
{
    using T = ElementTypeOf<G>;
    using U = std::make_unsigned_t<T>;
    return detail::componentwise<T>([](const T component)
    {
        const U size  = detail::magnitude(component);
        const U below = std::bit_floor(size);
        // Past the top bit there is no larger power of two to round to
        const U above = static_cast<U>(below << 1U);
        const bool up =
            above != U{0} && static_cast<U>(above - size) < static_cast<U>(size - below);
        return detail::with_sign_of(component, up ? above : below);
    }, value);
}

/// @}
/// @name Multiples
/// @{

/**
 * @brief Whether a value is a multiple of another.
 * @tparam G A scalar or vector of integers
 * @tparam M The type of @p multiple: like @p G, or a scalar for a vector
 * @param[in] value The value
 * @param[in] multiple The multiple, not zero
 * @return Whether `value % multiple == 0`, per component.
 */
template <GenInteger G, OperandOf<G> M>
constexpr GenTypeOf<G, bool> is_multiple(const G& value, const M& multiple)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<bool>([](const T component, const T factor)
    {
        return component % factor == T{0};
    }, value, multiple);
}

/**
 * @brief Rounds up to a multiple.
 * @tparam G A scalar or vector of integers
 * @tparam M The type of @p multiple: like @p G, or a scalar for a vector
 * @param[in] value The value
 * @param[in] multiple The multiple, positive
 * @return The smallest multiple of @p multiple not less than @p value, per component.
 */
template <GenInteger G, OperandOf<G> M>
constexpr GenTypeOf<G> ceil_multiple(const G& value, const M& multiple)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T component, const T factor)
    {
        return detail::ceil_multiple_from(component, factor, static_cast<T>(component % factor));
    }, value, multiple);
}

/**
 * @brief Rounds up to a multiple.
 *
 * @remarks Unlike GLM, a positive multiple gives itself, not the next one.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam M The type of @p multiple: like @p G, or a scalar for a vector
 * @param[in] value The value
 * @param[in] multiple The multiple, positive
 * @return The smallest multiple of @p multiple not less than @p value, per
 *         component.
 */
template <GenFloat G, OperandOf<G> M>
inline GenTypeOf<G> ceil_multiple(const G& value, const M& multiple)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T component, const T factor)
    {
        return detail::ceil_multiple_from(component, factor, std::fmod(component, factor));
    }, value, multiple);
}

/**
 * @brief Rounds down to a multiple.
 * @tparam G A scalar or vector of integers
 * @tparam M The type of @p multiple: like @p G, or a scalar for a vector
 * @param[in] value The value
 * @param[in] multiple The multiple, positive
 * @return The largest multiple of @p multiple not greater than @p value, per component.
 */
template <GenInteger G, OperandOf<G> M>
constexpr GenTypeOf<G> floor_multiple(const G& value, const M& multiple)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T component, const T factor)
    {
        return detail::floor_multiple_from(component, factor, static_cast<T>(component % factor));
    }, value, multiple);
}

/**
 * @brief Rounds down to a multiple.
 *
 * @remarks Unlike GLM, a negative multiple gives itself, not the one below.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam M The type of @p multiple: like @p G, or a scalar for a vector
 * @param[in] value The value
 * @param[in] multiple The multiple, positive
 * @return The largest multiple of @p multiple not greater than @p value,
 *         per component.
 */
template <GenFloat G, OperandOf<G> M>
inline GenTypeOf<G> floor_multiple(const G& value, const M& multiple)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T component, const T factor)
    {
        return detail::floor_multiple_from(component, factor, std::fmod(component, factor));
    }, value, multiple);
}

/**
 * @brief Rounds to the nearest multiple, halves away from zero.
 *
 * @remarks Unlike GLM, whose `roundMultiple` rounds down, it rounds to the nearest.
 *
 * @tparam G A scalar or vector of integers
 * @tparam M The type of @p multiple: like @p G, or a scalar for a vector
 * @param[in] value The value, whose rounded multiple fits the element type
 * @param[in] multiple The multiple, positive
 * @return The multiple of @p multiple nearest to @p value, per component.
 */
template <GenInteger G, OperandOf<G> M>
constexpr GenTypeOf<G> round_multiple(const G& value, const M& multiple)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T component, const T factor)
    {
        return detail::round_multiple_from(component, factor, static_cast<T>(component % factor));
    }, value, multiple);
}

/**
 * @brief Rounds to the nearest multiple, halves away from zero.
 *
 * @remarks Unlike GLM, whose `roundMultiple` rounds down, it rounds to the nearest.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam M The type of @p multiple: like @p G, or a scalar for a vector
 * @param[in] value The value, whose rounded multiple fits the element type
 * @param[in] multiple The multiple, positive
 * @return The multiple of @p multiple nearest to @p value, per component.
 */
template <GenFloat G, OperandOf<G> M>
inline GenTypeOf<G> round_multiple(const G& value, const M& multiple)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T component, const T factor)
    {
        return detail::round_multiple_from(component, factor, std::fmod(component, factor));
    }, value, multiple);
}
} // namespace aest::math
