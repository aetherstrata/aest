/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Packing.cppm
 * @brief Partition `aest.math:packing`: normalized integers, half floats and
 *        the packed formats of GLSL and GLM.
 *
 * pack_unorm(), pack_snorm() and pack_half() quantize each component into
 * an integer of a chosen type; `std::bit_cast` turns the resulting vector
 * into a word. The GLSL functions pack_unorm4x8() and the like, and GLM's
 * layouts such as pack_f2x11_1x10(), pack into one word with the first
 * component in the lowest bits. All are constexpr.
 *
 * Quantizing clamps to the normalized range and rounds halfway away from
 * zero, as GLSL's `round(clamp(v, 0, 1) * max)`; NaN packs to 0.
 */
export module aest.math:packing;

import std;
import :vector;
import :shape;

namespace aest::math::detail
{
/** @brief Exponent bias of the 5-bit exponent shared by half, 11-bit and 10-bit floats. */
inline constexpr std::int32_t FLOAT5_BIAS = 15;

/** @brief Largest biased exponent of a finite 5-bit-exponent float. */
inline constexpr std::int32_t FLOAT5_MAX_EXPONENT = 30;

/** @brief Exponent bias of a 32-bit float. */
inline constexpr std::int32_t FLOAT32_BIAS = 127;

/** @brief Width of the mantissa of a 32-bit float. */
inline constexpr std::int32_t FLOAT32_MANTISSA = 23;

/** @brief Mantissa width of a half float. */
inline constexpr std::int32_t HALF_MANTISSA = 10;

/** @brief Mantissa width of the 11-bit unsigned floats of pack_f2x11_1x10(). */
inline constexpr std::int32_t FLOAT11_MANTISSA = 6;

/** @brief Mantissa width of the 10-bit unsigned float of pack_f2x11_1x10(). */
inline constexpr std::int32_t FLOAT10_MANTISSA = 5;

/** @brief Mantissa width of each component of pack_f3x9_e1x5(). */
inline constexpr std::int32_t SHARED_MANTISSA = 9;

/** @brief Largest value of a component of pack_f3x9_e1x5(): `511 / 512 * 2^16`. */
inline constexpr float SHARED_MAX = 65408.F;

/**
 * @brief A float with value 2 raised to @p exponent.
 * @param[in] exponent The power of 2, in the range of normal floats (-126 to 127)
 * @return 2^@p exponent, exactly.
 */
constexpr float power_of_two(const std::int32_t exponent)
{
    return std::bit_cast<float>(static_cast<std::uint32_t>(exponent + FLOAT32_BIAS)
                                << FLOAT32_MANTISSA);
}

/**
 * @brief Encodes a non-negative float into an unsigned float with a 5-bit
 *        exponent (bias 15) and @p Mantissa bits, rounding to nearest even.
 *
 * Values too large for the format round to infinity; values too small
 * become subnormals or 0.
 *
 * @tparam Mantissa The mantissa width: 10 for half, 6 or 5 for pack_f2x11_1x10()
 * @param[in] value The value, finite and 0 or greater
 * @return The bits, exponent above the mantissa.
 */
template <std::int32_t Mantissa>
constexpr std::uint32_t encode_float5(const float value)
{
    const auto bits     = std::bit_cast<std::uint32_t>(value);
    const auto exponent = static_cast<std::int32_t>(bits >> FLOAT32_MANTISSA) - FLOAT32_BIAS;
    const std::uint32_t mantissa = bits & ((1U << FLOAT32_MANTISSA) - 1);

    if (exponent > FLOAT5_MAX_EXPONENT - FLOAT5_BIAS)
        return std::uint32_t{FLOAT5_MAX_EXPONENT + 1} << Mantissa; // infinity

    // The significand with its implicit 1, and how far to shift it into the
    // mantissa: further for subnormals, whose exponent is fixed at 1 - bias
    const std::uint32_t significand = (1U << FLOAT32_MANTISSA) | mantissa;
    const bool subnormal            = exponent < 1 - FLOAT5_BIAS;
    const std::int32_t shift =
        FLOAT32_MANTISSA - Mantissa + (subnormal ? 1 - FLOAT5_BIAS - exponent : 0);
    if (shift > FLOAT32_MANTISSA + 1)
        return 0; // below half of the smallest subnormal, float zero included

    // Biased exponent above the mantissa; a rounding carry moves into the
    // exponent, up to infinity
    const std::uint32_t biased =
        subnormal ? 0U : static_cast<std::uint32_t>(exponent + FLOAT5_BIAS) << Mantissa;
    const std::uint32_t kept      = significand >> shift;
    const std::uint32_t remainder = significand & ((1U << shift) - 1);
    const std::uint32_t halfway   = 1U << (shift - 1);
    const bool roundUp = remainder > halfway || (remainder == halfway && (kept & 1U) != 0);
    return (biased | (kept & ((1U << Mantissa) - 1))) + (roundUp ? 1U : 0U);
}

/**
 * @brief Decodes an unsigned float with a 5-bit exponent (bias 15) and
 *        @p Mantissa bits.
 * @tparam Mantissa The mantissa width: 10 for half, 6 or 5 for pack_f2x11_1x10()
 * @param[in] bits The bits, exponent above the mantissa
 * @return The value, exactly: subnormals, infinity and NaN included.
 */
template <std::int32_t Mantissa>
constexpr float decode_float5(const std::uint32_t bits)
{
    const auto exponent          = static_cast<std::int32_t>(bits >> Mantissa);
    const std::uint32_t mantissa = bits & ((1U << Mantissa) - 1);

    if (exponent == FLOAT5_MAX_EXPONENT + 1)
        return mantissa == 0 ? std::numeric_limits<float>::infinity()
                             : std::numeric_limits<float>::quiet_NaN();

    if (exponent == 0)
        return static_cast<float>(mantissa) * power_of_two(1 - FLOAT5_BIAS - Mantissa);

    return std::bit_cast<float>(static_cast<std::uint32_t>(exponent - FLOAT5_BIAS + FLOAT32_BIAS)
                                    << FLOAT32_MANTISSA
                                | mantissa << (FLOAT32_MANTISSA - Mantissa));
}

/**
 * @brief Encodes a float into an unsigned float with a 5-bit exponent:
 *        encode_float5() with negative numbers, infinity and NaN handled.
 * @tparam Mantissa The mantissa width: 6 or 5
 * @param[in] value The value
 * @return The bits: 0 for negative numbers, infinity for infinity and for
 *         values too large, all ones for NaN.
 */
template <std::int32_t Mantissa>
constexpr std::uint32_t to_unsigned_float5(const float value)
{
    constexpr std::uint32_t infinity = std::uint32_t{FLOAT5_MAX_EXPONENT + 1} << Mantissa;
    if (value != value)
        return infinity | ((1U << Mantissa) - 1);
    if (value <= 0.F)
        return 0;
    if (value == std::numeric_limits<float>::infinity())
        return infinity;
    return encode_float5<Mantissa>(value);
}

/**
 * @brief Converts a float to an IEEE 754 half, rounding to nearest even.
 * @param[in] value The float
 * @return The bits of the half: beyond 65504 infinity, NaN as the quiet NaN
 *         `0x7E00`, both with the sign of @p value.
 */
constexpr std::uint16_t to_half(const float value)
{
    const auto bits                 = std::bit_cast<std::uint32_t>(value);
    const std::uint32_t sign        = (bits >> 16U) & 0x8000U;
    const std::uint32_t magnitude   = bits & 0x7FFF'FFFFU;
    constexpr std::uint32_t infBits = 0x7F80'0000U;

    if (magnitude > infBits)
        return static_cast<std::uint16_t>(sign | 0x7E00U);
    if (magnitude == infBits)
        return static_cast<std::uint16_t>(sign | 0x7C00U);
    return static_cast<std::uint16_t>(
        sign | encode_float5<HALF_MANTISSA>(std::bit_cast<float>(magnitude)));
}

/**
 * @brief Converts an IEEE 754 half to a float, exactly.
 * @param[in] half The bits of the half
 * @return The value: subnormals, signed zeros, infinities and NaN included.
 */
constexpr float from_half(const std::uint16_t half)
{
    const float magnitude = decode_float5<HALF_MANTISSA>(half & 0x7FFFU);
    return (half & 0x8000U) != 0 ? -magnitude : magnitude;
}

/**
 * @brief Rounds a non-negative value to the nearest integer, halfway up.
 * @tparam F The floating-point type
 * @param[in] value The value, 0 or greater and below 2 to the digits of @p F
 * @return The nearest integer, as `std::round` gives it.
 */
template <std::floating_point F>
constexpr std::uint64_t round_half_up(const F value)
{
    // Exact: the integer part shares the exponent of value
    const auto whole = static_cast<std::uint64_t>(value);
    return value - static_cast<F>(whole) >= F{1} / F{2} ? whole + 1 : whole;
}

/**
 * @brief Quantizes to an unsigned normalized integer.
 * @tparam F The floating-point type
 * @param[in] value The value, clamped to [0, 1]
 * @param[in] max The largest integer, `2^bits - 1`
 * @return `round(clamp(value, 0, 1) * max)`; 0 for NaN.
 */
template <std::floating_point F>
constexpr std::uint64_t to_unorm(const F value, const std::uint64_t max)
{
    // NaN fails both comparisons and packs to 0
    const F clamped = value > F{0} ? (value < F{1} ? value : F{1}) : F{0};
    return round_half_up(clamped * static_cast<F>(max));
}

/**
 * @brief Converts an unsigned normalized integer back to [0, 1].
 * @tparam F The floating-point type
 * @param[in] value The integer
 * @param[in] max The largest integer, `2^bits - 1`
 * @return `value / max`.
 */
template <std::floating_point F>
constexpr F from_unorm(const std::uint64_t value, const std::uint64_t max)
{
    return static_cast<F>(value) / static_cast<F>(max);
}

/**
 * @brief Quantizes to a signed normalized integer.
 * @tparam F The floating-point type
 * @param[in] value The value, clamped to [-1, 1]
 * @param[in] max The largest integer, `2^(bits - 1) - 1`
 * @return `round(clamp(value, -1, 1) * max)`, halfway away from zero; 0 for
 *         NaN.
 */
template <std::floating_point F>
constexpr std::int64_t to_snorm(const F value, const std::int64_t max)
{
    if (value != value)
        return 0;
    const F clamped    = value < F{-1} ? F{-1} : (F{1} < value ? F{1} : value);
    const auto rounded = static_cast<std::int64_t>(
        round_half_up((clamped < F{0} ? -clamped : clamped) * static_cast<F>(max)));
    return clamped < F{0} ? -rounded : rounded;
}

/**
 * @brief Converts a signed normalized integer back to [-1, 1].
 * @tparam F The floating-point type
 * @param[in] value The integer
 * @param[in] max The largest integer, `2^(bits - 1) - 1`
 * @return `max(value / max, -1)`: the lowest integer gives -1 too.
 */
template <std::floating_point F>
constexpr F from_snorm(const std::int64_t value, const std::int64_t max)
{
    const F ratio = static_cast<F>(value) / static_cast<F>(max);
    return ratio < F{-1} ? F{-1} : ratio;
}

/**
 * @brief The mask of the lowest @p width bits.
 * @param[in] width The number of bits, 1 to 63
 * @return `2^width - 1`.
 */
constexpr std::uint64_t field_mask(const std::int32_t width)
{
    return (std::uint64_t{1} << width) - 1;
}

/**
 * @brief Joins fields into a word, the first in the lowest bits.
 * @tparam W The word type
 * @tparam N The number of fields
 * @param[in] fields The fields, each cut to its width
 * @param[in] widths The width of each field, in bits
 * @return The word.
 */
template <std::unsigned_integral W, std::size_t N>
constexpr W join_fields(const std::array<std::uint64_t, N>& fields,
                        const std::array<std::int32_t, N>& widths)
{
    std::uint64_t word  = 0;
    std::int32_t offset = 0;
    for (std::size_t index = 0; index < N; ++index)
    {
        word |= (fields[index] & field_mask(widths[index])) << offset;
        offset += widths[index];
    }
    return static_cast<W>(word);
}

/**
 * @brief Splits a word into fields, the first from the lowest bits.
 * @tparam N The number of fields
 * @param[in] word The word
 * @param[in] widths The width of each field, in bits
 * @return The fields.
 */
template <std::size_t N>
constexpr std::array<std::uint64_t, N> split_fields(const std::uint64_t word,
                                                    const std::array<std::int32_t, N>& widths)
{
    std::array<std::uint64_t, N> fields{};
    std::int32_t offset = 0;
    for (std::size_t index = 0; index < N; ++index)
    {
        fields[index] = (word >> offset) & field_mask(widths[index]);
        offset += widths[index];
    }
    return fields;
}

/**
 * @brief Reads a field as a two's complement number.
 * @param[in] field The field, in its lowest bits
 * @param[in] width The width of the field, in bits
 * @return The field, its top bit copied up.
 */
constexpr std::int64_t sign_extend(const std::uint64_t field, const std::int32_t width)
{
    const std::uint64_t top = std::uint64_t{1} << (width - 1);
    return static_cast<std::int64_t>(field ^ top) - static_cast<std::int64_t>(top);
}

/**
 * @brief Packs the components of @p value as unsigned normalized fields.
 * @tparam W The word type
 * @tparam Widths The width of each field, in bits
 * @tparam V The vector-like type, of one component per field
 * @param[in] value The components
 * @return The word, the first component in the lowest bits.
 */
template <std::unsigned_integral W, std::int32_t... Widths, typename V>
constexpr W pack_unorm_fields(const V& value)
{
    constexpr std::array<std::int32_t, sizeof...(Widths)> widths{Widths...};
    std::array<std::uint64_t, sizeof...(Widths)> fields{};
    for (const auto [field, component, width] : std::views::zip(fields, value, widths))
        field = to_unorm(component, field_mask(width));
    return join_fields<W>(fields, widths);
}

/**
 * @brief Unpacks unsigned normalized fields into components.
 * @tparam Widths The width of each field, in bits
 * @param[in] word The word, the first field in the lowest bits
 * @return The components, in [0, 1].
 */
template <std::int32_t... Widths>
constexpr Vector<float, sizeof...(Widths)> unpack_unorm_fields(const std::uint64_t word)
{
    constexpr std::array<std::int32_t, sizeof...(Widths)> widths{Widths...};
    const auto fields = split_fields(word, widths);
    Vector<float, sizeof...(Widths)> result;
    for (const auto [component, field, width] : std::views::zip(result, fields, widths))
        component = from_unorm<float>(field, field_mask(width));
    return result;
}

/**
 * @brief Packs the components of @p value as signed normalized fields.
 * @tparam W The word type
 * @tparam Widths The width of each field, in bits
 * @tparam V The vector-like type, of one component per field
 * @param[in] value The components
 * @return The word, the first component in the lowest bits.
 */
template <std::unsigned_integral W, std::int32_t... Widths, typename V>
constexpr W pack_snorm_fields(const V& value)
{
    constexpr std::array<std::int32_t, sizeof...(Widths)> widths{Widths...};
    std::array<std::uint64_t, sizeof...(Widths)> fields{};
    for (const auto [field, component, width] : std::views::zip(fields, value, widths))
        field = static_cast<std::uint64_t>(
            to_snorm(component, static_cast<std::int64_t>(field_mask(width - 1))));
    return join_fields<W>(fields, widths);
}

/**
 * @brief Unpacks signed normalized fields into components.
 * @tparam Widths The width of each field, in bits
 * @param[in] word The word, the first field in the lowest bits
 * @return The components, in [-1, 1].
 */
template <std::int32_t... Widths>
constexpr Vector<float, sizeof...(Widths)> unpack_snorm_fields(const std::uint64_t word)
{
    constexpr std::array<std::int32_t, sizeof...(Widths)> widths{Widths...};
    const auto fields = split_fields(word, widths);
    Vector<float, sizeof...(Widths)> result;
    for (const auto [component, field, width] : std::views::zip(result, fields, widths))
        component = from_snorm<float>(sign_extend(field, width),
                                      static_cast<std::int64_t>(field_mask(width - 1)));
    return result;
}

/**
 * @brief Components that pack as `float`: integers or `float`, not `double`,
 *        as the vector forms take `float` only.
 * @tparam A The types of the components
 */
template <typename... A>
concept FloatComponents =
    (Arithmetic<A> && ...) && std::same_as<std::common_type_t<float, A...>, float>;
} // namespace aest::math::detail

export namespace aest::math
{
/// @name Per component
/// @{

/**
 * @brief Quantizes to unsigned normalized integers
 * @tparam U The unsigned integer type of the result, of fewer bits than the
 *           significand of the input: `std::uint8_t` or `std::uint16_t` for
 *           `float`, up to `std::uint32_t` for `double`
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, clamped to [0, 1]
 * @return `round(clamp(x, 0, 1) * max)` with `max` the largest @p U, per
 *         component; 0 for NaN.
 */
template <std::unsigned_integral U, GenFloat G>
    requires(!std::same_as<U, bool>
             && std::numeric_limits<U>::digits < std::numeric_limits<ElementTypeOf<G>>::digits)
constexpr GenTypeOf<G, U> pack_unorm(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<U>([](const T value)
    {
        return static_cast<U>(detail::to_unorm(value, std::numeric_limits<U>::max()));
    }, x);
}

/**
 * @brief pack_unorm() from 2 to 4 components: `pack_unorm<std::uint8_t>(r, g, b, a)`
 *        is `pack_unorm<std::uint8_t>(Vec4<float>{r, g, b, a})`.
 *
 * The components form a vector of their common type and `float`: `float`
 * for integers and `float`, `double` when one is `double`.
 *
 * @tparam U The unsigned integer type of the result, as for the vector form
 * @tparam A The types of the components, integers or floating-point
 * @param[in] components The components, `x` first, each clamped to [0, 1]
 * @return The vector of quantized components.
 */
template <std::unsigned_integral U, Arithmetic... A>
    requires(sizeof...(A) >= 2 && sizeof...(A) <= 4 && !std::same_as<U, bool>
             && std::numeric_limits<U>::digits
                    < std::numeric_limits<std::common_type_t<float, A...>>::digits)
constexpr Vector<U, sizeof...(A)> pack_unorm(const A... components)
{
    using T = std::common_type_t<float, A...>;
    return pack_unorm<U>(Vector<T, sizeof...(A)>{static_cast<T>(components)...});
}

/**
 * @brief Converts unsigned normalized integers back to [0, 1]
 * @tparam F The floating-point type of the result, `float` by default
 * @tparam G A scalar or vector of unsigned integers, of fewer bits than the
 *           significand of @p F
 * @param[in] x The integers
 * @return `x / max` with `max` the largest value of the element type, per
 *         component.
 */
template <std::floating_point F = float, GenUnsigned G>
    requires(std::numeric_limits<ElementTypeOf<G>>::digits < std::numeric_limits<F>::digits)
constexpr GenTypeOf<G, F> unpack_unorm(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<F>([](const T value)
    {
        return detail::from_unorm<F>(value, std::numeric_limits<T>::max());
    }, x);
}

/**
 * @brief Quantizes to signed normalized integers
 * @tparam I The signed integer type of the result, of fewer bits than the
 *           significand of the input: `std::int8_t` or `std::int16_t` for
 *           `float`, up to `std::int32_t` for `double`
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, clamped to [-1, 1]
 * @return `round(clamp(x, -1, 1) * max)` with `max` the largest @p I,
 *         halfway away from zero, per component; 0 for NaN.
 */
template <std::signed_integral I, GenFloat G>
    requires(std::numeric_limits<I>::digits < std::numeric_limits<ElementTypeOf<G>>::digits)
constexpr GenTypeOf<G, I> pack_snorm(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<I>([](const T value)
    {
        return static_cast<I>(detail::to_snorm(value, std::numeric_limits<I>::max()));
    }, x);
}

/**
 * @brief pack_snorm() from 2 to 4 components: `pack_snorm<std::int8_t>(x, y, z)`
 *        is `pack_snorm<std::int8_t>(Vec3<float>{x, y, z})`.
 *
 * The components form a vector of their common type and `float`, as for
 * pack_unorm().
 *
 * @tparam I The signed integer type of the result, as for the vector form
 * @tparam A The types of the components, integers or floating-point
 * @param[in] components The components, `x` first, each clamped to [-1, 1]
 * @return The vector of quantized components.
 */
template <std::signed_integral I, Arithmetic... A>
    requires(sizeof...(A) >= 2 && sizeof...(A) <= 4
             && std::numeric_limits<I>::digits
                    < std::numeric_limits<std::common_type_t<float, A...>>::digits)
constexpr Vector<I, sizeof...(A)> pack_snorm(const A... components)
{
    using T = std::common_type_t<float, A...>;
    return pack_snorm<I>(Vector<T, sizeof...(A)>{static_cast<T>(components)...});
}

/**
 * @brief Converts signed normalized integers back to [-1, 1]
 * @tparam F The floating-point type of the result, `float` by default
 * @tparam G A scalar or vector of signed integers, of fewer bits than the
 *           significand of @p F
 * @param[in] x The integers
 * @return `max(x / max, -1)` with `max` the largest value of the element
 *         type, per component: the lowest integer gives -1 too.
 */
template <std::floating_point F = float, GenInteger G>
    requires(std::is_signed_v<ElementTypeOf<G>>
             && std::numeric_limits<ElementTypeOf<G>>::digits < std::numeric_limits<F>::digits)
constexpr GenTypeOf<G, F> unpack_snorm(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<F>([](const T value)
    {
        return detail::from_snorm<F>(value, std::numeric_limits<T>::max());
    }, x);
}

/**
 * @brief Converts to IEEE 754 half floats
 * @tparam G A scalar or vector of `float`
 * @param[in] x The value
 * @return The bits of the nearest half, ties to even, per component: beyond 65504
 *         infinity, NaN as the quiet NaN `0x7E00`, both with the sign of @p x.
 */
template <GenType G>
    requires std::same_as<ElementTypeOf<G>, float>
constexpr GenTypeOf<G, std::uint16_t> pack_half(const G& x)
{
    return detail::componentwise<std::uint16_t>([](const float value)
    {
        return detail::to_half(value);
    }, x);
}

/**
 * @brief pack_half() from 2 to 4 components: `pack_half(1.F, 2.F, 3.F, 4.F)`
 *        is `pack_half(Vec4<float>{1.F, 2.F, 3.F, 4.F})`.
 * @tparam A The types of the components, integers or `float`
 * @param[in] components The components, `x` first
 * @return The vector of the bits of each half, as for the vector form.
 */
template <typename... A>
    requires(sizeof...(A) >= 2 && sizeof...(A) <= 4 && detail::FloatComponents<A...>)
constexpr Vector<std::uint16_t, sizeof...(A)> pack_half(const A... components)
{
    return pack_half(Vector<float, sizeof...(A)>{static_cast<float>(components)...});
}

/**
 * @brief Converts IEEE 754 half floats to `float`
 * @tparam G A scalar or vector of `std::uint16_t`
 * @param[in] x The bits of the halves
 * @return The values, exactly: subnormals, signed zeros, infinities and NaN
 *         included, per component.
 */
template <GenType G>
    requires std::same_as<ElementTypeOf<G>, std::uint16_t>
constexpr GenTypeOf<G, float> unpack_half(const G& x)
{
    return detail::componentwise<float>([](const std::uint16_t value)
    {
        return detail::from_half(value);
    }, x);
}

/// @}
/// @name GLSL words
/// @{

/**
 * @brief Packs 4 components into unsigned normalized bytes, GLSL
 *        `packUnorm4x8`.
 * @tparam V A vector-like type of 4 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The word, `x` in bits 0-7 up to `w` in bits 24-31.
 */
template <VectorOfShape<float, 4> V>
constexpr std::uint32_t pack_unorm4x8(const V& value)
{
    return detail::pack_unorm_fields<std::uint32_t, 8, 8, 8, 8>(value);
}

/**
 * @brief pack_unorm4x8() from its components: `pack_unorm4x8(x, y, z, w)` is
 *        `pack_unorm4x8(Vec4<float>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_unorm4x8() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z, Arithmetic W>
    requires detail::FloatComponents<X, Y, Z, W>
constexpr std::uint32_t pack_unorm4x8(const X x, const Y y, const Z z, const W w)
{
    return pack_unorm4x8(Vec4{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z),
                              static_cast<float>(w)});
}

/**
 * @brief Unpacks 4 unsigned normalized bytes, GLSL `unpackUnorm4x8`.
 * @param[in] word The word, `x` in bits 0-7 up to `w` in bits 24-31
 * @return The components, `byte / 255`.
 */
constexpr Vec4<float> unpack_unorm4x8(const std::uint32_t word)
{
    return detail::unpack_unorm_fields<8, 8, 8, 8>(word);
}

/**
 * @brief Packs 4 components into signed normalized bytes, GLSL
 *        `packSnorm4x8`.
 * @tparam V A vector-like type of 4 `float`
 * @param[in] value The components, clamped to [-1, 1]
 * @return The word, `x` in bits 0-7 up to `w` in bits 24-31.
 */
template <VectorOfShape<float, 4> V>
constexpr std::uint32_t pack_snorm4x8(const V& value)
{
    return detail::pack_snorm_fields<std::uint32_t, 8, 8, 8, 8>(value);
}

/**
 * @brief pack_snorm4x8() from its components: `pack_snorm4x8(x, y, z, w)` is
 *        `pack_snorm4x8(Vec4<float>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_snorm4x8() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z, Arithmetic W>
    requires detail::FloatComponents<X, Y, Z, W>
constexpr std::uint32_t pack_snorm4x8(const X x, const Y y, const Z z, const W w)
{
    return pack_snorm4x8(Vec4{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z),
                              static_cast<float>(w)});
}

/**
 * @brief Unpacks 4 signed normalized bytes, GLSL `unpackSnorm4x8`.
 * @param[in] word The word, `x` in bits 0-7 up to `w` in bits 24-31
 * @return The components, `max(byte / 127, -1)`.
 */
constexpr Vec4<float> unpack_snorm4x8(const std::uint32_t word)
{
    return detail::unpack_snorm_fields<8, 8, 8, 8>(word);
}

/**
 * @brief Packs 2 components into unsigned normalized 16-bit integers, GLSL
 *        `packUnorm2x16`.
 * @tparam V A vector-like type of 2 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The word, `x` in bits 0-15 and `y` in bits 16-31.
 */
template <VectorOfShape<float, 2> V>
constexpr std::uint32_t pack_unorm2x16(const V& value)
{
    return detail::pack_unorm_fields<std::uint32_t, 16, 16>(value);
}

/**
 * @brief pack_unorm2x16() from its components: `pack_unorm2x16(x, y)` is
 *        `pack_unorm2x16(Vec2<float>{x, y})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @return The packed value, as pack_unorm2x16() packs the vector.
 */
template <Arithmetic X, Arithmetic Y>
    requires detail::FloatComponents<X, Y>
constexpr std::uint32_t pack_unorm2x16(const X x, const Y y)
{
    return pack_unorm2x16(Vec2{static_cast<float>(x), static_cast<float>(y)});
}

/**
 * @brief Unpacks 2 unsigned normalized 16-bit integers, GLSL
 *        `unpackUnorm2x16`.
 * @param[in] word The word, `x` in bits 0-15 and `y` in bits 16-31
 * @return The components, `integer / 65535`.
 */
constexpr Vec2<float> unpack_unorm2x16(const std::uint32_t word)
{
    return detail::unpack_unorm_fields<16, 16>(word);
}

/**
 * @brief Packs 2 components into signed normalized 16-bit integers, GLSL
 *        `packSnorm2x16`.
 * @tparam V A vector-like type of 2 `float`
 * @param[in] value The components, clamped to [-1, 1]
 * @return The word, `x` in bits 0-15 and `y` in bits 16-31.
 */
template <VectorOfShape<float, 2> V>
constexpr std::uint32_t pack_snorm2x16(const V& value)
{
    return detail::pack_snorm_fields<std::uint32_t, 16, 16>(value);
}

/**
 * @brief pack_snorm2x16() from its components: `pack_snorm2x16(x, y)` is
 *        `pack_snorm2x16(Vec2<float>{x, y})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @return The packed value, as pack_snorm2x16() packs the vector.
 */
template <Arithmetic X, Arithmetic Y>
    requires detail::FloatComponents<X, Y>
constexpr std::uint32_t pack_snorm2x16(const X x, const Y y)
{
    return pack_snorm2x16(Vec2{static_cast<float>(x), static_cast<float>(y)});
}

/**
 * @brief Unpacks 2 signed normalized 16-bit integers, GLSL
 *        `unpackSnorm2x16`.
 * @param[in] word The word, `x` in bits 0-15 and `y` in bits 16-31
 * @return The components, `max(integer / 32767, -1)`.
 */
constexpr Vec2<float> unpack_snorm2x16(const std::uint32_t word)
{
    return detail::unpack_snorm_fields<16, 16>(word);
}

/**
 * @brief Packs 2 components into half floats, GLSL `packHalf2x16`.
 * @tparam V A vector-like type of 2 `float`
 * @param[in] value The components
 * @return The word, `x` in bits 0-15 and `y` in bits 16-31, each as
 *         pack_half() converts it.
 */
template <VectorOfShape<float, 2> V>
constexpr std::uint32_t pack_half2x16(const V& value)
{
    return detail::to_half(value[0]) | std::uint32_t{detail::to_half(value[1])} << 16U;
}

/**
 * @brief pack_half2x16() from its components: `pack_half2x16(x, y)` is
 *        `pack_half2x16(Vec2<float>{x, y})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @return The packed value, as pack_half2x16() packs the vector.
 */
template <Arithmetic X, Arithmetic Y>
    requires detail::FloatComponents<X, Y>
constexpr std::uint32_t pack_half2x16(const X x, const Y y)
{
    return pack_half2x16(Vec2{static_cast<float>(x), static_cast<float>(y)});
}

/**
 * @brief Unpacks 2 half floats, GLSL `unpackHalf2x16`.
 * @param[in] word The word, `x` in bits 0-15 and `y` in bits 16-31
 * @return The components, exactly.
 */
constexpr Vec2<float> unpack_half2x16(const std::uint32_t word)
{
    return {detail::from_half(static_cast<std::uint16_t>(word)),
            detail::from_half(static_cast<std::uint16_t>(word >> 16U))};
}

/// @}
/// @name Small unsigned normalized layouts
/// @{

/**
 * @brief Packs 2 components into 4-bit unsigned normalized fields
 * @tparam V A vector-like type of 2 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The byte, `x` in bits 0-3 and `y` in bits 4-7.
 */
template <VectorOfShape<float, 2> V>
constexpr std::uint8_t pack_unorm2x4(const V& value)
{
    return detail::pack_unorm_fields<std::uint8_t, 4, 4>(value);
}

/**
 * @brief pack_unorm2x4() from its components: `pack_unorm2x4(x, y)` is
 *        `pack_unorm2x4(Vec2<float>{x, y})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @return The packed value, as pack_unorm2x4() packs the vector.
 */
template <Arithmetic X, Arithmetic Y>
    requires detail::FloatComponents<X, Y>
constexpr std::uint8_t pack_unorm2x4(const X x, const Y y)
{
    return pack_unorm2x4(Vec2{static_cast<float>(x), static_cast<float>(y)});
}

/**
 * @brief Unpacks 2 4-bit unsigned normalized fields,
 * @param[in] byte The byte, `x` in bits 0-3 and `y` in bits 4-7
 * @return The components, `field / 15`.
 */
constexpr Vec2<float> unpack_unorm2x4(const std::uint8_t byte)
{
    return detail::unpack_unorm_fields<4, 4>(byte);
}

/**
 * @brief Packs 4 components into 4-bit unsigned normalized fields
 * @tparam V A vector-like type of 4 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The word, `x` in bits 0-3 up to `w` in bits 12-15.
 */
template <VectorOfShape<float, 4> V>
constexpr std::uint16_t pack_unorm4x4(const V& value)
{
    return detail::pack_unorm_fields<std::uint16_t, 4, 4, 4, 4>(value);
}

/**
 * @brief pack_unorm4x4() from its components: `pack_unorm4x4(x, y, z, w)` is
 *        `pack_unorm4x4(Vec4<float>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_unorm4x4() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z, Arithmetic W>
    requires detail::FloatComponents<X, Y, Z, W>
constexpr std::uint16_t pack_unorm4x4(const X x, const Y y, const Z z, const W w)
{
    return pack_unorm4x4(Vec4{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z),
                              static_cast<float>(w)});
}

/**
 * @brief Unpacks 4 4-bit unsigned normalized fields
 * @param[in] word The word, `x` in bits 0-3 up to `w` in bits 12-15
 * @return The components, `field / 15`.
 */
constexpr Vec4<float> unpack_unorm4x4(const std::uint16_t word)
{
    return detail::unpack_unorm_fields<4, 4, 4, 4>(word);
}

/**
 * @brief Packs 3 components into 5-, 6- and 5-bit unsigned normalized fields
 * @tparam V A vector-like type of 3 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The word, `x` in bits 0-4, `y` in 5-10 and `z` in 11-15: red in
 *         `z` gives Vulkan's `R5G6B5_UNORM_PACK16`.
 */
template <VectorOfShape<float, 3> V>
constexpr std::uint16_t pack_unorm1x5_1x6_1x5(const V& value)
{
    return detail::pack_unorm_fields<std::uint16_t, 5, 6, 5>(value);
}

/**
 * @brief pack_unorm1x5_1x6_1x5() from its components: `pack_unorm1x5_1x6_1x5(x, y, z)` is
 *        `pack_unorm1x5_1x6_1x5(Vec3<float>{x, y, z})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @return The packed value, as pack_unorm1x5_1x6_1x5() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z>
    requires detail::FloatComponents<X, Y, Z>
constexpr std::uint16_t pack_unorm1x5_1x6_1x5(const X x, const Y y, const Z z)
{
    return pack_unorm1x5_1x6_1x5(
        Vec3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
}

/**
 * @brief Unpacks 5-, 6- and 5-bit unsigned normalized fields
 * @param[in] word The word, `x` in bits 0-4, `y` in 5-10 and `z` in 11-15
 * @return The components, `field / 31` and `field / 63`.
 */
constexpr Vec3<float> unpack_unorm1x5_1x6_1x5(const std::uint16_t word)
{
    return detail::unpack_unorm_fields<5, 6, 5>(word);
}

/**
 * @brief Packs 4 components into three 5-bit and one 1-bit unsigned normalized fields
 * @tparam V A vector-like type of 4 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The word, `x`, `y` and `z` in bits 0-4, 5-9 and 10-14, `w` in
 *         bit 15.
 */
template <VectorOfShape<float, 4> V>
constexpr std::uint16_t pack_unorm3x5_1x1(const V& value)
{
    return detail::pack_unorm_fields<std::uint16_t, 5, 5, 5, 1>(value);
}

/**
 * @brief pack_unorm3x5_1x1() from its components: `pack_unorm3x5_1x1(x, y, z, w)` is
 *        `pack_unorm3x5_1x1(Vec4<float>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_unorm3x5_1x1() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z, Arithmetic W>
    requires detail::FloatComponents<X, Y, Z, W>
constexpr std::uint16_t pack_unorm3x5_1x1(const X x, const Y y, const Z z, const W w)
{
    return pack_unorm3x5_1x1(Vec4{static_cast<float>(x), static_cast<float>(y),
                                  static_cast<float>(z), static_cast<float>(w)});
}

/**
 * @brief Unpacks three 5-bit and one 1-bit unsigned normalized fields
 * @param[in] word The word, `x`, `y` and `z` in bits 0-4, 5-9 and 10-14,
 *                 `w` in bit 15
 * @return The components, `field / 31` and `w` 0 or 1.
 */
constexpr Vec4<float> unpack_unorm3x5_1x1(const std::uint16_t word)
{
    return detail::unpack_unorm_fields<5, 5, 5, 1>(word);
}

/**
 * @brief Packs 3 components into 3-, 3- and 2-bit unsigned normalized fields
 * @tparam V A vector-like type of 3 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The byte, `x` in bits 0-2, `y` in 3-5 and `z` in 6-7.
 */
template <VectorOfShape<float, 3> V>
constexpr std::uint8_t pack_unorm2x3_1x2(const V& value)
{
    return detail::pack_unorm_fields<std::uint8_t, 3, 3, 2>(value);
}

/**
 * @brief pack_unorm2x3_1x2() from its components: `pack_unorm2x3_1x2(x, y, z)` is
 *        `pack_unorm2x3_1x2(Vec3<float>{x, y, z})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @return The packed value, as pack_unorm2x3_1x2() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z>
    requires detail::FloatComponents<X, Y, Z>
constexpr std::uint8_t pack_unorm2x3_1x2(const X x, const Y y, const Z z)
{
    return pack_unorm2x3_1x2(
        Vec3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
}

/**
 * @brief Unpacks 3-, 3- and 2-bit unsigned normalized fields
 * @param[in] byte The byte, `x` in bits 0-2, `y` in 3-5 and `z` in 6-7
 * @return The components, `field / 7` and `field / 3`.
 */
constexpr Vec3<float> unpack_unorm2x3_1x2(const std::uint8_t byte)
{
    return detail::unpack_unorm_fields<3, 3, 2>(byte);
}

/// @}
/// @name 10-10-10-2 layouts
/// @{

/**
 * @brief Packs 4 components into three 10-bit and one 2-bit unsigned normalized fields
 * @tparam V A vector-like type of 4 `float`
 * @param[in] value The components, clamped to [0, 1]
 * @return The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29, `w` in
 *         bits 30-31: Vulkan's `A2B10G10R10_UNORM_PACK32` for RGBA.
 */
template <VectorOfShape<float, 4> V>
constexpr std::uint32_t pack_unorm3x10_1x2(const V& value)
{
    return detail::pack_unorm_fields<std::uint32_t, 10, 10, 10, 2>(value);
}

/**
 * @brief pack_unorm3x10_1x2() from its components: `pack_unorm3x10_1x2(x, y, z, w)` is
 *        `pack_unorm3x10_1x2(Vec4<float>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_unorm3x10_1x2() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z, Arithmetic W>
    requires detail::FloatComponents<X, Y, Z, W>
constexpr std::uint32_t pack_unorm3x10_1x2(const X x, const Y y, const Z z, const W w)
{
    return pack_unorm3x10_1x2(Vec4{static_cast<float>(x), static_cast<float>(y),
                                   static_cast<float>(z), static_cast<float>(w)});
}

/**
 * @brief Unpacks three 10-bit and one 2-bit unsigned normalized fields
 * @param[in] word The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29,
 *                 `w` in bits 30-31
 * @return The components, `field / 1023` and `w / 3`.
 */
constexpr Vec4<float> unpack_unorm3x10_1x2(const std::uint32_t word)
{
    return detail::unpack_unorm_fields<10, 10, 10, 2>(word);
}

/**
 * @brief Packs 4 components into three 10-bit and one 2-bit signed normalized fields
 * @tparam V A vector-like type of 4 `float`
 * @param[in] value The components, clamped to [-1, 1]
 * @return The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29 as
 *         multiples of 1/511, `w` in bits 30-31 as -1, 0 or 1.
 */
template <VectorOfShape<float, 4> V>
constexpr std::uint32_t pack_snorm3x10_1x2(const V& value)
{
    return detail::pack_snorm_fields<std::uint32_t, 10, 10, 10, 2>(value);
}

/**
 * @brief pack_snorm3x10_1x2() from its components: `pack_snorm3x10_1x2(x, y, z, w)` is
 *        `pack_snorm3x10_1x2(Vec4<float>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_snorm3x10_1x2() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z, Arithmetic W>
    requires detail::FloatComponents<X, Y, Z, W>
constexpr std::uint32_t pack_snorm3x10_1x2(const X x, const Y y, const Z z, const W w)
{
    return pack_snorm3x10_1x2(Vec4{static_cast<float>(x), static_cast<float>(y),
                                   static_cast<float>(z), static_cast<float>(w)});
}

/**
 * @brief Unpacks three 10-bit and one 2-bit signed normalized fields
 * @param[in] word The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29,
 *                 `w` in bits 30-31
 * @return The components, `max(field / 511, -1)` and `max(w, -1)`.
 */
constexpr Vec4<float> unpack_snorm3x10_1x2(const std::uint32_t word)
{
    return detail::unpack_snorm_fields<10, 10, 10, 2>(word);
}

/**
 * @brief Packs 4 unsigned integers into three 10-bit and one 2-bit fields
 * @tparam V A vector-like type of 4 `std::uint32_t`
 * @param[in] value The components; the bits above each field are dropped
 * @return The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29, `w` in
 *         bits 30-31.
 */
template <VectorOfShape<std::uint32_t, 4> V>
constexpr std::uint32_t pack_u3x10_1x2(const V& value)
{
    return detail::join_fields<std::uint32_t>(
        std::array<std::uint64_t, 4>{value[0], value[1], value[2], value[3]},
        std::array<std::int32_t, 4>{10, 10, 10, 2});
}

/**
 * @brief pack_u3x10_1x2() from its components: `pack_u3x10_1x2(x, y, z, w)` is
 *        `pack_u3x10_1x2(Vec4<std::uint32_t>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer, converted to `std::uint32_t`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_u3x10_1x2() packs the vector.
 */
template <Integer X, Integer Y, Integer Z, Integer W>
constexpr std::uint32_t pack_u3x10_1x2(const X x, const Y y, const Z z, const W w)
{
    return pack_u3x10_1x2(Vec4{static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
                               static_cast<std::uint32_t>(z), static_cast<std::uint32_t>(w)});
}

/**
 * @brief Unpacks three 10-bit and one 2-bit unsigned fields
 * @param[in] word The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29,
 *                 `w` in bits 30-31
 * @return The fields.
 */
constexpr Vec4<std::uint32_t> unpack_u3x10_1x2(const std::uint32_t word)
{
    const auto fields = detail::split_fields(word, std::array{10, 10, 10, 2});
    return {static_cast<std::uint32_t>(fields[0]), static_cast<std::uint32_t>(fields[1]),
            static_cast<std::uint32_t>(fields[2]), static_cast<std::uint32_t>(fields[3])};
}

/**
 * @brief Packs 4 signed integers into three 10-bit and one 2-bit two's complement fields
 * @tparam V A vector-like type of 4 `std::int32_t`
 * @param[in] value The components, from -512 to 511 and -2 to 1; the bits
 *                  above each field are dropped
 * @return The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29, `w` in
 *         bits 30-31.
 */
template <VectorOfShape<std::int32_t, 4> V>
constexpr std::uint32_t pack_i3x10_1x2(const V& value)
{
    const auto bits = [](const std::int32_t component)
    {
        return std::uint64_t{static_cast<std::uint32_t>(component)};
    };
    return detail::join_fields<std::uint32_t>(
        std::array<std::uint64_t, 4>{bits(value[0]), bits(value[1]), bits(value[2]),
                                     bits(value[3])},
        std::array{10, 10, 10, 2});
}

/**
 * @brief pack_i3x10_1x2() from its components: `pack_i3x10_1x2(x, y, z, w)` is
 *        `pack_i3x10_1x2(Vec4<std::int32_t>{x, y, z, w})`.
 * @tparam X The type of @p x, an integer, converted to `std::int32_t`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @tparam W The type of @p w, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @param[in] w The w component
 * @return The packed value, as pack_i3x10_1x2() packs the vector.
 */
template <Integer X, Integer Y, Integer Z, Integer W>
constexpr std::uint32_t pack_i3x10_1x2(const X x, const Y y, const Z z, const W w)
{
    return pack_i3x10_1x2(Vec4{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y),
                               static_cast<std::int32_t>(z), static_cast<std::int32_t>(w)});
}

/**
 * @brief Unpacks three 10-bit and one 2-bit two's complement fields
 * @param[in] word The word, `x`, `y` and `z` in bits 0-9, 10-19 and 20-29,
 *                 `w` in bits 30-31
 * @return The fields, sign-extended.
 */
constexpr Vec4<std::int32_t> unpack_i3x10_1x2(const std::uint32_t word)
{
    constexpr std::array widths{10, 10, 10, 2};
    const auto fields = detail::split_fields(word, widths);
    Vec4<std::int32_t> result;
    for (const auto [component, field, width] : std::views::zip(result, fields, widths))
        component = static_cast<std::int32_t>(detail::sign_extend(field, width));
    return result;
}

/// @}
/// @name Floating-point layouts
/// @{

/**
 * @brief Packs 3 components into two 11-bit and one 10-bit unsigned floats
 *
 * The floats have a 5-bit exponent like half, no sign, and 6 or 5 mantissa
 * bits: about 2 and 1.5 significant digits. Each component rounds to
 * nearest even; above 65024, 64512 for `z`, it rounds to infinity.
 *
 * @tparam V A vector-like type of 3 `float`
 * @param[in] value The components
 * @return The word, `x` in bits 0-10, `y` in 11-21 and `z` in 22-31:
 *         Vulkan's `B10G11R11_UFLOAT_PACK32` for RGB. Negative numbers
 *         give 0, NaN gives NaN.
 */
template <VectorOfShape<float, 3> V>
constexpr std::uint32_t pack_f2x11_1x10(const V& value)
{
    return detail::to_unsigned_float5<detail::FLOAT11_MANTISSA>(value[0])
         | detail::to_unsigned_float5<detail::FLOAT11_MANTISSA>(value[1]) << 11U
         | detail::to_unsigned_float5<detail::FLOAT10_MANTISSA>(value[2]) << 22U;
}

/**
 * @brief pack_f2x11_1x10() from its components: `pack_f2x11_1x10(x, y, z)` is
 *        `pack_f2x11_1x10(Vec3<float>{x, y, z})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @return The packed value, as pack_f2x11_1x10() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z>
    requires detail::FloatComponents<X, Y, Z>
constexpr std::uint32_t pack_f2x11_1x10(const X x, const Y y, const Z z)
{
    return pack_f2x11_1x10(
        Vec3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
}

/**
 * @brief Unpacks two 11-bit and one 10-bit unsigned floats
 * @param[in] word The word, `x` in bits 0-10, `y` in 11-21 and `z` in 22-31
 * @return The components, exactly: infinity and NaN included.
 */
constexpr Vec3<float> unpack_f2x11_1x10(const std::uint32_t word)
{
    return {detail::decode_float5<detail::FLOAT11_MANTISSA>(word & 0x7FFU),
            detail::decode_float5<detail::FLOAT11_MANTISSA>((word >> 11U) & 0x7FFU),
            detail::decode_float5<detail::FLOAT10_MANTISSA>(word >> 22U)};
}

/**
 * @brief Packs 3 components into 9-bit mantissas sharing a 5-bit exponent
 *
 * Follows the conversion of the Vulkan specification: the components are
 * clamped to [0, 65408], the exponent is chosen for the largest one, and
 * each mantissa is rounded to nearest. The largest component keeps 9
 * significant bits; one far smaller keeps fewer, down to none.
 *
 * @tparam V A vector-like type of 3 `float`
 * @param[in] value The components; NaN counts as 0
 * @return The word, the mantissas of `x`, `y` and `z` in bits 0-8, 9-17 and
 *         18-26 and the exponent in bits 27-31: Vulkan's
 *         `E5B9G9R9_UFLOAT_PACK32` for RGB.
 */
template <VectorOfShape<float, 3> V>
constexpr std::uint32_t pack_f3x9_e1x5(const V& value)
{
    // NaN fails the comparison and counts as 0
    const auto limit = [](const float component)
    {
        return component > 0.F ? (component < detail::SHARED_MAX ? component : detail::SHARED_MAX)
                               : 0.F;
    };
    const float x       = limit(value[0]);
    const float y       = limit(value[1]);
    const float z       = limit(value[2]);
    const float largest = x < y ? (y < z ? z : y) : (x < z ? z : x);

    // floor(log2(largest)) from the float exponent, at least -bias - 1
    const auto floorLog2 =
        static_cast<std::int32_t>(std::bit_cast<std::uint32_t>(largest) >> detail::FLOAT32_MANTISSA)
        - detail::FLOAT32_BIAS;
    std::int32_t exponent =
        (floorLog2 < -detail::FLOAT5_BIAS - 1 ? -detail::FLOAT5_BIAS - 1 : floorLog2) + 1
        + detail::FLOAT5_BIAS;

    // Rounding the largest component up to 2^9 needs the next exponent
    const auto quantize = [&exponent](const float component)
    {
        return static_cast<std::uint32_t>(detail::round_half_up(
            component
            / detail::power_of_two(exponent - detail::FLOAT5_BIAS - detail::SHARED_MANTISSA)));
    };
    if (quantize(largest) == 1U << detail::SHARED_MANTISSA)
        ++exponent;

    return quantize(x) | quantize(y) << 9U | quantize(z) << 18U
         | static_cast<std::uint32_t>(exponent) << 27U;
}

/**
 * @brief pack_f3x9_e1x5() from its components: `pack_f3x9_e1x5(x, y, z)` is
 *        `pack_f3x9_e1x5(Vec3<float>{x, y, z})`.
 * @tparam X The type of @p x, an integer or `float`
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @param[in] x The x component
 * @param[in] y The y component
 * @param[in] z The z component
 * @return The packed value, as pack_f3x9_e1x5() packs the vector.
 */
template <Arithmetic X, Arithmetic Y, Arithmetic Z>
    requires detail::FloatComponents<X, Y, Z>
constexpr std::uint32_t pack_f3x9_e1x5(const X x, const Y y, const Z z)
{
    return pack_f3x9_e1x5(
        Vec3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
}

/**
 * @brief Unpacks 9-bit mantissas sharing a 5-bit exponent
 * @param[in] word The word, the mantissas of `x`, `y` and `z` in bits 0-8,
 *                 9-17 and 18-26 and the exponent in bits 27-31
 * @return The components, exactly.
 */
constexpr Vec3<float> unpack_f3x9_e1x5(const std::uint32_t word)
{
    const float scale = detail::power_of_two(static_cast<std::int32_t>(word >> 27U)
                                             - detail::FLOAT5_BIAS - detail::SHARED_MANTISSA);
    return {static_cast<float>(word & 0x1FFU) * scale,
            static_cast<float>((word >> 9U) & 0x1FFU) * scale,
            static_cast<float>((word >> 18U) & 0x1FFU) * scale};
}
/// @}
} // namespace aest::math
