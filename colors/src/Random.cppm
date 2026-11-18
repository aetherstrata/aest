/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Random.cppm
 * @brief Partition `aest.colors:random`: random colors drawn from a
 *        caller-supplied random bit generator.
 */
export module aest.colors:random;

import std;
import aest.math;
import :color;
import :converter;
import :gamut;
import :oklab;
import :operations;
import :space;

export namespace aest::colors
{
/**
 * @brief A uniform random bit generator whose every output bit is random:
 *        aest::math::RandomBitGenerator, which draws the random colors.
 *
 * Its low bits make each random channel, so the results depend only on the
 * generator's outputs and are the same on every standard library.
 */
using math::RandomBitGenerator;
} // namespace aest::colors

namespace aest::colors
{
/**
 * @brief A random opaque color, uniform over the channels of an encoded RGB
 *        space.
 *
 * Each channel is drawn uniformly from [0, 1), red first. The draws are
 * uniform in the encoding, not to the eye: random_hue() gives colors of an
 * even lightness instead.
 *
 * @tparam Space The bounded RGB space to draw in, SRGB by default
 * @tparam Generator The random bit generator
 * @param[in,out] generator The generator to draw from; it advances by three outputs
 * @return The random color, with alpha 1.
 */
export template <BoundedRGBSpace Space = SRGB, RandomBitGenerator Generator>
constexpr Space random_color(Generator& generator)
{
    // linear_rand() draws the components in order, red first
    const math::Vec3<float> channels =
        math::linear_rand(math::Vec3<float>{0.f}, math::Vec3<float>{1.f}, generator);
    return Space{channels.x(), channels.y(), channels.z()};
}

/**
 * @brief A copy of a color with a random hue, keeping the rest.
 *
 * The color is converted to @p Space, its hue is replaced by one drawn
 * uniformly from [0, 360) and it is converted back. In the default, OKLCH,
 * the perceived lightness and chroma are kept, so every result looks as
 * bright and as vivid as @p color: drawing from one base color gives a
 * palette of even weight. The result may fall outside the gamut and clip
 * when converted back. Gray colors have no hue and stay as they are.
 *
 * @tparam Space The color space the hue is drawn in
 * @tparam Color The color type of the input and the result
 * @tparam Generator The random bit generator
 * @param[in] color The color whose hue to replace
 * @param[in,out] generator The generator to draw from; it advances by one output
 * @param[in] space The working space, e.g. `in<HSL>`; OKLCH when omitted
 * @return The color with a random hue, and the alpha of @p color.
 */
export template <HueSpace Space = OKLCH, ColorType Color, RandomBitGenerator Generator>
    requires ConvertibleTo<Space, Color> && ConvertibleTo<Color, Space>
constexpr Color random_hue(const Color& color,
                           Generator& generator,
                           [[maybe_unused]] In<Space> space = {})
{
    // Degrees in a full turn of the hue circle
    constexpr float fullTurn = 360.f;
    return convert<Color>(
        Hue<Space>::set(convert<Space>(color), math::linear_rand(0.f, fullTurn, generator)));
}
} // namespace aest::colors
