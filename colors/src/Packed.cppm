/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Packed.cppm
 * @brief Partition `aest.colors:packed`: GPU pixel formats, packed and
 *        unpacked with the bit layouts of Vulkan and Direct3D.
 * @see @ref colors_ref_packed "Vulkan specification"
 */
export module aest.colors:packed;

import std;
import aest.math;
import :color;
import :compositing;
import :gamut;

namespace aest::colors
{
/** @brief Largest finite half float. */
constexpr float HALF_MAX = 65504.f;

/** @brief Largest finite value of the 11-bit floats of B10G11R11. */
constexpr float FLOAT11_MAX = 65024.f;

/** @brief Largest finite value of the 10-bit float of B10G11R11. */
constexpr float FLOAT10_MAX = 64512.f;

/**
 * @brief Whether a type is the premultiplied form of a linear RGB space.
 * @tparam T The type to check
 */
template <typename T>
constexpr bool IS_PREMULTIPLIED_RGB = false;

/**
 * @brief The premultiplied form of a linear RGB space.
 * @tparam Space The linear RGB space
 */
template <LinearRGBSpace Space>
constexpr bool IS_PREMULTIPLIED_RGB<Premultiplied<Space>> = true;

/**
 * @brief The red, green, blue and alpha channels of a color, as a vector.
 * @tparam Color The color type
 * @param[in] color The color
 * @return The channels.
 */
template <typename Color>
constexpr math::Vec4<float> channels(const Color& color)
{
    return {color.ch1(), color.ch2(), color.ch3(), color.alpha()};
}
} // namespace aest::colors

export namespace aest::colors
{
/**
 * @brief A color whose channels are red, green and blue: any RGB space, or
 *        the premultiplied form of a linear one.
 * @tparam T The type to check
 */
template <typename T>
concept PackableRGB = RGBSpace<T> || IS_PREMULTIPLIED_RGB<T>;

/**
 * @brief A color whose channels are linear red, green and blue: a linear RGB
 *        space, or its premultiplied form.
 * @tparam T The type to check
 */
template <typename T>
concept PackableLinearRGB = LinearRGBSpace<T> || IS_PREMULTIPLIED_RGB<T>;

/**
 * @brief Converts a float to an IEEE 754 half, rounding to nearest even.
 *
 * Values beyond 65504 round to infinity, infinities stay infinite with
 * their sign, and NaN becomes the quiet NaN `0x7E00` with its sign.
 *
 * @param[in] value The float to convert
 * @return The bits of the half.
 * @see @ref colors_ref_packed "IEEE 754-2019"
 */
constexpr std::uint16_t to_half(const float value)
{
    return math::pack_half(value);
}

/**
 * @brief Converts an IEEE 754 half to a float, exactly.
 * @param[in] half The bits of the half
 * @return The value: subnormals, signed zeros, infinities and NaN included.
 * @see @ref colors_ref_packed "IEEE 754-2019"
 */
constexpr float from_half(const std::uint16_t half)
{
    return math::unpack_half(half);
}

/**
 * @brief Packs a color into RGBA8 unorm bytes, in memory order, as
 *        `R8G8B8A8_UNORM` and `R8G8B8A8_SRGB` store them.
 *
 * Each channel is clamped to [0, 1] and rounded to the nearest of 256
 * levels. The color's own encoding is stored: pack SRGB for an `_SRGB`
 * format, a linear space for `_UNORM` data such as masks.
 *
 * @tparam Color An RGB space, or premultiplied linear RGB
 * @param[in] color The color to pack
 * @return The bytes red, green, blue, alpha.
 */
template <PackableRGB Color>
constexpr std::array<std::uint8_t, 4> pack_rgba8(const Color& color)
{
    const math::Vec4<std::uint8_t> bytes = math::pack_unorm<std::uint8_t>(channels(color));
    return {bytes.x(), bytes.y(), bytes.z(), bytes.w()};
}

/**
 * @brief Unpacks RGBA8 unorm bytes, in memory order, into a color.
 * @tparam Color The color type the bytes are in
 * @param[in] bytes The bytes red, green, blue, alpha
 * @return The color, each channel `byte / 255`.
 */
template <PackableRGB Color>
constexpr Color unpack_rgba8(const std::array<std::uint8_t, 4>& bytes)
{
    const math::Vec4<float> values =
        math::unpack_unorm(math::Vec4<std::uint8_t>{bytes[0], bytes[1], bytes[2], bytes[3]});
    return Color{values.x(), values.y(), values.z(), values.w()};
}

/**
 * @brief Packs a color into `A2B10G10R10_UNORM_PACK32`: red in bits 0-9,
 *        green in 10-19, blue in 20-29 and alpha in 30-31.
 *
 * Each channel is clamped to [0, 1] and rounded to the nearest of 1024
 * levels, alpha to the nearest of 4. As with pack_rgba8(), the color's own
 * encoding is stored.
 *
 * @tparam Color An RGB space, or premultiplied linear RGB
 * @param[in] color The color to pack
 * @return The packed 32-bit word.
 */
template <PackableRGB Color>
constexpr std::uint32_t pack_rgb10a2(const Color& color)
{
    return math::pack_unorm3x10_1x2(channels(color));
}

/**
 * @brief Unpacks an `A2B10G10R10_UNORM_PACK32` word into a color.
 * @tparam Color The color type the word is in
 * @param[in] bits The packed word
 * @return The color, each channel `value / 1023` and alpha `value / 3`.
 */
template <PackableRGB Color>
constexpr Color unpack_rgb10a2(const std::uint32_t bits)
{
    const math::Vec4<float> values = math::unpack_unorm3x10_1x2(bits);
    return Color{values.x(), values.y(), values.z(), values.w()};
}

/**
 * @brief Packs a linear color into RGBA16F halves, in memory order, as
 *        `R16G16B16A16_SFLOAT` stores them.
 *
 * Channels are clamped to 65504, the largest finite half, so the result is
 * never infinite, then rounded to nearest even.
 *
 * @tparam Color A linear RGB space, or its premultiplied form
 * @param[in] color The color to pack
 * @return The halves red, green, blue, alpha.
 * @see @ref colors_ref_packed "IEEE 754-2019"
 */
template <PackableLinearRGB Color>
constexpr std::array<std::uint16_t, 4> pack_rgba16f(const Color& color)
{
    const math::Vec4<std::uint16_t> halves =
        math::pack_half(math::clamp(channels(color), 0.f, HALF_MAX));
    return {halves.x(), halves.y(), halves.z(), halves.w()};
}

/**
 * @brief Unpacks RGBA16F halves, in memory order, into a linear color.
 * @tparam Color The color type the halves are in
 * @param[in] halves The halves red, green, blue, alpha
 * @return The color.
 * @see @ref colors_ref_packed "IEEE 754-2019"
 */
template <PackableLinearRGB Color>
constexpr Color unpack_rgba16f(const std::array<std::uint16_t, 4>& halves)
{
    const math::Vec4<float> values =
        math::unpack_half(math::Vec4<std::uint16_t>{halves[0], halves[1], halves[2], halves[3]});
    return Color{values.x(), values.y(), values.z(), values.w()};
}

/**
 * @brief Packs a linear color into `B10G11R11_UFLOAT_PACK32`: red in bits
 *        0-10 and green in 11-21 as 11-bit floats, blue in 22-31 as a 10-bit
 *        float, alpha dropped.
 *
 * The floats are unsigned with a 5-bit exponent, like half without the sign
 * and with 6 or 5 mantissa bits: about 2 and 1.5 significant digits. Each
 * channel is clamped to the largest finite value, 65024 for red and green,
 * 64512 for blue, and rounded to nearest even.
 *
 * @tparam Color A linear RGB space, or its premultiplied form
 * @param[in] color The color to pack
 * @return The packed 32-bit word.
 * @see @ref colors_ref_packed "Khronos Data Format Specification"
 */
template <PackableLinearRGB Color>
constexpr std::uint32_t pack_r11g11b10f(const Color& color)
{
    return math::pack_f2x11_1x10(
        math::clamp(math::Vec3<float>{color.ch1(), color.ch2(), color.ch3()}, 0.f,
                    math::Vec3<float>{FLOAT11_MAX, FLOAT11_MAX, FLOAT10_MAX}));
}

/**
 * @brief Unpacks a `B10G11R11_UFLOAT_PACK32` word into a linear color.
 * @tparam Color The color type the word is in
 * @param[in] bits The packed word
 * @return The color, opaque.
 * @see @ref colors_ref_packed "Khronos Data Format Specification"
 */
template <PackableLinearRGB Color>
constexpr Color unpack_r11g11b10f(const std::uint32_t bits)
{
    const math::Vec3<float> values = math::unpack_f2x11_1x10(bits);
    return Color{values.x(), values.y(), values.z(), 1.0f};
}

/**
 * @brief Packs a linear color into `E5B9G9R9_UFLOAT_PACK32`: 9-bit mantissas
 *        of red, green and blue in bits 0-8, 9-17 and 18-26, sharing the
 *        5-bit exponent in bits 27-31; alpha dropped.
 *
 * Follows the conversion of the Vulkan specification: channels are clamped
 * to [0, 65408], the exponent is chosen for the largest channel, and each
 * mantissa is rounded to nearest. The largest channel keeps 9 significant
 * bits; a channel far dimmer than it keeps fewer, down to none.
 *
 * @tparam Color A linear RGB space, or its premultiplied form
 * @param[in] color The color to pack
 * @return The packed 32-bit word.
 * @see @ref colors_ref_packed "Khronos Data Format Specification"
 */
template <PackableLinearRGB Color>
constexpr std::uint32_t pack_rgb9e5(const Color& color)
{
    return math::pack_f3x9_e1x5(math::Vec3<float>{color.ch1(), color.ch2(), color.ch3()});
}

/**
 * @brief Unpacks an `E5B9G9R9_UFLOAT_PACK32` word into a linear color.
 * @tparam Color The color type the word is in
 * @param[in] bits The packed word
 * @return The color, opaque.
 * @see @ref colors_ref_packed "Khronos Data Format Specification"
 */
template <PackableLinearRGB Color>
constexpr Color unpack_rgb9e5(const std::uint32_t bits)
{
    const math::Vec3<float> values = math::unpack_f3x9_e1x5(bits);
    return Color{values.x(), values.y(), values.z(), 1.0f};
}

/**
 * @brief Packs a linear color into RGBM bytes, for an `R8G8B8A8_UNORM`
 *        texture: red, green and blue over a multiplier, and the multiplier
 *        in alpha.
 *
 * Holds linear values up to @p range in 8 bits per channel, the brightest
 * channel near full precision. The multiplier is the brightest channel over
 * @p range, rounded up to a byte so that the others stay in [0, 1]; values
 * above @p range clip. Alpha is dropped. Filtering and blending the bytes
 * mix the multipliers too, so the results drift where texels differ much:
 * prefer pack_r11g11b10f() or pack_rgb9e5() where float formats exist.
 *
 * @tparam Color A linear RGB space, or its premultiplied form
 * @param[in] color The color to pack
 * @param[in] range The largest value the encoding holds, 6 by default as in
 *                  GLM and Karis's original
 * @return The bytes red, green and blue over the multiplier, and the
 *         multiplier.
 * @see @ref colors_ref_packed "RGBM color encoding"
 */
template <PackableLinearRGB Color>
constexpr std::array<std::uint8_t, 4> pack_rgbm(const Color& color, const float range = 6.f)
{
    const math::Vec3<float> scaled =
        math::max(math::Vec3<float>{color.ch1(), color.ch2(), color.ch3()}, 0.f) / range;

    // The multiplier, at least one level so that black divides, rounded up
    // to a whole level of the byte
    const float largest            = std::max({scaled.x(), scaled.y(), scaled.z(), 1.f / 255});
    const float levels             = std::min(largest, 1.f) * 255;
    const auto whole               = static_cast<std::uint32_t>(levels);
    const std::uint32_t multiplier = static_cast<float>(whole) < levels ? whole + 1 : whole;

    const math::Vec3<std::uint8_t> bytes =
        math::pack_unorm<std::uint8_t>(scaled * (255.f / static_cast<float>(multiplier)));
    return {bytes.x(), bytes.y(), bytes.z(), static_cast<std::uint8_t>(multiplier)};
}

/**
 * @brief Unpacks RGBM bytes into a linear color.
 * @tparam Color The color type the bytes are in
 * @param[in] bytes The bytes red, green and blue over the multiplier, and
 *                  the multiplier
 * @param[in] range The range the bytes were packed with, 6 by default
 * @return The color, `rgb * multiplier * range`, opaque.
 * @see @ref colors_ref_packed "RGBM color encoding"
 */
template <PackableLinearRGB Color>
constexpr Color unpack_rgbm(const std::array<std::uint8_t, 4>& bytes, const float range = 6.f)
{
    const math::Vec4<float> values =
        math::unpack_unorm(math::Vec4<std::uint8_t>{bytes[0], bytes[1], bytes[2], bytes[3]});
    const float scale = values.w() * range;
    return Color{values.x() * scale, values.y() * scale, values.z() * scale, 1.0f};
}
} // namespace aest::colors
