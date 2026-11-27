/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file colors.test.cpp
 * @brief Unit tests for `aest.colors`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.colors;

namespace aest::colors::tests
{
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("from_hex unpacks channels", "[colors]")
{
    STATIC_REQUIRE(from_hex(0x12'34'56) == from_rgba(0x12, 0x34, 0x56));
    STATIC_REQUIRE(from_argb(0xFF'00'00'00) == SRGB{});
}

TEST_CASE("hex_string formats as #RRGGBB", "[colors]")
{
    CHECK(hex_string(SRGB{}) == "#000000");
    CHECK(hex_string(from_rgba(0xAB, 0x0C, 0xFF)) == "#AB0CFF");
}

TEST_CASE("std::format prints the color space and channels", "[colors]")
{
    CHECK(std::format("{}", SRGB{1.F, 0.F, 0.5F, 0.25F}) == "SRGB(1, 0, 0.5, 0.25)");
    CHECK(std::format("{}", HSL{-90.F, 1.F, 0.5F}) == "HSL(270, 1, 0.5, 1)");

    // Each channel in the shortest form that reads back the same float
    CHECK(std::format("{}", XYZ{0.1F, 1.F / 3, 1e-7F}) == "XYZ(0.1, 0.33333334, 1e-07, 1)");
}

TEST_CASE("std::format applies the spec to each channel", "[colors]")
{
    const SRGB color{1.F, 0.F, 0.5F, 0.75F};
    CHECK(std::format("{:.1f}", color) == "SRGB(1.0, 0.0, 0.5, 0.8)");
    CHECK(std::format("{:5.2f}", color) == "SRGB( 1.00,  0.00,  0.50,  0.75)");
}

TEST_CASE("operator<< writes each channel as the stream writes a float", "[colors]")
{
    std::ostringstream stream;
    stream << SRGB{1.F, 0.F, 0.5F, 0.25F} << ' ' << XYZ{0.1F, 1.F / 3, 1e-7F};
    CHECK(stream.str() == "SRGB(1, 0, 0.5, 0.25) XYZ(0.1, 0.333333, 1e-07, 1)");

    // The number format of the stream applies to every channel
    std::ostringstream fixed;
    fixed << std::fixed << std::setprecision(2) << std::showpos << HSL{-90.F, 1.F, 0.5F};
    CHECK(fixed.str() == "HSL(+270.00, +1.00, +0.50, +1.00)");
    std::ostringstream scientific;
    scientific << std::scientific << std::uppercase << std::setprecision(1) << XYZ{1500.F, 0, 0};
    CHECK(scientific.str() == "XYZ(1.5E+03, 0.0E+00, 0.0E+00, 1.0E+00)");

    // The width, fill and alignment pad the whole color, once
    std::ostringstream padded;
    padded << std::setw(24) << std::left << std::setfill('.') << SRGB{} << '|' << SRGB{};
    CHECK(padded.str() == "SRGB(0, 0, 0, 1)........|SRGB(0, 0, 0, 1)");

    // The settings stay on the stream for what comes next
    CHECK(fixed.precision() == 2);
    fixed << ' ' << 0.5F;
    CHECK(fixed.str() == "HSL(+270.00, +1.00, +0.50, +1.00) +0.50");
}

TEST_CASE("std::format rejects specs that are invalid for a float", "[colors]")
{
    const SRGB color;
    CHECK_THROWS_AS(std::vformat("{:s}", std::make_format_args(color)), std::format_error);
}

TEST_CASE("hex_string round-trips from_hex", "[colors]")
{
    CHECK(hex_string(from_hex(0xC0'FF'EE)) == "#C0FFEE");
}

TEST_CASE("Byte conversions round to the nearest value", "[colors]")
{
    const SRGB color{0.5F, 0.2F, 0.999F, 0.6F};
    CHECK(hex_string(color) == "#8033FF");
    CHECK(to_rgba(color) == 0x80'33'FF'99);
    CHECK(to_argb(color) == 0x99'80'33'FF);
    CHECK(hex_string(color) == std::format("#{:06X}", to_rgba(color) >> 8));
}

TEST_CASE("Hue is wrapped to [0, 360)", "[colors]")
{
    STATIC_REQUIRE(HSL{-120.F, 1.F, 0.5F}.hue() == 240.F);
    CHECK(HSL{720.F, 1.F, 0.5F}.hue() == 0.F);
    CHECK(HSV{370.F, 1.F, 1.F}.hue() == 10.F);
    CHECK(HSV{-360.F, 1.F, 1.F}.hue() == 0.F);
    CHECK(HSV{-1e-6F, 1.F, 1.F}.hue() < 360.F);
    STATIC_REQUIRE(HSV{-1e-6F, 1.F, 1.F}.hue() < 360.F);
    STATIC_REQUIRE(HSV{370.F, 1.F, 1.F}.hue() == 10.F);
}

TEST_CASE("Negative hues convert like their wrapped equivalent", "[colors]")
{
    const auto fromHsl = convert<SRGB>(HSL{-120.F, 1.F, 0.5F});
    CHECK_THAT(fromHsl.red(), WithinAbs(0., 1e-6));
    CHECK_THAT(fromHsl.green(), WithinAbs(0., 1e-6));
    CHECK_THAT(fromHsl.blue(), WithinAbs(1., 1e-6));

    const auto fromHsv = convert<SRGB>(HSV{-60.F, 1.F, 1.F});
    CHECK(fromHsv == convert<SRGB>(HSV{300.F, 1.F, 1.F}));
}

TEST_CASE("SRGB with more blue than green converts to a positive hue", "[colors]")
{
    const SRGB rose{1.F, 0.F, 0.5F};
    CHECK_THAT(convert<HSL>(rose).hue(), WithinAbs(330., 1e-4));
    CHECK_THAT(convert<HSV>(rose).hue(), WithinAbs(330., 1e-4));
}

TEST_CASE("SRGB converts to LinSRGB with the sRGB transfer function", "[colors]")
{
    const auto linear = convert<LinSRGB>(SRGB{0.5F, 0.02F, 1.F, 0.25F});
    CHECK_THAT(linear.red(), WithinAbs(0.214041, 1e-06));   // ((0.5 + 0.055) / 1.055)^2.4
    CHECK_THAT(linear.green(), WithinAbs(0.001548, 1e-06)); // 0.02 / 12.92
    CHECK(linear.blue() == 1.F);
    CHECK(linear.alpha() == 0.25F);
}

TEST_CASE("LinSRGB converts to SRGB with the sRGB transfer function", "[colors]")
{
    const auto srgb = convert<SRGB>(LinSRGB{0.5F, 0.002F, 0.F, 0.75F});
    CHECK_THAT(srgb.red(), WithinAbs(0.735357, 1e-06));  // 1.055 * 0.5^(1 / 2.4) - 0.055
    CHECK_THAT(srgb.green(), WithinAbs(0.02584, 1e-06)); // 0.002 * 12.92
    CHECK(srgb.blue() == 0.F);
    CHECK(srgb.alpha() == 0.75F);
}

TEST_CASE("SRGB round-trips through LinSRGB", "[colors]")
{
    for (std::int32_t value = 0; value <= 255; ++value)
    {
        const auto byte  = static_cast<std::uint8_t>(value);
        const SRGB color = from_rgba(byte, byte, byte);
        const SRGB back  = convert<SRGB>(convert<LinSRGB>(color));
        CHECK_THAT(back.red(), WithinAbs(color.red(), 1e-06));
    }
}

namespace
{
/** @brief Checks the channels of @p color against the expected RGB values. */
void check_rgb(const SRGB& color, const double red, const double green, const double blue)
{
    CHECK_THAT(color.red(), WithinAbs(red, 1e-6));
    CHECK_THAT(color.green(), WithinAbs(green, 1e-6));
    CHECK_THAT(color.blue(), WithinAbs(blue, 1e-6));
}

/** @brief The six fully saturated hues, at 60 degree steps, as {hue, r, g, b}. */
constexpr float SECTORS[6][4] = {
    {0.F, 1.F, 0.F, 0.F},   {60.F, 1.F, 1.F, 0.F},  {120.F, 0.F, 1.F, 0.F},
    {180.F, 0.F, 1.F, 1.F}, {240.F, 0.F, 0.F, 1.F}, {300.F, 1.F, 0.F, 1.F},
};
} // namespace

TEST_CASE("HSL converts to SRGB", "[colors][conversions]")
{

    for (const auto& [hue, r, g, b] : SECTORS)
    {
        CAPTURE(hue);
        check_rgb(convert<SRGB>(HSL{hue, 1.F, 0.5F}), r, g, b);
    }
    check_rgb(convert<SRGB>(HSL{330.F, 1.F, 0.5F}), 1., 0., 0.5);
    check_rgb(convert<SRGB>(HSL{210.F, 0.5F, 0.5F}), 0.25, 0.5, 0.75);
    check_rgb(convert<SRGB>(HSL{123.F, 0.F, 0.3F}), 0.3, 0.3, 0.3);
    check_rgb(convert<SRGB>(HSL{0.F, 1.F, 1.F}), 1., 1., 1.);
    check_rgb(convert<SRGB>(HSL{0.F, 1.F, 0.F}), 0., 0., 0.);
    CHECK(convert<SRGB>(HSL{0.F, 1.F, 0.5F, 0.25F}).alpha() == 0.25F);
}

TEST_CASE("HSV converts to SRGB", "[colors][conversions]")
{

    for (const auto& [hue, r, g, b] : SECTORS)
    {
        CAPTURE(hue);
        check_rgb(convert<SRGB>(HSV{hue, 1.F, 1.F}), r, g, b);
    }
    check_rgb(convert<SRGB>(HSV{330.F, 1.F, 1.F}), 1., 0., 0.5);
    check_rgb(convert<SRGB>(HSV{210.F, 2.F / 3.F, 0.75F}), 0.25, 0.5, 0.75);
    check_rgb(convert<SRGB>(HSV{123.F, 0.F, 0.3F}), 0.3, 0.3, 0.3);
    check_rgb(convert<SRGB>(HSV{0.F, 1.F, 0.F}), 0., 0., 0.);
    CHECK(convert<SRGB>(HSV{0.F, 1.F, 1.F, 0.25F}).alpha() == 0.25F);
}

TEST_CASE("SRGB converts to HSL", "[colors][conversions]")
{

    for (const auto& [hue, r, g, b] : SECTORS)
    {
        CAPTURE(hue);
        const HSL hsl = convert<HSL>(SRGB{r, g, b});
        CHECK_THAT(hsl.hue(), WithinAbs(hue, 1e-4));
        CHECK_THAT(hsl.saturation(), WithinAbs(1., 1e-6));
        CHECK_THAT(hsl.lightness(), WithinAbs(0.5, 1e-6));
    }

    const HSL blueish = convert<HSL>(SRGB{0.25F, 0.5F, 0.75F, 0.25F});
    CHECK_THAT(blueish.hue(), WithinAbs(210., 1e-4));
    CHECK_THAT(blueish.saturation(), WithinAbs(0.5, 1e-6));
    CHECK_THAT(blueish.lightness(), WithinAbs(0.5, 1e-6));
    CHECK(blueish.alpha() == 0.25F);

    // Grays have no hue and no saturation
    for (const float value : {0.F, 0.3F, 1.F})
    {
        CAPTURE(value);
        const HSL gray = convert<HSL>(SRGB{value, value, value});
        CHECK(gray.hue() == 0.F);
        CHECK(gray.saturation() == 0.F);
        CHECK_THAT(gray.lightness(), WithinAbs(value, 1e-6));
    }
}

TEST_CASE("SRGB converts to HSV", "[colors][conversions]")
{

    for (const auto& [hue, r, g, b] : SECTORS)
    {
        CAPTURE(hue);
        const HSV hsv = convert<HSV>(SRGB{r, g, b});
        CHECK_THAT(hsv.hue(), WithinAbs(hue, 1e-4));
        CHECK_THAT(hsv.saturation(), WithinAbs(1., 1e-6));
        CHECK_THAT(hsv.brightness(), WithinAbs(1., 1e-6));
    }

    const HSV blueish = convert<HSV>(SRGB{0.25F, 0.5F, 0.75F, 0.25F});
    CHECK_THAT(blueish.hue(), WithinAbs(210., 1e-4));
    CHECK_THAT(blueish.saturation(), WithinAbs(2. / 3., 1e-6));
    CHECK_THAT(blueish.brightness(), WithinAbs(0.75, 1e-6));
    CHECK(blueish.alpha() == 0.25F);

    // Grays have no hue and no saturation
    for (const float value : {0.F, 0.3F, 1.F})
    {
        CAPTURE(value);
        const HSV gray = convert<HSV>(SRGB{value, value, value});
        CHECK(gray.hue() == 0.F);
        CHECK(gray.saturation() == 0.F);
        CHECK_THAT(gray.brightness(), WithinAbs(value, 1e-6));
    }
}

TEST_CASE("SRGB round-trips through HSL and HSV", "[colors][conversions]")
{

    for (std::int32_t r = 0; r <= 8; ++r)
        for (std::int32_t g = 0; g <= 8; ++g)
            for (std::int32_t b = 0; b <= 8; ++b)
            {
                const SRGB color{r / 8.F, g / 8.F, b / 8.F};
                CAPTURE(color.red(), color.green(), color.blue());

                const SRGB viaHsl = convert<SRGB>(convert<HSL>(color));
                CHECK_THAT(viaHsl.red(), WithinAbs(color.red(), 1e-06));
                CHECK_THAT(viaHsl.green(), WithinAbs(color.green(), 1e-06));
                CHECK_THAT(viaHsl.blue(), WithinAbs(color.blue(), 2e-06));

                const SRGB viaHsv = convert<SRGB>(convert<HSV>(color));
                CHECK_THAT(viaHsv.red(), WithinAbs(color.red(), 1e-06));
                CHECK_THAT(viaHsv.green(), WithinAbs(color.green(), 1e-06));
                CHECK_THAT(viaHsv.blue(), WithinAbs(color.blue(), 2e-06));
            }
}

TEST_CASE("Converting to the same type returns the color unchanged", "[colors][conversions]")
{

    STATIC_REQUIRE(std::is_same_v<decltype(convert<SRGB>(SRGB{})), SRGB>);
    STATIC_REQUIRE(convert<SRGB>(SRGB{0.1F, 0.2F, 0.3F, 0.4F}) == SRGB{0.1F, 0.2F, 0.3F, 0.4F});
    STATIC_REQUIRE(convert<LinSRGB>(LinSRGB{0.1F, 0.2F, 0.3F, 0.4F})
                   == LinSRGB{0.1F, 0.2F, 0.3F, 0.4F});
    STATIC_REQUIRE(convert<HSL>(HSL{210.F, 0.5F, 0.25F, 0.4F}) == HSL{210.F, 0.5F, 0.25F, 0.4F});
    STATIC_REQUIRE(convert<HSV>(HSV{210.F, 0.5F, 0.25F, 0.4F}) == HSV{210.F, 0.5F, 0.25F, 0.4F});
}

TEST_CASE("HSL converts to HSV", "[colors][conversions]")
{

    const HSV blueish = convert<HSV>(HSL{210.F, 0.5F, 0.5F, 0.25F});
    CHECK(blueish.hue() == 210.F);
    CHECK_THAT(blueish.saturation(), WithinAbs(2. / 3., 1e-6));
    CHECK_THAT(blueish.brightness(), WithinAbs(0.75, 1e-6));
    CHECK(blueish.alpha() == 0.25F);

    const HSV red = convert<HSV>(HSL{0.F, 1.F, 0.5F});
    CHECK(red.saturation() == 1.F);
    CHECK(red.brightness() == 1.F);

    const HSV white = convert<HSV>(HSL{0.F, 1.F, 1.F});
    CHECK(white.saturation() == 0.F);
    CHECK(white.brightness() == 1.F);

    const HSV black = convert<HSV>(HSL{0.F, 1.F, 0.F});
    CHECK(black.saturation() == 0.F);
    CHECK(black.brightness() == 0.F);
}

TEST_CASE("HSV converts to HSL", "[colors][conversions]")
{

    const HSL blueish = convert<HSL>(HSV{210.F, 2.F / 3.F, 0.75F, 0.25F});
    CHECK(blueish.hue() == 210.F);
    CHECK_THAT(blueish.saturation(), WithinAbs(0.5, 1e-6));
    CHECK_THAT(blueish.lightness(), WithinAbs(0.5, 1e-6));
    CHECK(blueish.alpha() == 0.25F);

    const HSL red = convert<HSL>(HSV{0.F, 1.F, 1.F});
    CHECK(red.saturation() == 1.F);
    CHECK(red.lightness() == 0.5F);

    const HSL white = convert<HSL>(HSV{0.F, 0.F, 1.F});
    CHECK(white.saturation() == 0.F);
    CHECK(white.lightness() == 1.F);

    const HSL black = convert<HSL>(HSV{0.F, 1.F, 0.F});
    CHECK(black.saturation() == 0.F);
    CHECK(black.lightness() == 0.F);
}

TEST_CASE("HSL and HSV convert like going through SRGB", "[colors][conversions]")
{

    for (std::int32_t r = 0; r <= 8; ++r)
        for (std::int32_t g = 0; g <= 8; ++g)
            for (std::int32_t b = 0; b <= 8; ++b)
            {
                const SRGB color{r / 8.F, g / 8.F, b / 8.F};
                CAPTURE(color.red(), color.green(), color.blue());

                const HSL hsl = convert<HSL>(color);
                const HSV hsv = convert<HSV>(color);

                const HSV toHsv = convert<HSV>(hsl);
                CHECK_THAT(toHsv.hue(), WithinAbs(hsv.hue(), 1e-4));
                CHECK_THAT(toHsv.saturation(), WithinAbs(hsv.saturation(), 1e-06));
                CHECK_THAT(toHsv.brightness(), WithinAbs(hsv.brightness(), 1e-06));

                const HSL toHsl = convert<HSL>(hsv);
                CHECK_THAT(toHsl.hue(), WithinAbs(hsl.hue(), 1e-4));
                CHECK_THAT(toHsl.saturation(), WithinAbs(hsl.saturation(), 1e-06));
                CHECK_THAT(toHsl.lightness(), WithinAbs(hsl.lightness(), 1e-06));
            }
}

TEST_CASE("Hue-based conversions are constant expressions", "[colors][conversions]")
{

    STATIC_REQUIRE(convert<SRGB>(HSL{210.F, 0.5F, 0.5F}) == SRGB{0.25F, 0.5F, 0.75F});
    STATIC_REQUIRE(convert<SRGB>(HSV{210.F, 0.5F, 0.75F}) == SRGB{0.375F, 0.5625F, 0.75F});
    STATIC_REQUIRE(convert<HSL>(SRGB{0.25F, 0.5F, 0.75F}) == HSL{210.F, 0.5F, 0.5F});
    STATIC_REQUIRE(convert<HSV>(SRGB{1.F, 0.F, 0.5F}) == HSV{330.F, 1.F, 1.F});
    STATIC_REQUIRE(convert<HSV>(HSL{210.F, 0.5F, 0.5F}).hue() == 210.F);
    STATIC_REQUIRE(convert<HSL>(HSV{210.F, 0.5F, 0.75F}).hue() == 210.F);
}

TEST_CASE("Conversions chain through the conversion tree", "[colors][conversions]")
{

    const HSL hsl{210.F, 0.5F, 0.5F, 0.25F};
    const LinSRGB linear = convert<LinSRGB>(hsl);
    CHECK(linear == convert<LinSRGB>(convert<SRGB>(hsl)));
    CHECK(linear.alpha() == 0.25F);

    const HSV hsv = convert<HSV>(linear);
    CHECK(hsv == convert<HSV>(convert<SRGB>(linear)));
    CHECK_THAT(hsv.hue(), WithinAbs(210., 1e-5));
}

namespace
{
/**
 * @brief A color space of one channel outside the conversion tree, with no
 *        converters and no aest::colors::ColorBase.
 */
struct Gray
{
    static constexpr std::string_view TYPE = "Gray"; ///< Color space name.
    static constexpr std::size_t CHANNELS  = 1;      ///< The gray level only.

    /**
     * @brief Construct a gray from its level and alpha.
     * @param[in] value Gray level
     * @param[in] alphaValue Alpha channel value
     */
    constexpr Gray(const float value, const float alphaValue = 1.F)
        : _value(value)
        , _alpha(alphaValue)
    {}

    /**
     * @brief Construct a gray from its channels and alpha.
     * @param[in] channels The gray level
     * @param[in] alphaValue Alpha channel value
     */
    explicit constexpr Gray(const std::array<float, 1> channels, const float alphaValue = 1.F)
        : Gray(std::get<0>(channels), alphaValue)
    {}

    /** @brief Alpha channel. @return The alpha value. */
    [[nodiscard]] constexpr float alpha() const { return _alpha; }

    /**
     * @brief A channel by index.
     * @tparam I The channel index, 0
     * @return The gray level.
     */
    template <std::size_t I>
        requires(I == 0)
    [[nodiscard]] constexpr float ch() const
    {
        return _value;
    }

    /** @brief The channels in order. @return The gray level. */
    [[nodiscard]] constexpr std::array<float, 1> channels() const { return {_value}; }

    /**
     * @brief Compare two grays channel by channel.
     * @param[in] lhs First gray
     * @param[in] rhs Second gray
     * @return Whether the level and alpha are equal.
     */
    friend constexpr bool operator==(const Gray& lhs, const Gray& rhs) = default;

    float _value; ///< Gray level
    float _alpha; ///< Alpha channel value
};
} // namespace

TEST_CASE("ConvertibleTo follows converters and the conversion tree", "[colors][conversions]")
{

    STATIC_REQUIRE(ColorType<Gray>);
    STATIC_REQUIRE(ConvertibleTo<HSV, HSL>);
    STATIC_REQUIRE(ConvertibleTo<LinSRGB, HSL>);
    STATIC_REQUIRE(ConvertibleTo<HSV, LinSRGB>);
    STATIC_REQUIRE(ConvertibleTo<Gray, Gray>);
    STATIC_REQUIRE_FALSE(ConvertibleTo<SRGB, Gray>);
    STATIC_REQUIRE_FALSE(ConvertibleTo<Gray, HSL>);
}

namespace
{
/**
 * @brief Check that a color copies through channels() and alpha().
 * @tparam Space The color space
 * @param[in] color The color to copy
 */
template <ColorType Space>
void check_round_trip(const Space& color)
{
    CHECK(Space{color.channels(), color.alpha()} == color);
}
} // namespace

TEST_CASE("colors build from an array of their channels", "[colors]")
{
    // Every space copies through channels() and alpha()
    check_round_trip(SRGB{1.F, 0.5F, 0.25F, 0.75F});
    check_round_trip(LinSRGB{2.F, 0.5F, 0.F});
    check_round_trip(DisplayP3{0.F, 1.F, 0.5F});
    check_round_trip(HSL{120.F, 0.5F, 0.25F});
    check_round_trip(HSV{240.F, 1.F, 0.5F, 0.5F});
    check_round_trip(OKLab{0.5F, 0.1F, -0.1F});
    check_round_trip(OKLCH{0.5F, 0.1F, 300.F});
    check_round_trip(CIELab{50.F, 20.F, -30.F});
    check_round_trip(CIELCH{50.F, 30.F, 90.F});
    check_round_trip(XYZ{0.5F, 1.F, 0.25F});
    check_round_trip(Premultiplied<LinSRGB>{0.25F, 0.5F, 0.F, 0.5F});
    check_round_trip(Gray{0.5F, 0.25F});

    // Braced lists build the array, and the space's rules apply to it
    STATIC_REQUIRE(HSL{{-90, 2, 0.5F}, 0.5F} == HSL{270.F, 1.F, 0.5F, 0.5F});
    STATIC_REQUIRE(SRGB{{1, 0, 0}} == SRGB{1.F, 0.F, 0.F});
    STATIC_REQUIRE(OKLCH{{0.5F, -1, 0}}.chroma() == 0.F);
    STATIC_REQUIRE(Premultiplied<LinSRGB>{{0.25F, 0.5F, 0}, 0.5F}
                   == Premultiplied<LinSRGB>{0.25F, 0.5F, 0.F, 0.5F});

    // A whole array, as the generic operations build one
    constexpr std::array<float, 3> channels{0.F, 0.5F, 1.F};
    STATIC_REQUIRE(SRGB{channels}.blue() == 1.F);
    STATIC_REQUIRE(SRGB{channels, 0.25F}.opacity(1.F) == SRGB{channels});
}

TEST_CASE("std::format prints as many channels as the space has", "[colors]")
{
    CHECK(std::format("{}", Gray{0.5F, 0.25F}) == "Gray(0.5, 0.25)");
    CHECK(std::format("{:.1f}", Gray{1.F}) == "Gray(1.0, 1.0)");
}

TEST_CASE("HSL and HSV clamp saturation, lightness and value", "[colors]")
{
    STATIC_REQUIRE(HSL{0.F, 2.F, -1.F} == HSL{0.F, 1.F, 0.F});
    STATIC_REQUIRE(HSV{0.F, -1.F, 2.F} == HSV{0.F, 0.F, 1.F});
    STATIC_REQUIRE(HSL{} == HSL{0.F, 0.F, 0.F, 1.F});
    STATIC_REQUIRE(HSV{} == HSV{0.F, 0.F, 0.F, 1.F});
}

TEST_CASE("opacity replaces alpha and keeps the channels", "[colors]")
{
    constexpr SRGB color{0.25F, 0.5F, 0.75F};
    STATIC_REQUIRE(color.opacity(0.4F) == SRGB{0.25F, 0.5F, 0.75F, 0.4F});
    STATIC_REQUIRE(color.opacity(2.F).alpha() == 1.F);
    STATIC_REQUIRE(color.opacity(-1.F).alpha() == 0.F);

    // The result has the same type, so non-RGB channels such as hue survive
    constexpr HSL hsl{300.F, 0.5F, 0.25F};
    STATIC_REQUIRE(hsl.opacity(0.5F) == HSL{300.F, 0.5F, 0.25F, 0.5F});
}

namespace
{
template <typename T>
concept Addable = requires(T color) { color + color; };
} // namespace

TEST_CASE("Only LinSRGB has arithmetic operators", "[colors]")
{
    STATIC_REQUIRE(Addable<LinSRGB>);
    STATIC_REQUIRE_FALSE(Addable<SRGB>);
    STATIC_REQUIRE_FALSE(Addable<HSL>);
    STATIC_REQUIRE_FALSE(Addable<HSV>);
}

TEST_CASE("LinSRGB arithmetic is channel-wise and clamped at 0", "[colors]")
{
    constexpr LinSRGB a{0.5F, 0.25F, 0.75F, 1.F};
    constexpr LinSRGB b{0.25F, 0.25F, 0.5F, 0.5F};

    STATIC_REQUIRE(a - b == LinSRGB{0.25F, 0.F, 0.25F, 0.5F});
    STATIC_REQUIRE(b - a == LinSRGB{0.F, 0.F, 0.F, 0.F});
    STATIC_REQUIRE(a + b == LinSRGB{0.75F, 0.5F, 1.25F, 1.F});
    STATIC_REQUIRE((a + b).blue() == 1.25F);
    STATIC_REQUIRE(a * b == LinSRGB{0.125F, 0.0625F, 0.375F, 0.5F});

    LinSRGB c = a;
    c -= b;
    CHECK(c == a - b);
    c += b;
    CHECK(c == a);
    c *= b;
    CHECK(c == a * b);
}

TEST_CASE("LinSRGB holds HDR values", "[colors]")
{
    constexpr LinSRGB bright{4.F, 1.5F, -0.5F, 2.F};
    STATIC_REQUIRE(bright.red() == 4.F);
    STATIC_REQUIRE(bright.green() == 1.5F);
    STATIC_REQUIRE(bright.blue() == 0.F);
    STATIC_REQUIRE(bright.alpha() == 1.F);

    constexpr LinSRGB sum = LinSRGB{0.75F, 0.75F, 0.75F} + LinSRGB{0.75F, 0.75F, 0.75F};
    STATIC_REQUIRE(sum == LinSRGB{1.5F, 1.5F, 1.5F, 1.F});
}

TEST_CASE("HDR LinSRGB values clip to 1 in SRGB", "[colors]")
{
    const SRGB srgb = convert<SRGB>(LinSRGB{4.F, 1.F, 0.5F, 0.5F});
    CHECK(srgb.red() == 1.F);
    CHECK(srgb.green() == 1.F);
    CHECK_THAT(srgb.blue(), WithinAbs(0.735357, 1e-06));
    CHECK(srgb.alpha() == 0.5F);
}

TEST_CASE("mix keeps HDR values in LinSRGB", "[colors][operations]")
{
    constexpr LinSRGB dim{2.F, 0.5F, 0.F};
    constexpr LinSRGB bright{4.F, 1.5F, 8.F};
    STATIC_REQUIRE(mix(dim, bright, 0.5F) == LinSRGB{3.F, 1.F, 4.F});
}

namespace
{
template <typename T>
concept ScalableByFloat = requires(T color, float scalar) { color * scalar; };
} // namespace

TEST_CASE("LinSRGB arithmetic combines alpha like the other channels", "[colors]")
{
    constexpr LinSRGB halfTransparent{0.25F, 0.25F, 0.25F, 0.5F};
    STATIC_REQUIRE((halfTransparent + halfTransparent).alpha() == 1.F);
    STATIC_REQUIRE((halfTransparent - halfTransparent).alpha() == 0.F);
    STATIC_REQUIRE((halfTransparent * halfTransparent).alpha() == 0.25F);
}

TEST_CASE("LinSRGB scales by a scalar, keeping alpha", "[colors]")
{
    STATIC_REQUIRE(ScalableByFloat<LinSRGB>);
    STATIC_REQUIRE_FALSE(ScalableByFloat<SRGB>);

    constexpr LinSRGB color{0.5F, 1.F, 0.25F, 0.5F};
    STATIC_REQUIRE(color * 2.F == LinSRGB{1.F, 2.F, 0.5F, 0.5F});
    STATIC_REQUIRE(2.F * color == color * 2.F);
    STATIC_REQUIRE(color / 4.F == LinSRGB{0.125F, 0.25F, 0.0625F, 0.5F});
    STATIC_REQUIRE(color * -1.F == LinSRGB{0.F, 0.F, 0.F, 0.5F});

    LinSRGB scaled = color;
    scaled *= 4.F;
    CHECK(scaled == LinSRGB{2.F, 4.F, 1.F, 0.5F});
    scaled /= 2.F;
    CHECK(scaled == LinSRGB{1.F, 2.F, 0.5F, 0.5F});
}

TEST_CASE("lighten moves HSL lightness toward white", "[colors][operations]")
{

    const SRGB gray = lighten<HSL>(SRGB{}, 0.5F);
    CHECK_THAT(gray.red(), WithinAbs(0.5, 1e-6));
    CHECK_THAT(gray.green(), WithinAbs(0.5, 1e-6));
    CHECK_THAT(gray.blue(), WithinAbs(0.5, 1e-6));

    // Orange is HSL(30, 1, 0.5); lightness 0.5 -> 0.75 keeps hue, saturation and alpha
    const SRGB light = lighten<HSL>(SRGB{1.F, 0.5F, 0.F, 0.5F}, 0.5F);
    CHECK_THAT(light.red(), WithinAbs(1., 1e-6));
    CHECK_THAT(light.green(), WithinAbs(0.75, 1e-6));
    CHECK_THAT(light.blue(), WithinAbs(0.5, 1e-6));
    CHECK(light.alpha() == 0.5F);
}

TEST_CASE("lighten clamps the amount to [0, 1]", "[colors][operations]")
{

    constexpr SRGB coral = from_hex(0xFF'7F'50);
    CHECK(to_rgba(lighten<HSL>(coral, 0.F)) == to_rgba(coral));
    CHECK(to_rgba(lighten<HSL>(coral, -1.F)) == to_rgba(coral));
    CHECK(to_rgba(lighten<HSL>(coral, 1.F)) == 0xFF'FF'FF'FF);
    CHECK(to_rgba(lighten<HSL>(coral, 2.F)) == 0xFF'FF'FF'FF);
}

TEST_CASE("darken moves HSL lightness toward black", "[colors][operations]")
{

    // Orange is HSL(30, 1, 0.5); lightness 0.5 -> 0.25 keeps hue, saturation and alpha
    const SRGB dark = darken<HSL>(SRGB{1.F, 0.5F, 0.F, 0.5F}, 0.5F);
    CHECK_THAT(dark.red(), WithinAbs(0.5, 1e-6));
    CHECK_THAT(dark.green(), WithinAbs(0.25, 1e-6));
    CHECK_THAT(dark.blue(), WithinAbs(0., 1e-6));
    CHECK(dark.alpha() == 0.5F);

    constexpr SRGB coral = from_hex(0xFF'7F'50);
    CHECK(to_rgba(darken<HSL>(coral, 0.F)) == to_rgba(coral));
    CHECK(to_rgba(darken<HSL>(coral, -1.F)) == to_rgba(coral));
    CHECK(to_rgba(darken<HSL>(coral, 1.F)) == 0x00'00'00'FF);
    CHECK(to_rgba(darken<HSL>(coral, 2.F)) == 0x00'00'00'FF);
}

namespace
{
template <typename Space>
concept CanLightenIn = requires(SRGB color) { lighten<Space>(color, 0.5F); };
} // namespace

TEST_CASE("The working space is chosen with in<Space>", "[colors][operations]")
{

    constexpr SRGB coral = from_hex(0xFF'7F'50);
    CHECK(lighten<HSL>(coral, 0.3F) == lighten(coral, 0.3F, in<HSL>));
    CHECK(darken<HSL>(coral, 0.3F) == darken(coral, 0.3F, in<HSL>));
    CHECK(lighten(coral, 0.3F) == lighten<OKLCH>(coral, 0.3F));
    CHECK(darken(coral, 0.3F) == darken<OKLCH>(coral, 0.3F));

    // The result has the input's type, with no conversion when it is the working space
    const HSL hsl{200.F, 0.5F, 0.4F, 0.75F};
    STATIC_REQUIRE(std::is_same_v<decltype(lighten<HSL>(hsl, 0.5F)), HSL>);
    const HSL light = lighten<HSL>(hsl, 0.5F);
    CHECK(light.hue() == 200.F);
    CHECK(light.saturation() == 0.5F);
    CHECK_THAT(light.lightness(), WithinAbs(0.7, 1e-6));
    CHECK(light.alpha() == 0.75F);

    STATIC_REQUIRE(CanLightenIn<HSL>);
    STATIC_REQUIRE_FALSE(CanLightenIn<SRGB>);
}

TEST_CASE("Operations convert through the conversion tree", "[colors][operations]")
{

    const LinSRGB linear{0.2F, 0.4F, 0.6F, 0.5F};
    const LinSRGB light    = lighten<HSL>(linear, 0.5F);
    const LinSRGB expected = convert<LinSRGB>(lighten<HSL>(convert<SRGB>(linear), 0.5F));
    CHECK_THAT(light.red(), WithinAbs(expected.red(), 1e-6));
    CHECK_THAT(light.green(), WithinAbs(expected.green(), 1e-6));
    CHECK_THAT(light.blue(), WithinAbs(expected.blue(), 1e-6));
    CHECK(light.alpha() == 0.5F);

    // Mixing HSL colors blends their light in LinSRGB
    const HSL red{0.F, 1.F, 0.5F};
    const HSL blue{240.F, 1.F, 0.5F};
    const SRGB blended = convert<SRGB>(mix(red, blue, 0.5F));
    const SRGB viaRgb  = mix(convert<SRGB>(red), convert<SRGB>(blue), 0.5F);
    CHECK_THAT(blended.red(), WithinAbs(viaRgb.red(), 1e-06));
    CHECK_THAT(blended.green(), WithinAbs(viaRgb.green(), 1e-06));
    CHECK_THAT(blended.blue(), WithinAbs(viaRgb.blue(), 1e-06));

    // Red and green are a full channel apart in each of two channels
    CHECK_THAT(euclidean(red, HSV{120.F, 1.F, 1.F}, in<LinSRGB>), WithinAbs(1.41421356, 1e-06));
}

TEST_CASE("mix blends in LinSRGB by default", "[colors][operations]")
{

    const SRGB black{0.F, 0.F, 0.F};
    const SRGB white{1.F, 1.F, 1.F};

    // Half the light of white, encoded: 1.055 * 0.5^(1 / 2.4) - 0.055
    const SRGB linearMidpoint = mix(black, white, 0.5F);
    CHECK_THAT(linearMidpoint.red(), WithinAbs(0.735357, 1e-06));
    CHECK_THAT(linearMidpoint.green(), WithinAbs(0.735357, 1e-06));
    CHECK_THAT(linearMidpoint.blue(), WithinAbs(0.735357, 1e-06));
    CHECK(mix<LinSRGB>(black, white, 0.5F) == linearMidpoint);

    // in<SRGB> averages the encoded values, like CSS color-mix(in srgb, ...)
    CHECK(mix<SRGB>(black, white, 0.5F) == SRGB{0.5F, 0.5F, 0.5F});
}

TEST_CASE("mix goes from the first color to the second", "[colors][operations]")
{

    constexpr LinSRGB from{0.25F, 0.5F, 1.F, 0.F};
    constexpr LinSRGB to{0.75F, 0.F, 0.F, 1.F};

    STATIC_REQUIRE(mix(from, to, 0.F) == from);
    STATIC_REQUIRE(mix(from, to, 1.F) == to);
    STATIC_REQUIRE(mix(from, to, 0.25F) == LinSRGB{0.375F, 0.375F, 0.75F, 0.25F});

    // The amount is clamped to [0, 1]
    STATIC_REQUIRE(mix(from, to, -1.F) == from);
    STATIC_REQUIRE(mix(from, to, 2.F) == to);
}

namespace
{
template <typename Space>
concept CanMixIn = requires(SRGB color) { mix<Space>(color, color, 0.5F); };
} // namespace

TEST_CASE("mix returns the input type and needs an interpolation space", "[colors][operations]")
{

    const HSL red{0.F, 1.F, 0.5F};
    const HSL blue{240.F, 1.F, 0.5F};
    STATIC_REQUIRE(std::is_same_v<decltype(mix(red, blue, 0.5F)), HSL>);

    STATIC_REQUIRE(CanMixIn<LinSRGB>);
    STATIC_REQUIRE(CanMixIn<SRGB>);
    // Spaces with a hue interpolate it along the shorter arc
    STATIC_REQUIRE(CanMixIn<HSL>);
    STATIC_REQUIRE(CanMixIn<HSV>);
}

TEST_CASE("euclidean measures in SRGB by default", "[colors][distance]")
{

    const SRGB black{0.F, 0.F, 0.F};
    const SRGB white{1.F, 1.F, 1.F};
    const SRGB gray{0.5F, 0.5F, 0.5F};

    CHECK_THAT(euclidean<SRGB>(black, white), WithinAbs(1.732051, 1e-6)); // sqrt(3)
    CHECK_THAT(euclidean<SRGB>(black, gray), WithinAbs(0.866025, 1e-6));  // sqrt(3) * 0.5
    CHECK(euclidean(black, gray, in<SRGB>) == euclidean<SRGB>(black, gray));

    // In linear light the encoded 0.5 gray is only 0.214 bright: sqrt(3) * 0.214041
    CHECK_THAT(euclidean(black, white, in<LinSRGB>), WithinAbs(1.732051, 1e-6));
    CHECK_THAT(euclidean(black, gray, in<LinSRGB>), WithinAbs(0.370730, 1e-06));
}

TEST_CASE("euclidean is symmetric and ignores alpha", "[colors][distance]")
{

    const SRGB coral = from_hex(0xFF'7F'50);
    const SRGB teal  = from_hex(0x00'80'80);

    CHECK(euclidean(coral, coral) == 0.F);
    CHECK(euclidean(coral, teal) == euclidean(teal, coral));
    CHECK(euclidean(coral, teal) == euclidean(coral.opacity(0.F), teal));
}

namespace
{
template <typename Space>
concept CanMeasureIn = requires(SRGB color) { euclidean(color, color, in<Space>); };
} // namespace

TEST_CASE("euclidean accepts mixed color types and needs a Euclidean space", "[colors][distance]")
{

    CHECK_THAT(euclidean(HSL{0.F, 1.F, 0.5F}, SRGB{1.F, 0.F, 0.F}), WithinAbs(0., 1e-6));
    CHECK_THAT(euclidean<SRGB>(HSV{120.F, 1.F, 1.F}, SRGB{1.F, 0.F, 0.F}),
               WithinAbs(1.414214, 1e-6));

    STATIC_REQUIRE(CanMeasureIn<SRGB>);
    STATIC_REQUIRE(CanMeasureIn<LinSRGB>);
    STATIC_REQUIRE_FALSE(CanMeasureIn<HSL>);
    STATIC_REQUIRE_FALSE(CanMeasureIn<HSV>);
}

TEST_CASE("Named CSS colors live in the css namespace", "[colors]")
{
    namespace css = css;
    STATIC_REQUIRE(css::coral == from_hex(0xFF'7F'50));
    STATIC_REQUIRE(css::midnightBlue == from_hex(0x19'19'70));
}

namespace
{
using PremulLin = Premultiplied<LinSRGB>;

template <typename T>
concept Subtractable = requires(T color) { color - color; };
} // namespace

TEST_CASE("Premultiplied names its space and clamps like it", "[colors][compositing]")
{
    STATIC_REQUIRE(PremulLin::TYPE == "Premultiplied<LinSRGB>");
    STATIC_REQUIRE(ColorType<PremulLin>);
    STATIC_REQUIRE(PremulLin{} == PremulLin{0.F, 0.F, 0.F, 1.F});
    STATIC_REQUIRE(PremulLin{-1.F, 2.F, 0.5F, 3.F} == PremulLin{0.F, 2.F, 0.5F, 1.F});
    CHECK(std::format("{:.2f}", PremulLin{0.25F, 0.5F, 0.F, 0.5F})
          == "Premultiplied<LinSRGB>(0.25, 0.50, 0.00, 0.50)");

    STATIC_REQUIRE(LinearSpace<LinSRGB>);
    STATIC_REQUIRE_FALSE(LinearSpace<SRGB>);
    STATIC_REQUIRE_FALSE(LinearSpace<HSL>);
}

TEST_CASE("Premultiplied converts to and from straight alpha", "[colors][compositing]")
{

    constexpr LinSRGB straight{0.5F, 1.F, 0.25F, 0.5F};
    constexpr PremulLin premultiplied{0.25F, 0.5F, 0.125F, 0.5F};
    STATIC_REQUIRE(convert<PremulLin>(straight) == premultiplied);
    STATIC_REQUIRE(convert<LinSRGB>(premultiplied) == straight);

    // Fully transparent colors lose their light, so they come back as transparent black
    STATIC_REQUIRE(convert<LinSRGB>(convert<PremulLin>(LinSRGB{1.F, 1.F, 1.F, 0.F}))
                   == LinSRGB{0.F, 0.F, 0.F, 0.F});

    // Other spaces convert through the tree
    STATIC_REQUIRE(ConvertibleTo<PremulLin, HSL>);
    STATIC_REQUIRE(ConvertibleTo<HSV, PremulLin>);
    const SRGB back = convert<SRGB>(convert<PremulLin>(SRGB{1.F, 0.5F, 0.F, 0.25F}));
    CHECK_THAT(back.green(), WithinAbs(0.5, 1e-06));
    CHECK(back.alpha() == 0.25F);
}

TEST_CASE("Premultiplied arithmetic includes alpha", "[colors][compositing]")
{
    constexpr PremulLin a{0.25F, 0.5F, 0.F, 0.5F};
    constexpr PremulLin b{0.5F, 0.25F, 0.25F, 0.25F};
    STATIC_REQUIRE(a + b == PremulLin{0.75F, 0.75F, 0.25F, 0.75F});
    STATIC_REQUIRE(a * 0.5F == PremulLin{0.125F, 0.25F, 0.F, 0.25F});
    STATIC_REQUIRE(0.5F * a == a * 0.5F);
    STATIC_REQUIRE_FALSE(Subtractable<PremulLin>);

    PremulLin c = a;
    c += b;
    CHECK(c == a + b);
    c *= 2.F;
    CHECK(c == PremulLin{1.5F, 1.5F, 0.5F, 1.F});
}

TEST_CASE("over composites source-over in premultiplied linear light", "[colors][compositing]")
{

    constexpr LinSRGB blue{0.F, 0.F, 1.F};
    constexpr LinSRGB halfRed{1.F, 0.F, 0.F, 0.5F};

    STATIC_REQUIRE(over(halfRed, blue) == LinSRGB{0.5F, 0.F, 0.5F, 1.F});
    STATIC_REQUIRE(over(LinSRGB{0.F, 1.F, 0.F}, blue) == LinSRGB{0.F, 1.F, 0.F});
    STATIC_REQUIRE(over(LinSRGB{0.F, 1.F, 0.F, 0.F}, blue) == blue);

    // Alpha combines as a + b (1 - a); the light is weighted by coverage
    constexpr LinSRGB halfBlue{0.F, 0.F, 1.F, 0.5F};
    constexpr LinSRGB both = over(halfRed, halfBlue);
    STATIC_REQUIRE(both.alpha() == 0.75F);
    STATIC_REQUIRE(both == LinSRGB{0.5F / 0.75F, 0.F, 0.25F / 0.75F, 0.75F});

    // The result has the background's type, and works in linear light
    const SRGB onWhite = over(SRGB{0.F, 0.F, 0.F, 0.5F}, SRGB{1.F, 1.F, 1.F});
    CHECK_THAT(onWhite.red(), WithinAbs(0.735357, 1e-06)); // linear 0.5, encoded
    CHECK(onWhite.alpha() == 1.F);
    STATIC_REQUIRE(std::is_same_v<decltype(over(halfRed, SRGB{})), SRGB>);

    // A premultiplied background accumulates layers without leaving premultiplied form
    constexpr PremulLin frame = over(halfRed, PremulLin{0.F, 0.F, 1.F});
    STATIC_REQUIRE(frame == PremulLin{0.5F, 0.F, 0.5F, 1.F});
}

TEST_CASE("luminance is the Y of XYZ", "[colors][operations]")
{

    STATIC_REQUIRE(luminance(LinSRGB{1.F, 1.F, 1.F}) == 1.F);
    STATIC_REQUIRE(luminance(LinSRGB{0.F, 0.F, 0.F}) == 0.F);
    STATIC_REQUIRE(luminance(LinSRGB{2.F, 2.F, 2.F}) == 2.F);

    // For sRGB, the Rec. 709 coefficients, derived from the primaries
    CHECK_THAT(luminance(LinSRGB{1.F, 0.F, 0.F, 0.25F}), WithinAbs(0.2126, 1e-4));
    CHECK_THAT(luminance(LinSRGB{0.F, 1.F, 0.F}), WithinAbs(0.7152, 1e-4));
    CHECK_THAT(luminance(LinSRGB{0.F, 0.F, 1.F}), WithinAbs(0.0722, 1e-4));

    // Other gamuts weight their own primaries
    CHECK_THAT(luminance(LinRec2020{1.F, 0.F, 0.F}), WithinAbs(0.262700, 1e-6));
    CHECK_THAT(luminance(LinDisplayP3{1.F, 1.F, 1.F}), WithinAbs(1., 1e-6));

    // Other spaces are linearized first
    CHECK_THAT(luminance(from_hex(0x80'80'80)), WithinAbs(0.2158605, 1e-06));
    CHECK_THAT(luminance(HSL{0.F, 0.F, 1.F}), WithinAbs(1., 1e-6));
}

TEST_CASE("contrast_ratio follows WCAG 2.x", "[colors][operations]")
{

    const SRGB white = from_hex(0xFF'FF'FF);
    const SRGB black = from_hex(0x00'00'00);
    CHECK_THAT(contrast_ratio(black, white), WithinAbs(21., 1e-05));
    CHECK(contrast_ratio(white, black) == contrast_ratio(black, white));
    CHECK(contrast_ratio(white, white) == 1.F);

    // #777777 on white just fails the 4.5:1 AA threshold
    CHECK_THAT(contrast_ratio(from_hex(0x77'77'77), white), WithinAbs(4.478089, 1e-06));

    // Mixed types, and HDR colors clip to white as a display shows them
    CHECK_THAT(contrast_ratio(HSL{0.F, 0.F, 0.F}, LinSRGB{4.F, 4.F, 4.F}), WithinAbs(21., 1e-05));
}

namespace
{

/**
 * @brief Checks the channels of @p color against expected XYZ values.
 * @param[in] color The color to check
 * @param[in] x Expected X
 * @param[in] y Expected Y
 * @param[in] z Expected Z
 * @param[in] margin Tolerance of each channel
 */
void check_xyz(const XYZ& color,
               const double x,
               const double y,
               const double z,
               const double margin)
{
    CHECK_THAT(color.x(), WithinAbs(x, margin));
    CHECK_THAT(color.y(), WithinAbs(y, margin));
    CHECK_THAT(color.z(), WithinAbs(z, margin));
}
} // namespace

TEST_CASE("XYZ is unclamped and linear", "[colors][xyz]")
{
    constexpr XYZ color{-0.25F, 2.F, 0.5F, 0.75F};
    STATIC_REQUIRE(color.x() == -0.25F);
    STATIC_REQUIRE(color.y() == 2.F);
    STATIC_REQUIRE(color.z() == 0.5F);
    STATIC_REQUIRE(XYZ{} == XYZ{0.F, 0.F, 0.F, 1.F});
    STATIC_REQUIRE(color * 2.F == XYZ{-0.5F, 4.F, 1.F, 0.75F});
    STATIC_REQUIRE(LinearSpace<XYZ>);
}

TEST_CASE("LinSRGB converts to XYZ with the IEC 61966-2-1 matrix", "[colors][xyz]")
{

    // The columns of the matrix derived from the sRGB chromaticities match the
    // four-decimal table of IEC 61966-2-1
    check_xyz(convert<XYZ>(LinSRGB{1.F, 0.F, 0.F}), 0.4124, 0.2126, 0.0193, 1e-4);
    check_xyz(convert<XYZ>(LinSRGB{0.F, 1.F, 0.F}), 0.3576, 0.7152, 0.1192, 1e-4);
    check_xyz(convert<XYZ>(LinSRGB{0.F, 0.F, 1.F}), 0.1805, 0.0722, 0.9505, 1e-4);

    // White maps to the D65 white point at Y = 1
    check_xyz(convert<XYZ>(LinSRGB{1.F, 1.F, 1.F}), 0.950456, 1., 1.089058, 1e-6);

    STATIC_REQUIRE(convert<XYZ>(LinSRGB{0.F, 0.F, 0.F, 0.5F}) == XYZ{0.F, 0.F, 0.F, 0.5F});
    STATIC_REQUIRE(convert<XYZ>(LinSRGB{1.F, 1.F, 1.F}).y() > 0.99999F);
}

TEST_CASE("XYZ round-trips through LinSRGB, HDR values included", "[colors][xyz]")
{

    for (const LinSRGB color : {LinSRGB{0.25F, 0.5F, 0.75F, 0.5F}, LinSRGB{4.F, 0.F, 1.5F}})
    {
        const LinSRGB back = convert<LinSRGB>(convert<XYZ>(color));
        CHECK_THAT(back.red(), WithinAbs(color.red(), 1e-06));
        CHECK_THAT(back.green(), WithinAbs(color.green(), 1e-06));
        CHECK_THAT(back.blue(), WithinAbs(color.blue(), 1e-06));
        CHECK(back.alpha() == color.alpha());
    }
}

TEST_CASE("XYZ outside the sRGB gamut clips at 0 in LinSRGB", "[colors][xyz]")
{
    // Pure Y has no sRGB mix: red and blue would be negative
    const LinSRGB clipped = convert<LinSRGB>(XYZ{0.F, 1.F, 0.F});
    CHECK(clipped.red() == 0.F);
    CHECK_THAT(clipped.green(), WithinAbs(1.8759675, 1e-06));
    CHECK(clipped.blue() == 0.F);
}

TEST_CASE("XYZ is the root of the conversion tree", "[colors][xyz]")
{

    STATIC_REQUIRE(ConvertibleTo<XYZ, HSL>);
    STATIC_REQUIRE(ConvertibleTo<HSV, XYZ>);
    STATIC_REQUIRE(ConvertibleTo<XYZ, Premultiplied<LinSRGB>>);
    STATIC_REQUIRE_FALSE(ConvertibleTo<XYZ, Gray>);

    // HSL and HSV still convert through SRGB, without a round-trip through XYZ
    STATIC_REQUIRE(convert<HSV>(HSL{210.F, 0.5F, 0.5F}).hue() == 210.F);

    const XYZ white = convert<XYZ>(from_hex(0xFF'FF'FF));
    CHECK_THAT(white.y(), WithinAbs(1., 1e-6));
    CHECK(std::format("{:.2f}", XYZ{0.5F, 1.F, 0.25F}) == "XYZ(0.50, 1.00, 0.25, 1.00)");
}

TEST_CASE("BasicRGB names each space after its gamut and transfer", "[colors][gamut]")
{
    STATIC_REQUIRE(SRGB::TYPE == "SRGB");
    STATIC_REQUIRE(LinSRGB::TYPE == "LinSRGB");
    STATIC_REQUIRE(DisplayP3::TYPE == "DisplayP3");
    STATIC_REQUIRE(LinDisplayP3::TYPE == "LinDisplayP3");
    STATIC_REQUIRE(LinRec2020::TYPE == "LinRec2020");
    STATIC_REQUIRE(ACEScg::TYPE == "ACEScg");
    CHECK(std::format("{:.1f}", DisplayP3{1.F, 0.5F, 0.F}) == "DisplayP3(1.0, 0.5, 0.0, 1.0)");
}

TEST_CASE("BasicRGB clamps and adds arithmetic by transfer function", "[colors][gamut]")
{

    STATIC_REQUIRE(DisplayP3{2.F, -1.F, 0.5F} == DisplayP3{1.F, 0.F, 0.5F});
    STATIC_REQUIRE(LinDisplayP3{2.F, -1.F, 0.5F} == LinDisplayP3{2.F, 0.F, 0.5F});

    STATIC_REQUIRE(Addable<LinDisplayP3>);
    STATIC_REQUIRE(Addable<ACEScg>);
    STATIC_REQUIRE_FALSE(Addable<DisplayP3>);
    STATIC_REQUIRE(ScalableByFloat<LinRec2020>);

    STATIC_REQUIRE(RGBSpace<DisplayP3>);
    STATIC_REQUIRE_FALSE(RGBSpace<HSL>);
    STATIC_REQUIRE_FALSE(RGBSpace<XYZ>);
    STATIC_REQUIRE(LinearRGBSpace<ACEScg>);
    STATIC_REQUIRE_FALSE(LinearRGBSpace<SRGB>);
    STATIC_REQUIRE(BoundedRGBSpace<DisplayP3>);
    STATIC_REQUIRE_FALSE(BoundedRGBSpace<LinSRGB>);
}

TEST_CASE("Hex codes and bytes are SRGB, converted to and from any space", "[colors][gamut]")
{

    const SRGB coral = from_hex(0xFF'7F'50);
    CHECK(from_hex<HSL>(0xFF'7F'50) == convert<HSL>(coral));
    CHECK(from_rgba<HSL>(0, 120, 80) == convert<HSL>(from_rgba(0, 120, 80)));
    CHECK(from_argb<LinSRGB>(0xFF'FF'FF'FF) == LinSRGB{1.F, 1.F, 1.F});
    CHECK(to_rgba(convert<HSL>(coral)) == to_rgba(coral));

    // Colors outside the SRGB gamut clip
    CHECK(hex_string(DisplayP3{1.F, 0.F, 0.F}) == "#FF0000");
    CHECK(to_argb(LinSRGB{4.F, 4.F, 4.F, 0.F}) == 0x00'FF'FF'FF);
}

TEST_CASE("Gamut matrices are derived from the chromaticities", "[colors][gamut]")
{

    check_xyz(convert<XYZ>(LinDisplayP3{1.F, 0.F, 0.F}), 0.486571, 0.228975, 0., 1e-6);
    check_xyz(convert<XYZ>(LinRec2020{1.F, 0.F, 0.F}), 0.636958, 0.262700, 0., 1e-6);

    // Every gamut maps its white to the D65 white, ACEScg through Bradford adaptation
    check_xyz(convert<XYZ>(LinDisplayP3{1.F, 1.F, 1.F}), 0.950456, 1., 1.089058, 1e-6);
    check_xyz(convert<XYZ>(ACEScg{1.F, 1.F, 1.F}), 0.950456, 1., 1.089058, 1e-6);

    // The usual ACEScg to linear sRGB matrix, first row
    const LinSRGB red = convert<LinSRGB>(ACEScg{1.F, 0.F, 0.F});
    CHECK_THAT(red.red(), WithinAbs(1.705051, 1e-06));
    STATIC_REQUIRE(convert<XYZ>(LinDisplayP3{0.F, 0.F, 0.F}) == XYZ{});
}

TEST_CASE("Wide gamuts round-trip, encoded and linear", "[colors][gamut]")
{

    const DisplayP3 p3{0.25F, 0.5F, 0.75F, 0.5F};
    const DisplayP3 p3Back = convert<DisplayP3>(convert<XYZ>(p3));
    CHECK_THAT(p3Back.red(), WithinAbs(p3.red(), 1e-06));
    CHECK_THAT(p3Back.green(), WithinAbs(p3.green(), 1e-06));
    CHECK_THAT(p3Back.blue(), WithinAbs(p3.blue(), 1e-06));
    CHECK(p3Back.alpha() == 0.5F);

    // Every sRGB color fits in the wider gamuts, so it comes back unchanged
    const SRGB srgb = from_hex(0x33'99'CC);
    for (const SRGB back :
         {convert<SRGB>(convert<DisplayP3>(srgb)), convert<SRGB>(convert<LinRec2020>(srgb)),
          convert<SRGB>(convert<ACEScg>(srgb))})
    {
        CHECK_THAT(back.red(), WithinAbs(srgb.red(), 1e-06));
        CHECK_THAT(back.green(), WithinAbs(srgb.green(), 1e-06));
        CHECK_THAT(back.blue(), WithinAbs(srgb.blue(), 1e-06));
    }

    // Converting within one gamut skips XYZ
    const LinDisplayP3 linear = convert<LinDisplayP3>(p3);
    CHECK_THAT(linear.red(), WithinAbs(0.050876, 1e-06));
}

TEST_CASE("Colors outside the sRGB gamut clip at 0", "[colors][gamut]")
{

    // P3 red needs negative green and blue in sRGB, and more than 1 red
    const LinSRGB linear = convert<LinSRGB>(LinDisplayP3{1.F, 0.F, 0.F});
    CHECK_THAT(linear.red(), WithinAbs(1.224940, 1e-06));
    CHECK(linear.green() == 0.F);
    CHECK(linear.blue() == 0.F);

    const SRGB encoded = convert<SRGB>(DisplayP3{1.F, 0.F, 0.F});
    CHECK(encoded == SRGB{1.F, 0.F, 0.F});
}

TEST_CASE("Operations work on every RGB gamut", "[colors][gamut]")
{

    // mix in LinDisplayP3 keeps the P3 red that LinSRGB would clip
    const DisplayP3 red{1.F, 0.F, 0.F};
    CHECK(mix<LinDisplayP3>(red, red, 0.5F) == red);
    CHECK(mix<DisplayP3>(red, DisplayP3{0.F, 0.F, 1.F}, 0.5F) == DisplayP3{0.5F, 0.F, 0.5F});
    CHECK_THAT(euclidean(LinDisplayP3{1.F, 0.F, 0.F}, LinDisplayP3{}, in<LinDisplayP3>),
               WithinAbs(1., 1e-6));

    using PremulP3 = Premultiplied<LinDisplayP3>;
    STATIC_REQUIRE(PremulP3::TYPE == "Premultiplied<LinDisplayP3>");
    STATIC_REQUIRE(
        over<LinDisplayP3>(LinDisplayP3{1.F, 0.F, 0.F, 0.5F}, LinDisplayP3{0.F, 0.F, 1.F})
        == LinDisplayP3{0.5F, 0.F, 0.5F});
}

namespace
{
/** @brief The Adobe RGB (1998) gamut, defined outside the library. */
struct AdobeRGBGamut
{
    static constexpr std::string_view NAME = "AdobeRGB";   ///< Color space name.
    static constexpr Chromaticity RED      = {0.64, 0.33}; ///< Red primary.
    static constexpr Chromaticity GREEN    = {0.21, 0.71}; ///< Green primary.
    static constexpr Chromaticity BLUE     = {0.15, 0.06}; ///< Blue primary.
    static constexpr Chromaticity WHITE    = D65;          ///< White point.
};

/** @brief A pure 2.2 gamma, defined outside the library. */
struct Gamma22
{
    static constexpr std::string_view PREFIX = "Gamma22"; ///< Name prefix.

    /** @brief Encode. @param[in] value Linear value. @return Encoded value. */
    static float encode(const float value) { return std::pow(value, 1.F / 2.2F); }

    /** @brief Decode. @param[in] value Encoded value. @return Linear value. */
    static float decode(const float value) { return std::pow(value, 2.2F); }

    /** @brief Clamp. @param[in] value Channel value. @return Value in [0, 1]. */
    static constexpr float clamp(const float value) { return std::clamp(value, 0.F, 1.F); }
};

using LinAdobeRGB = BasicRGB<AdobeRGBGamut, tf::Linear>;
using AdobeRGB    = BasicRGB<AdobeRGBGamut, Gamma22>;
} // namespace

TEST_CASE("Gamuts and transfer functions defined outside the library join the tree",
          "[colors][gamut]")
{

    STATIC_REQUIRE(LinAdobeRGB::TYPE == "LinAdobeRGB");
    STATIC_REQUIRE(AdobeRGB::TYPE == "Gamma22AdobeRGB");
    STATIC_REQUIRE(ConvertibleTo<HSL, AdobeRGB>);

    // The red column of the published Adobe RGB (1998) matrix
    check_xyz(convert<XYZ>(LinAdobeRGB{1.F, 0.F, 0.F}), 0.5767, 0.2973, 0.0270, 1e-4);

    const AdobeRGB gray = convert<AdobeRGB>(LinAdobeRGB{0.5F, 0.5F, 0.5F});
    CHECK_THAT(gray.red(), WithinAbs(0.729740, 1e-06)); // 0.5^(1 / 2.2)

    const SRGB srgb = from_hex(0x33'99'CC);
    const SRGB back = convert<SRGB>(convert<AdobeRGB>(srgb));
    CHECK_THAT(back.green(), WithinAbs(srgb.green(), 1e-06));
}

namespace
{
template <typename RGB>
concept HasHSL = requires { typename BasicHSL<RGB>; };

template <typename RGB>
concept HasHSV = requires { typename BasicHSV<RGB>; };

using HSLP3 = BasicHSL<DisplayP3>;
using HSVP3 = BasicHSV<DisplayP3>;
} // namespace

TEST_CASE("HSL and HSV are views of any encoded RGB space", "[colors][cylindrical]")
{
    STATIC_REQUIRE(std::is_same_v<HSL, BasicHSL<SRGB>>);
    STATIC_REQUIRE(HSL::TYPE == "HSL");
    STATIC_REQUIRE(HSV::TYPE == "HSV");
    STATIC_REQUIRE(HSLP3::TYPE == "HSL<DisplayP3>");
    STATIC_REQUIRE(HSVP3::TYPE == "HSV<DisplayP3>");
    CHECK(std::format("{:.1f}", HSLP3{120.F, 1.F, 0.5F}) == "HSL<DisplayP3>(120.0, 1.0, 0.5, 1.0)");

    // The formulas need channels in [0, 1]: linear spaces are rejected
    STATIC_REQUIRE(HasHSL<DisplayP3>);
    STATIC_REQUIRE(HasHSV<SRGB>);
    STATIC_REQUIRE_FALSE(HasHSL<LinSRGB>);
    STATIC_REQUIRE_FALSE(HasHSV<ACEScg>);
    STATIC_REQUIRE_FALSE(HasHSL<XYZ>);
}

TEST_CASE("HSL over DisplayP3 converts through DisplayP3", "[colors][cylindrical]")
{

    // Same formulas as over SRGB, applied to the P3 channels
    STATIC_REQUIRE(convert<DisplayP3>(HSLP3{0.F, 1.F, 0.5F}) == DisplayP3{1.F, 0.F, 0.F});
    STATIC_REQUIRE(convert<HSVP3>(DisplayP3{1.F, 0.F, 0.5F}) == HSVP3{330.F, 1.F, 1.F});

    // HSL <-> HSV over one RGB space keeps the hue exactly
    STATIC_REQUIRE(convert<HSVP3>(HSLP3{210.F, 0.5F, 0.5F}).hue() == 210.F);

    // P3 red is outside sRGB: HSL over P3 keeps it, HSL over sRGB clips it
    const HSLP3 p3Red{0.F, 1.F, 0.5F};
    const DisplayP3 back = convert<DisplayP3>(convert<XYZ>(p3Red));
    CHECK_THAT(back.red(), WithinAbs(1., 1e-06));
    CHECK_THAT(back.green(), WithinAbs(0., 1e-06));
    const DisplayP3 viaSrgb = convert<DisplayP3>(convert<HSL>(p3Red));
    CHECK(viaSrgb.green() > 0.1F);

    // Between gamuts, the path goes through XYZ. A hue is relative to the
    // primaries, so the same color has another hue in the HSL of another gamut
    const HSL fromP3 = convert<HSL>(HSLP3{210.F, 0.5F, 0.5F, 0.25F});
    CHECK(fromP3.alpha() == 0.25F);
    CHECK_THAT(fromP3.hue(), WithinAbs(204.460021, 1e-6));
    CHECK_THAT(fromP3.saturation(), WithinAbs(0.72279826, 1e-06));
    CHECK_THAT(fromP3.lightness(), WithinAbs(0.44760169, 1e-06));
}

TEST_CASE("lighten works in the HSL of any RGB space", "[colors][cylindrical]")
{

    const DisplayP3 red{1.F, 0.F, 0.F};
    const DisplayP3 light = lighten<HSLP3>(red, 0.5F);
    CHECK(light == DisplayP3{1.F, 0.5F, 0.5F});
}

namespace
{
template <typename From, typename To>
concept MixableTogether = requires(From from, To to) { mix(from, to, 0.5F); };
} // namespace

TEST_CASE("mix follows the gamut of its input by default", "[colors][operations]")
{

    // P3 red and green blend in LinDisplayP3: in LinSRGB, P3 red would clip
    const DisplayP3 red{1.F, 0.F, 0.F};
    const DisplayP3 green{0.F, 1.F, 0.F};
    const DisplayP3 blend = mix(red, green, 0.5F);
    CHECK_THAT(blend.red(), WithinAbs(0.735357, 1e-06)); // linear 0.5, encoded
    CHECK_THAT(blend.green(), WithinAbs(0.735357, 1e-06));
    CHECK(blend.blue() == 0.F);
    CHECK(blend == mix<LinDisplayP3>(red, green, 0.5F));
    CHECK(mix(red, red, 0.5F) == red);

    // HSL over P3 follows P3 too, and SRGB still blends in LinSRGB
    const HSLP3 hslRed = convert<HSLP3>(red);
    CHECK_THAT(convert<DisplayP3>(mix(hslRed, hslRed, 0.5F)).green(), WithinAbs(0., 1e-06));
    CHECK(mix(SRGB{1.F, 0.F, 0.F}, SRGB{0.F, 0.F, 1.F}, 0.5F)
          == mix<LinSRGB>(SRGB{1.F, 0.F, 0.F}, SRGB{0.F, 0.F, 1.F}, 0.5F));

    // XYZ blends in XYZ, so colors outside every gamut survive
    STATIC_REQUIRE(mix(XYZ{0.F, 1.F, 0.F}, XYZ{0.F, 0.F, 1.F}, 0.5F) == XYZ{0.F, 0.5F, 0.5F});

    // An explicit space still wins
    CHECK(mix<DisplayP3>(red, green, 0.5F) == DisplayP3{0.5F, 0.5F, 0.F});
    CHECK(mix(red, green, 0.5F, in<DisplayP3>) == DisplayP3{0.5F, 0.5F, 0.F});
}

TEST_CASE("mix rejects colors of two types", "[colors][operations]")
{

    STATIC_REQUIRE(MixableTogether<SRGB, SRGB>);
    STATIC_REQUIRE_FALSE(MixableTogether<SRGB, DisplayP3>);
    STATIC_REQUIRE_FALSE(MixableTogether<SRGB, HSL>);

    // Converting into the wider gamut first keeps the P3 color
    const SRGB srgbBlue{0.F, 0.F, 1.F};
    const DisplayP3 p3Red{1.F, 0.F, 0.F};
    const DisplayP3 blend = mix(convert<DisplayP3>(srgbBlue), p3Red, 1.F);
    CHECK(blend == p3Red);
}

TEST_CASE("over follows the gamut of its background by default", "[colors][compositing]")
{

    constexpr LinDisplayP3 halfRed{1.F, 0.F, 0.F, 0.5F};
    constexpr LinDisplayP3 blue{0.F, 0.F, 1.F};
    STATIC_REQUIRE(over(halfRed, blue) == LinDisplayP3{0.5F, 0.F, 0.5F});

    // P3 red over a P3 background keeps its red, which LinSRGB would clip
    const DisplayP3 onBlue = over(DisplayP3{1.F, 0.F, 0.F}, DisplayP3{0.F, 0.F, 1.F});
    CHECK(onBlue == DisplayP3{1.F, 0.F, 0.F});
}

TEST_CASE("tf::PQ follows SMPTE ST 2084 with linear 1.0 at 203 cd/m2", "[colors][transfer]")
{
    using tf::PQ;

    // Absolute luminances become linear values through the reference white
    CHECK(PQ::encode(0.F) < 1e-6F);
    CHECK_THAT(PQ::encode(10000.F / REFERENCE_WHITE_NITS), WithinAbs(1., 1e-6));
    CHECK_THAT(PQ::encode(100.F / REFERENCE_WHITE_NITS), WithinAbs(0.50807842, 1e-06));
    CHECK_THAT(PQ::encode(1.F), WithinAbs(0.580689, 1e-06)); // BT.2408: reference white at 58%
    CHECK_THAT(PQ::encode(1000.F / REFERENCE_WHITE_NITS), WithinAbs(0.751827, 1e-06));

    for (const float linear : {0.001F, 0.01F, 1.F, 4.F, 20.F})
        CHECK_THAT(PQ::decode(PQ::encode(linear)), WithinRel(linear, 1e-6F));
}

TEST_CASE("Rec2100PQ puts linear 1.0 at 203 cd/m2", "[colors][transfer]")
{

    STATIC_REQUIRE(Rec2100PQ::TYPE == "Rec2100PQ");
    STATIC_REQUIRE(Rec2100HLG::TYPE == "Rec2100HLG");
    STATIC_REQUIRE(HDRTransfer<tf::PQ>);
    STATIC_REQUIRE_FALSE(HDRTransfer<tf::SRGB>);

    const Rec2100PQ white = convert<Rec2100PQ>(LinRec2020{1.F, 1.F, 1.F});
    CHECK_THAT(white.red(), WithinAbs(0.580689, 1e-06));

    // sRGB white is the reference white too, so it lands on the same signal
    const Rec2100PQ srgbWhite = convert<Rec2100PQ>(from_hex(0xFF'FF'FF));
    CHECK_THAT(srgbWhite.green(), WithinAbs(0.580689, 1e-06));

    // HDR values round-trip: four times reference white is 812 cd/m2
    const LinRec2020 bright{4.F, 2.F, 0.5F};
    const Rec2100PQ encoded = convert<Rec2100PQ>(bright);
    CHECK_THAT(encoded.red(), WithinAbs(0.729145, 1e-06));
    const LinRec2020 back = convert<LinRec2020>(encoded);
    CHECK_THAT(back.red(), WithinRel(4.F, 1e-6F));
    CHECK_THAT(back.green(), WithinRel(2.F, 1e-6F));
    CHECK_THAT(back.blue(), WithinRel(0.5F, 1e-6F));

    // The signal tops out at 10000 cd/m2, linear 49.26
    CHECK(convert<Rec2100PQ>(LinRec2020{100.F, 0.F, 0.F}).red() == 1.F);
}

TEST_CASE("Rec2100HLG puts linear 1.0 at 75%", "[colors][transfer]")
{

    const Rec2100HLG white = convert<Rec2100HLG>(LinRec2020{1.F, 1.F, 1.F});
    CHECK_THAT(white.red(), WithinAbs(0.75, 1e-06));

    // The two segments of the OETF meet at scene light 1/12, signal 0.5
    CHECK_THAT(tf::HLG::encode(1.F / 12 / 0.264962560F), WithinAbs(0.5, 1e-06));
    CHECK_THAT(tf::HLG::encode(2.F), WithinAbs(0.882541, 1e-06));

    for (const float linear : {0.F, 0.1F, 1.F, 3.F})
        CHECK_THAT(tf::HLG::decode(tf::HLG::encode(linear)), WithinAbs(linear, 1e-6));
    CHECK(convert<Rec2100HLG>(LinRec2020{4.F, 0.F, 0.F}).red() == 1.F);
}

TEST_CASE("HDR signals join the tree but not HSL", "[colors][transfer]")
{

    STATIC_REQUIRE_FALSE(BoundedRGBSpace<Rec2100PQ>);
    STATIC_REQUIRE_FALSE(HasHSL<Rec2100PQ>);
    STATIC_REQUIRE_FALSE(HasHSV<Rec2100HLG>);
    STATIC_REQUIRE(ConvertibleTo<Rec2100HLG, Rec2100PQ>);

    // PQ to HLG through their shared linear space, and mix in linear light
    const Rec2100HLG hlg = convert<Rec2100HLG>(convert<Rec2100PQ>(LinRec2020{1.F, 1.F, 1.F}));
    CHECK_THAT(hlg.blue(), WithinAbs(0.75, 1e-06));
    const Rec2100PQ pq{0.58F, 0.58F, 0.58F};
    CHECK_THAT(mix(pq, pq, 0.5F).red(), WithinAbs(0.58, 1e-06));
}

TEST_CASE("tf::Rec709 follows the BT.709 OETF", "[colors][transfer]")
{
    using tf::Rec709;

    // Linear segment up to beta, then the power curve; they meet at 0.0812
    CHECK(Rec709::encode(0.F) == 0.F);
    CHECK_THAT(Rec709::encode(0.01F), WithinAbs(0.045, 1e-6));
    CHECK_THAT(Rec709::encode(0.018053968F), WithinAbs(0.081243, 1e-5));
    CHECK_THAT(Rec709::encode(0.18F), WithinAbs(0.408848, 1e-5));
    CHECK_THAT(Rec709::encode(0.5F), WithinAbs(0.705436, 1e-5));
    CHECK(Rec709::encode(1.F) == 1.F);
    CHECK(Rec709::encode(2.F) == 1.F);

    for (const float linear : {0.F, 0.005F, 0.018F, 0.0181F, 0.18F, 0.9F, 1.F})
        CHECK_THAT(Rec709::decode(Rec709::encode(linear)), WithinAbs(linear, 1e-6));
}

TEST_CASE("Rec709 shares the sRGB gamut and differs in its curve", "[colors][transfer]")
{

    STATIC_REQUIRE(Rec709::TYPE == "Rec709");
    STATIC_REQUIRE(Rec2020::TYPE == "Rec2020");
    STATIC_REQUIRE_FALSE(HDRTransfer<tf::Rec709>);
    STATIC_REQUIRE(HasHSL<Rec709>);

    // Same primaries: white and black stay put, and a mid gray re-encodes
    const Rec709 white = convert<Rec709>(from_hex(0xFF'FF'FF));
    CHECK_THAT(white.red(), WithinAbs(1., 1e-5));
    CHECK_THAT(convert<Rec709>(SRGB{0.F, 0.F, 0.F}).blue(), WithinAbs(0., 1e-6));
    const Rec709 gray = convert<Rec709>(SRGB{0.5F, 0.5F, 0.5F});
    CHECK_THAT(gray.green(), WithinAbs(0.450040, 1e-5));
    CHECK_THAT(convert<SRGB>(gray).green(), WithinAbs(0.5, 1e-5));

    // Rec2020 encodes LinRec2020 with the same curve
    CHECK_THAT(convert<Rec2020>(LinRec2020{0.18F, 0.18F, 0.18F}).red(), WithinAbs(0.408848, 1e-5));
}

namespace
{
template <typename T>
concept Tonemappable = requires(T color) { tonemap::reinhard(color); };
} // namespace

TEST_CASE("reinhard maps each channel into [0, 1)", "[colors][tonemap]")
{
    using tonemap::reinhard;

    STATIC_REQUIRE(reinhard(LinSRGB{0.F, 1.F, 3.F, 0.5F}) == LinSRGB{0.F, 0.5F, 0.75F, 0.5F});
    STATIC_REQUIRE(reinhard(LinDisplayP3{1000.F, 1000.F, 1000.F}).red() < 1.F);

    STATIC_REQUIRE(Tonemappable<ACEScg>);
    STATIC_REQUIRE_FALSE(Tonemappable<SRGB>);
    STATIC_REQUIRE_FALSE(Tonemappable<XYZ>);
}

TEST_CASE("reinhard_extended maps white to 1", "[colors][tonemap]")
{
    using tonemap::reinhard_extended;

    STATIC_REQUIRE(reinhard_extended(LinSRGB{4.F, 0.F, 1.F, 0.25F}, 4.F)
                   == LinSRGB{1.F, 0.F, 0.53125F, 0.25F}); // 1 (1 + 1 / 16) / 2
    STATIC_REQUIRE(reinhard_extended(LinSRGB{8.F, 8.F, 8.F}, 4.F).red() > 1.F);
}

TEST_CASE("aces_fitted follows the fit by Stephen Hill", "[colors][tonemap]")
{
    using tonemap::aces_fitted;

    // Middle gray, reference white and a bright highlight, from the reference code
    CHECK_THAT(aces_fitted(LinSRGB{0.18F, 0.18F, 0.18F}).red(), WithinAbs(0.10559125, 1e-6));
    CHECK_THAT(aces_fitted(LinSRGB{1.F, 1.F, 1.F}).red(), WithinAbs(0.61911543, 1e-6));
    CHECK_THAT(aces_fitted(LinSRGB{4.F, 4.F, 4.F}).blue(), WithinAbs(0.90900468, 1e-6));

    const LinSRGB orange = aces_fitted(LinSRGB{1.F, 0.5F, 0.25F, 0.75F});
    CHECK_THAT(orange.red(), WithinAbs(0.63499038, 1e-6));
    CHECK_THAT(orange.green(), WithinAbs(0.38460008, 1e-6));
    CHECK_THAT(orange.blue(), WithinAbs(0.20316036, 1e-6));
    CHECK(orange.alpha() == 0.75F);

    // Black stays black and highlights saturate at 1
    STATIC_REQUIRE(aces_fitted(LinSRGB{0.F, 0.F, 0.F}) == LinSRGB{0.F, 0.F, 0.F});
    STATIC_REQUIRE(aces_fitted(LinSRGB{100.F, 100.F, 100.F}) == LinSRGB{1.F, 1.F, 1.F});

    // Other linear spaces go through LinSRGB and come back in their own type
    const ACEScg gray = aces_fitted(convert<ACEScg>(LinSRGB{1.F, 1.F, 1.F}));
    CHECK_THAT(convert<LinSRGB>(gray).green(), WithinAbs(0.61911543, 1e-6));
}

namespace
{

template <typename T>
concept UnormPackable = requires(T color) { pack_rgba8(color); };

template <typename T>
concept FloatPackable = requires(T color) { pack_rgba16f(color); };
} // namespace

TEST_CASE("to_half rounds to nearest even", "[colors][packed]")
{
    STATIC_REQUIRE(to_half(1.F) == 0x3C00);
    STATIC_REQUIRE(to_half(-2.F) == 0xC000);
    STATIC_REQUIRE(to_half(0.1F) == 0x2E66);
    STATIC_REQUIRE(to_half(0.F) == 0x0000);
    STATIC_REQUIRE(to_half(-0.F) == 0x8000);

    // Ties go to the even mantissa
    STATIC_REQUIRE(to_half(1.F + 0x1p-11F) == 0x3C00);
    STATIC_REQUIRE(to_half(1.F + 0x3p-11F) == 0x3C02);

    // Largest finite, and rounding past it to infinity
    STATIC_REQUIRE(to_half(65504.F) == 0x7BFF);
    STATIC_REQUIRE(to_half(65519.F) == 0x7BFF);
    STATIC_REQUIRE(to_half(65520.F) == 0x7C00);

    // Subnormals: the smallest, a tie to even at half of it, and 1.5 of it
    STATIC_REQUIRE(to_half(0x1p-24F) == 0x0001);
    STATIC_REQUIRE(to_half(0x1p-25F) == 0x0000);
    STATIC_REQUIRE(to_half(0x3p-25F) == 0x0002);
    STATIC_REQUIRE(to_half(0x1p-14F) == 0x0400); // smallest normal

    // Infinities keep their sign, NaN becomes the quiet NaN
    STATIC_REQUIRE(to_half(std::numeric_limits<float>::infinity()) == 0x7C00);
    STATIC_REQUIRE(to_half(-std::numeric_limits<float>::infinity()) == 0xFC00);
    STATIC_REQUIRE(to_half(std::numeric_limits<float>::quiet_NaN()) == 0x7E00);
}

TEST_CASE("from_half is exact and inverts to_half", "[colors][packed]")
{
    STATIC_REQUIRE(from_half(0x3C00) == 1.F);
    STATIC_REQUIRE(from_half(0x7BFF) == 65504.F);
    STATIC_REQUIRE(from_half(0x0001) == 0x1p-24F);
    STATIC_REQUIRE(from_half(0x8000) == 0.F);
    CHECK(std::isinf(from_half(0xFC00)));
    CHECK(from_half(0xFC00) < 0.F);
    CHECK(std::isnan(from_half(0x7E00)));

    // Every half that is not NaN survives the round trip bit for bit
    for (std::uint32_t bits = 0; bits <= 0xFFFF; ++bits)
    {
        const auto half = static_cast<std::uint16_t>(bits);
        if ((half & 0x7C00) == 0x7C00 && (half & 0x03FF) != 0)
            continue;
        REQUIRE(to_half(from_half(half)) == half);
    }
}

TEST_CASE("RGBA8 and RGB10A2 store unorm channels", "[colors][packed]")
{
    using Bytes = std::array<std::uint8_t, 4>;

    // Bytes in memory order, the color's own encoding stored as is
    constexpr SRGB color = from_rgba(0x33'66'99'80);
    STATIC_REQUIRE(pack_rgba8(color) == Bytes{0x33, 0x66, 0x99, 0x80});
    STATIC_REQUIRE(unpack_rgba8<SRGB>(Bytes{0x33, 0x66, 0x99, 0x80}) == color);
    STATIC_REQUIRE(pack_rgba8(LinSRGB{2.F, 0.5F, 0.F}) == Bytes{0xFF, 0x80, 0x00, 0xFF});

    // Red in the low bits, alpha in the top two
    STATIC_REQUIRE(pack_rgb10a2(SRGB{1.F, 0.F, 0.F}) == 0xC000'03FFU);
    STATIC_REQUIRE(pack_rgb10a2(SRGB{0.F, 1.F, 0.F, 0.F}) == 0x000F'FC00U);
    STATIC_REQUIRE(pack_rgb10a2(SRGB{0.F, 0.F, 1.F, 0.F}) == 0x3FF0'0000U);
    STATIC_REQUIRE(pack_rgb10a2(SRGB{0.5F, 0.5F, 0.5F, 0.5F})
                   == (512U | 512U << 10 | 512U << 20 | 2U << 30));

    // Round trips within half a step of each format
    const LinDisplayP3 linear{0.3F, 0.6F, 0.9F, 0.4F};
    const LinDisplayP3 back8 = unpack_rgba8<LinDisplayP3>(pack_rgba8(linear));
    CHECK_THAT(back8.green(), WithinAbs(0.6, 0.5 / 255));
    const LinDisplayP3 back10 = unpack_rgb10a2<LinDisplayP3>(pack_rgb10a2(linear));
    CHECK_THAT(back10.blue(), WithinAbs(0.9, 0.5 / 1023));
    CHECK(back10.alpha() == 1.F / 3.F);

    STATIC_REQUIRE(UnormPackable<DisplayP3>);
    STATIC_REQUIRE(UnormPackable<Premultiplied<LinSRGB>>);
    STATIC_REQUIRE_FALSE(UnormPackable<HSL>);
    STATIC_REQUIRE_FALSE(UnormPackable<XYZ>);
}

TEST_CASE("RGBA16F stores halves and never overflows to infinity", "[colors][packed]")
{
    using Halves = std::array<std::uint16_t, 4>;

    STATIC_REQUIRE(pack_rgba16f(LinSRGB{1.F, 0.5F, 70000.F, 0.25F})
                   == Halves{0x3C00, 0x3800, 0x7BFF, 0x3400});
    STATIC_REQUIRE(unpack_rgba16f<LinSRGB>(Halves{0x3C00, 0x3800, 0x4400, 0x3400})
                   == LinSRGB{1.F, 0.5F, 4.F, 0.25F});

    using PremulLinear = Premultiplied<LinSRGB>;
    STATIC_REQUIRE(pack_rgba16f(PremulLinear{0.5F, 0.25F, 0.F, 0.5F})
                   == Halves{0x3800, 0x3400, 0x0000, 0x3800});

    STATIC_REQUIRE(FloatPackable<ACEScg>);
    STATIC_REQUIRE_FALSE(FloatPackable<SRGB>);
}

TEST_CASE("R11G11B10F stores unsigned small floats", "[colors][packed]")
{

    // 1.0 is exponent 15 with an empty mantissa, in each field
    STATIC_REQUIRE(pack_r11g11b10f(LinSRGB{1.F, 1.F, 1.F})
                   == (0x3C0U | 0x3C0U << 11 | 0x1E0U << 22));
    STATIC_REQUIRE(pack_r11g11b10f(LinSRGB{0.F, 0.F, 0.F}) == 0U);

    // Clamped to the largest finite value of each field, never infinity
    constexpr LinSRGB clamped =
        unpack_r11g11b10f<LinSRGB>(pack_r11g11b10f(LinSRGB{1e6F, 1e6F, 1e6F}));
    STATIC_REQUIRE(clamped == LinSRGB{65024.F, 65024.F, 64512.F});

    // Round trips within half a step: 6 and 5 mantissa bits, alpha dropped
    for (const float value : {0.001F, 0.18F, 1.F, 3.7F, 200.F})
    {
        const LinSRGB back =
            unpack_r11g11b10f<LinSRGB>(pack_r11g11b10f(LinSRGB{value, value, value, 0.5F}));
        CHECK_THAT(back.red(), WithinRel(value, 0x1p-7F));
        CHECK_THAT(back.blue(), WithinRel(value, 0x1p-6F));
        CHECK(back.alpha() == 1.F);
    }
}

TEST_CASE("RGB9E5 shares one exponent", "[colors][packed]")
{

    // White: mantissas of 256 under the exponent of 1.0
    STATIC_REQUIRE(pack_rgb9e5(LinSRGB{1.F, 1.F, 1.F})
                   == (256U | 256U << 9 | 256U << 18 | 16U << 27));
    STATIC_REQUIRE(pack_rgb9e5(LinSRGB{0.F, 0.F, 0.F}) == 0U);

    // A largest channel that rounds up to 512 moves to the next exponent
    STATIC_REQUIRE(pack_rgb9e5(LinSRGB{0.9995F, 0.F, 0.F}) == (256U | 16U << 27));

    // The largest value fits, anything above clamps to it
    constexpr LinSRGB top = unpack_rgb9e5<LinSRGB>(pack_rgb9e5(LinSRGB{1e6F, 0.F, 0.F}));
    STATIC_REQUIRE(top.red() == 65408.F);

    // Channels keep precision relative to the largest one
    const LinSRGB color{4.F, 1.F, 0.25F, 0.5F};
    const LinSRGB back = unpack_rgb9e5<LinSRGB>(pack_rgb9e5(color));
    CHECK_THAT(back.red(), WithinAbs(4., 0x1p-7));
    CHECK_THAT(back.green(), WithinAbs(1., 0x1p-7));
    CHECK_THAT(back.blue(), WithinAbs(0.25, 0x1p-7));
    CHECK(back.alpha() == 1.F);
}

TEST_CASE("RGBM stores a multiplier in alpha", "[colors][packed]")
{
    using Bytes = std::array<std::uint8_t, 4>;

    // The brightest channel at the range takes the whole multiplier
    STATIC_REQUIRE(pack_rgbm(LinSRGB{6.F, 3.F, 0.F}) == Bytes{255, 128, 0, 255});
    STATIC_REQUIRE(pack_rgbm(LinSRGB{2.F, 1.F, 0.F}, 2.F) == Bytes{255, 128, 0, 255});
    // Black keeps one level, so that it divides; above the range clips
    STATIC_REQUIRE(pack_rgbm(LinSRGB{0.F, 0.F, 0.F}) == Bytes{0, 0, 0, 1});
    STATIC_REQUIRE(pack_rgbm(LinSRGB{12.F, 0.F, 0.F}) == Bytes{255, 0, 0, 255});
    constexpr LinSRGB clipped = unpack_rgbm<LinSRGB>(Bytes{255, 0, 0, 255});
    STATIC_REQUIRE(clipped.red() == 6.F);
    STATIC_REQUIRE(clipped.alpha() == 1.F);

    // The multiplier rounds up to a byte, so dim colors keep 8 bits
    const LinSRGB color{0.6F, 0.3F, 0.1F, 0.5F};
    const Bytes bytes = pack_rgbm(color);
    CHECK(bytes[3] == 26);
    const LinSRGB back = unpack_rgbm<LinSRGB>(bytes);
    CHECK_THAT(back.red(), WithinAbs(0.6, 2e-3));
    CHECK_THAT(back.green(), WithinAbs(0.3, 2e-3));
    CHECK_THAT(back.blue(), WithinAbs(0.1, 2e-3));
    CHECK(back.alpha() == 1.F);
}

namespace
{

/**
 * @brief Checks the channels of @p color against expected OKLab values.
 * @param[in] color The color to check
 * @param[in] l Expected lightness
 * @param[in] a Expected a
 * @param[in] b Expected b
 */
void check_oklab(const OKLab& color, const double l, const double a, const double b)
{
    CHECK_THAT(color.lightness(), WithinAbs(l, 1e-6));
    CHECK_THAT(color.a(), WithinAbs(a, 1e-6));
    CHECK_THAT(color.b(), WithinAbs(b, 1e-6));
}
} // namespace

TEST_CASE("OKLab matches the CSS Color 4 reference", "[colors][oklab]")
{

    STATIC_REQUIRE(OKLab::TYPE == "OKLab");
    check_oklab(convert<OKLab>(LinSRGB{1.F, 1.F, 1.F}), 1., 0., 0.);
    check_oklab(convert<OKLab>(LinSRGB{1.F, 0.F, 0.F}), 0.62795536, 0.22486307, 0.12584628);
    check_oklab(convert<OKLab>(LinSRGB{0.F, 1.F, 0.F}), 0.86643962, -0.23388758, 0.17949845);
    check_oklab(convert<OKLab>(from_hex(0x00'00'FF)), 0.45201372, -0.03245698, -0.31152817);
    check_oklab(convert<OKLab>(from_hex(0xFF'FF'00)), 0.96798273, -0.07136908, 0.19856972);

    // Grays have no chroma, and alpha passes through
    const OKLab gray = convert<OKLab>(SRGB{0.5F, 0.5F, 0.5F, 0.25F});
    CHECK_THAT(gray.a(), WithinAbs(0., 1e-6));
    CHECK_THAT(gray.b(), WithinAbs(0., 1e-6));
    CHECK(gray.alpha() == 0.25F);

    // Unclamped: HDR light is brighter than white
    CHECK(convert<OKLab>(LinSRGB{4.F, 4.F, 4.F}).lightness() > 1.F);
}

TEST_CASE("OKLCH is the polar form of OKLab", "[colors][oklab]")
{

    STATIC_REQUIRE(OKLCH::TYPE == "OKLCH");
    STATIC_REQUIRE(OKLCH{0.5F, -1.F, 370.F} == OKLCH{0.5F, 0.F, 10.F});

    const OKLCH red = convert<OKLCH>(LinSRGB{1.F, 0.F, 0.F});
    CHECK_THAT(red.lightness(), WithinAbs(0.62795536, 1e-6));
    CHECK_THAT(red.chroma(), WithinAbs(0.25768330, 1e-6));
    CHECK_THAT(red.hue(), WithinAbs(29.233880, 1e-4));

    // Blue's hue is past 180 degrees, so it comes out wrapped, not negative
    CHECK_THAT(convert<OKLCH>(LinSRGB{0.F, 0.F, 1.F}).hue(), WithinAbs(264.052023, 1e-4));
}

TEST_CASE("OKLab and OKLCH round-trip through the tree", "[colors][oklab]")
{

    for (const SRGB color : {from_hex(0x33'99'CC), from_hex(0xE0'40'10), SRGB{0.F, 0.F, 0.F}})
    {
        const SRGB viaLab = convert<SRGB>(convert<OKLab>(color));
        const SRGB viaLch = convert<SRGB>(convert<OKLCH>(color));
        CHECK_THAT(viaLab.red(), WithinAbs(color.red(), 1e-6));
        CHECK_THAT(viaLab.blue(), WithinAbs(color.blue(), 1e-6));
        CHECK_THAT(viaLch.green(), WithinAbs(color.green(), 1e-6));
    }

    // Wide-gamut and HDR colors survive too, since OKLab is unclamped
    const LinDisplayP3 p3Red{1.F, 0.F, 0.F};
    const LinDisplayP3 back = convert<LinDisplayP3>(convert<OKLCH>(p3Red));
    CHECK_THAT(back.red(), WithinAbs(1., 1e-6));
    CHECK_THAT(back.green(), WithinAbs(0., 1e-6));

    STATIC_REQUIRE(ConvertibleTo<OKLCH, HSV>);
}

TEST_CASE("Operations work in OKLab and OKLCH", "[colors][oklab]")
{

    // ΔE_OK: black to white is 1
    CHECK_THAT(euclidean<OKLab>(SRGB{0.F, 0.F, 0.F}, SRGB{1.F, 1.F, 1.F}), WithinAbs(1., 1e-6));

    // lighten in OKLCH moves halfway to white, chroma shrinking by half too
    STATIC_REQUIRE(lighten<OKLCH>(OKLCH{0.5F, 0.1F, 200.F}, 0.5F) == OKLCH{0.75F, 0.05F, 200.F});
    STATIC_REQUIRE(darken<OKLCH>(OKLCH{0.5F, 0.1F, 200.F}, 0.5F) == OKLCH{0.25F, 0.05F, 200.F});
    STATIC_REQUIRE(lighten<OKLab>(OKLab{0.5F, 0.1F, -0.2F}, 0.5F) == OKLab{0.75F, 0.05F, -0.1F});

    // mix in OKLab: the midpoint of black and white is perceived middle gray
    const SRGB middle = mix<OKLab>(SRGB{0.F, 0.F, 0.F}, SRGB{1.F, 1.F, 1.F}, 0.5F);
    CHECK_THAT(convert<OKLab>(middle).lightness(), WithinAbs(0.5, 1e-6));

    // Linear operations default to LinSRGB for OKLab colors
    STATIC_REQUIRE(std::is_same_v<LinearSpaceOf<OKLCH>::type, LinSRGB>);
}

TEST_CASE("lighten and darken default to OKLCH", "[colors][operations]")
{

    // Equal amounts give equal perceived steps, whatever the hue: in HSL,
    // yellow and blue start at the same lightness but look very different
    const SRGB yellow   = from_hex(0xFF'FF'00);
    const SRGB blue     = from_hex(0x00'00'FF);
    const float yellowL = convert<OKLCH>(yellow).lightness();
    const float blueL   = convert<OKLCH>(blue).lightness();
    CHECK_THAT(convert<OKLCH>(darken(yellow, 0.5F)).lightness(), WithinAbs(yellowL * 0.5, 1e-6));
    CHECK_THAT(convert<OKLCH>(darken(blue, 0.5F)).lightness(), WithinAbs(blueL * 0.5, 1e-6));

    // The hue is kept, and 1 reaches exactly white or black
    const SRGB red = from_hex(0xFF'00'00);
    CHECK_THAT(convert<OKLCH>(darken(red, 0.3F)).hue(), WithinAbs(convert<OKLCH>(red).hue(), 1e-4));
    CHECK(to_rgba(lighten(red, 1.F)) == 0xFF'FF'FF'FF);
    CHECK(to_rgba(darken(red, 1.F)) == 0x00'00'00'FF);
    CHECK(to_rgba(lighten(red, 0.F)) == to_rgba(red));

    // The result keeps the input's type and alpha
    const SRGB faded = lighten(SRGB{1.F, 0.F, 0.F, 0.5F}, 0.25F);
    CHECK(faded.alpha() == 0.5F);
}

TEST_CASE("euclidean defaults to OKLab", "[colors][distance]")
{

    const SRGB red  = from_hex(0xFF'00'00);
    const SRGB blue = from_hex(0x00'00'FF);
    CHECK(euclidean(red, blue) == euclidean<OKLab>(red, blue));
    CHECK_THAT(euclidean(SRGB{0.F, 0.F, 0.F}, SRGB{1.F, 1.F, 1.F}), WithinAbs(1., 1e-6));

    // ΔE_OK follows the eye: in SRGB, these two pairs are the same distance
    // apart, but the dark blues look further apart than the light greens
    const float darkBlues   = euclidean(SRGB{0.F, 0.F, 0.2F}, SRGB{0.F, 0.F, 0.3F});
    const float lightGreens = euclidean(SRGB{0.8F, 1.F, 0.8F}, SRGB{0.8F, 1.F, 0.7F});
    CHECK_THAT(euclidean<SRGB>(SRGB{0.F, 0.F, 0.2F}, SRGB{0.F, 0.F, 0.3F}),
               WithinAbs(euclidean<SRGB>(SRGB{0.8F, 1.F, 0.8F}, SRGB{0.8F, 1.F, 0.7F}), 1e-6));
    CHECK(darkBlues > lightGreens);
}

namespace
{

template <typename Space>
concept CanMixHueIn = requires(SRGB color) { mix<Space>(color, color, 0.5F, HueMode::longer); };

template <typename Color>
concept CanMixHueByDefault = requires(Color color) { mix(color, color, 0.5F, HueMode::longer); };

template <typename From, typename To>
concept MixableHueTogether =
    requires(From from, To to) { mix<HSL>(from, to, 0.5F, HueMode::shorter); };

/**
 * @brief The hue halfway from @p from to @p to in HSL, along @p mode.
 * @param[in] from The first hue
 * @param[in] to The second hue
 * @param[in] mode The arc to follow
 * @return The hue of the midpoint.
 */
constexpr float midpoint_hue(const float from, const float to, const HueMode mode)
{
    return mix<HSL>(HSL{from, 1.F, 0.5F}, HSL{to, 1.F, 0.5F}, 0.5F, mode).hue();
}
} // namespace

TEST_CASE("HueMode picks the arc of the hue circle", "[colors][hue]")
{
    // From 350 to 10 degrees: 20 degrees through 0, or 340 through 180
    STATIC_REQUIRE(midpoint_hue(350.F, 10.F, HueMode::shorter) == 0.F);
    STATIC_REQUIRE(midpoint_hue(350.F, 10.F, HueMode::longer) == 180.F);
    STATIC_REQUIRE(midpoint_hue(350.F, 10.F, HueMode::increasing) == 0.F);
    STATIC_REQUIRE(midpoint_hue(350.F, 10.F, HueMode::decreasing) == 180.F);

    // The other way round
    STATIC_REQUIRE(midpoint_hue(10.F, 350.F, HueMode::shorter) == 0.F);
    STATIC_REQUIRE(midpoint_hue(10.F, 350.F, HueMode::longer) == 180.F);
    STATIC_REQUIRE(midpoint_hue(10.F, 350.F, HueMode::increasing) == 180.F);
    STATIC_REQUIRE(midpoint_hue(10.F, 350.F, HueMode::decreasing) == 0.F);

    // Without a wrap, increasing and decreasing differ from the arcs
    STATIC_REQUIRE(midpoint_hue(60.F, 120.F, HueMode::shorter) == 90.F);
    STATIC_REQUIRE(midpoint_hue(60.F, 120.F, HueMode::longer) == 270.F);
    STATIC_REQUIRE(midpoint_hue(60.F, 120.F, HueMode::increasing) == 90.F);
    STATIC_REQUIRE(midpoint_hue(60.F, 120.F, HueMode::decreasing) == 270.F);

    // Equal hues: the longer arc is a full turn
    STATIC_REQUIRE(midpoint_hue(90.F, 90.F, HueMode::longer) == 270.F);
    STATIC_REQUIRE(midpoint_hue(90.F, 90.F, HueMode::shorter) == 90.F);

    // Without a mode, the shorter arc
    STATIC_REQUIRE(mix<HSL>(HSL{350.F, 1.F, 0.5F}, HSL{10.F, 1.F, 0.5F}, 0.5F).hue() == 0.F);
}

TEST_CASE("Gray colors take the hue of the other color", "[colors][hue]")
{

    // HSL: saturation 0 is gray, whatever its stored hue
    constexpr HSL gray{120.F, 0.F, 0.5F};
    constexpr HSL blue{240.F, 1.F, 0.5F};
    STATIC_REQUIRE(mix<HSL>(gray, blue, 0.25F).hue() == 240.F);
    // As in CSS, the hue is filled in before the arc is picked: both ends at
    // 240 degrees, so the longer arc is a full turn, 240 + 0.75 * 360
    STATIC_REQUIRE(mix<HSL>(blue, gray, 0.75F, HueMode::longer).hue() == 150.F);
    STATIC_REQUIRE(mix<HSL>(gray, HSL{60.F, 0.F, 1.F}, 0.5F).hue() == 0.F);
    STATIC_REQUIRE(mix<HSV>(HSV{0.F, 0.F, 1.F}, HSV{200.F, 1.F, 1.F}, 0.5F).hue() == 200.F);

    // OKLCH: white converted from sRGB has float noise in its chroma, and
    // still counts as gray
    const OKLCH white = convert<OKLCH>(SRGB{1.F, 1.F, 1.F});
    const OKLCH red   = convert<OKLCH>(SRGB{1.F, 0.F, 0.F});
    CHECK(white.chroma() < 1e-4F);
    CHECK_THAT(mix<OKLCH>(white, red, 0.5F).hue(), WithinAbs(red.hue(), 1e-4));
}

TEST_CASE("mix with a HueMode needs a space with a hue", "[colors][hue]")
{

    STATIC_REQUIRE(CanMixHueIn<HSL>);
    STATIC_REQUIRE(CanMixHueIn<HSV>);
    STATIC_REQUIRE(CanMixHueIn<OKLCH>);
    STATIC_REQUIRE_FALSE(CanMixHueIn<OKLab>);
    STATIC_REQUIRE_FALSE(CanMixHueIn<LinSRGB>);

    // The default space is linear light, which has no hue
    STATIC_REQUIRE_FALSE(CanMixHueByDefault<SRGB>);
    STATIC_REQUIRE_FALSE(CanMixHueByDefault<OKLCH>);
    STATIC_REQUIRE(MixableHueTogether<SRGB, SRGB>);
    STATIC_REQUIRE_FALSE(MixableHueTogether<SRGB, HSL>);

    // Red to blue the long way passes through green, the short way through magenta
    const SRGB red       = from_hex(0xFF'00'00);
    const SRGB blue      = from_hex(0x00'00'FF);
    const OKLCH longWay  = convert<OKLCH>(mix<OKLCH>(red, blue, 0.5F, HueMode::longer));
    const OKLCH shortWay = convert<OKLCH>(mix<OKLCH>(red, blue, 0.5F));
    CHECK(longWay.hue() > 90.F);
    CHECK(longWay.hue() < 180.F);
    CHECK(shortWay.hue() > 270.F);
    CHECK(mix(red, blue, 0.5F, HueMode::shorter, in<OKLCH>) == mix<OKLCH>(red, blue, 0.5F));
}

namespace
{
template <typename Space>
concept CanSaturateIn = requires(SRGB color) { saturate<Space>(color, 0.5F); };

template <typename Space>
concept CanDesaturateIn = requires(SRGB color) { desaturate<Space>(color, 0.5F); };

template <typename Color>
concept Invertible = requires(Color color) { invert(color); };
} // namespace

TEST_CASE("saturate and desaturate in HSL move toward full or gray", "[colors][operations]")
{

    STATIC_REQUIRE(saturate<HSL>(HSL{30.F, 0.5F, 0.4F, 0.5F}, 0.5F)
                   == HSL{30.F, 0.75F, 0.4F, 0.5F});
    STATIC_REQUIRE(desaturate<HSL>(HSL{30.F, 0.5F, 0.4F}, 0.5F) == HSL{30.F, 0.25F, 0.4F});
    STATIC_REQUIRE(saturate<HSL>(HSL{30.F, 0.5F, 0.4F}, 2.F) == HSL{30.F, 1.F, 0.4F});
    STATIC_REQUIRE(desaturate<HSL>(HSL{30.F, 0.5F, 0.4F}, -1.F) == HSL{30.F, 0.5F, 0.4F});
    STATIC_REQUIRE(saturate<HSV>(HSV{30.F, 0.F, 0.8F}, 1.F) == HSV{30.F, 1.F, 0.8F});

    // Other color types go through HSL and come back
    const SRGB muted = desaturate<HSL>(SRGB{1.F, 0.F, 0.F}, 1.F);
    CHECK_THAT(muted.red(), WithinAbs(0.5, 1e-6));
    CHECK_THAT(muted.blue(), WithinAbs(0.5, 1e-6));
}

TEST_CASE("saturate and desaturate default to scaling OKLCH chroma", "[colors][operations]")
{

    // Chroma has no maximum, so saturate scales it by 1 + amount, with no cap
    STATIC_REQUIRE(saturate(OKLCH{0.6F, 0.1F, 40.F, 0.5F}, 0.5F) == OKLCH{0.6F, 0.15F, 40.F, 0.5F});
    STATIC_REQUIRE(saturate(OKLCH{0.6F, 0.1F, 40.F}, 2.F) == OKLCH{0.6F, 0.3F, 40.F});
    STATIC_REQUIRE(saturate(OKLCH{0.6F, 0.1F, 40.F}, -1.F) == OKLCH{0.6F, 0.1F, 40.F});
    STATIC_REQUIRE(desaturate(OKLCH{0.6F, 0.2F, 40.F}, 0.5F) == OKLCH{0.6F, 0.1F, 40.F});
    STATIC_REQUIRE(desaturate(OKLCH{0.6F, 0.2F, 40.F}, 2.F) == OKLCH{0.6F, 0.F, 40.F});

    STATIC_REQUIRE(CanSaturateIn<OKLCH>);
    STATIC_REQUIRE(CanDesaturateIn<OKLCH>);
    STATIC_REQUIRE_FALSE(CanSaturateIn<LinSRGB>);

    // The perceived lightness and hue are kept through other color types
    const SRGB coral   = from_hex(0xC0'70'60);
    const OKLCH before = convert<OKLCH>(coral);
    const OKLCH after  = convert<OKLCH>(saturate(coral, 0.25F));
    CHECK_THAT(after.lightness(), WithinAbs(before.lightness(), 1e-6));
    CHECK_THAT(after.hue(), WithinAbs(before.hue(), 1e-4));
    CHECK_THAT(after.chroma(), WithinRel(before.chroma() * 1.25F, 1e-5F));
}

TEST_CASE("grayscale keeps the perceived lightness", "[colors][operations]")
{

    STATIC_REQUIRE(grayscale(OKLCH{0.7F, 0.15F, 100.F, 0.5F}) == OKLCH{0.7F, 0.F, 100.F, 0.5F});

    // Yellow and blue have the same HSL lightness, but not the same gray
    const SRGB yellow    = from_hex(0xFF'FF'00);
    const SRGB blue      = from_hex(0x00'00'FF);
    const SRGB lightGray = grayscale(yellow);
    const SRGB darkGray  = grayscale(blue);
    CHECK_THAT(lightGray.red(), WithinAbs(lightGray.blue(), 1e-5));
    CHECK_THAT(convert<OKLCH>(lightGray).lightness(),
               WithinAbs(convert<OKLCH>(yellow).lightness(), 1e-6));
    CHECK(lightGray.red() > darkGray.red());
    CHECK(grayscale<HSL>(yellow) == grayscale<HSL>(blue));
}

TEST_CASE("rotate_hue and complement turn the hue", "[colors][operations]")
{

    STATIC_REQUIRE(rotate_hue(OKLCH{0.5F, 0.1F, 350.F}, 20.F) == OKLCH{0.5F, 0.1F, 10.F});
    STATIC_REQUIRE(rotate_hue(OKLCH{0.5F, 0.1F, 10.F}, -20.F) == OKLCH{0.5F, 0.1F, 350.F});
    STATIC_REQUIRE(complement(OKLCH{0.5F, 0.1F, 30.F, 0.25F}) == OKLCH{0.5F, 0.1F, 210.F, 0.25F});
    STATIC_REQUIRE(rotate_hue<HSL>(HSL{0.F, 1.F, 0.5F}, 120.F) == HSL{120.F, 1.F, 0.5F});
    STATIC_REQUIRE(complement<HSV>(SRGB{1.F, 0.F, 0.F}) == SRGB{0.F, 1.F, 1.F});

    // In OKLCH a full turn comes back, and the perceived lightness never moves
    const SRGB coral  = from_hex(0xFF'7F'50);
    const SRGB around = rotate_hue(coral, 360.F);
    CHECK_THAT(around.green(), WithinAbs(coral.green(), 1e-6));
    const OKLCH turned = convert<OKLCH>(rotate_hue(convert<OKLCH>(coral), 90.F));
    CHECK_THAT(turned.lightness(), WithinAbs(convert<OKLCH>(coral).lightness(), 1e-6));
}

TEST_CASE("invert flips encoded RGB channels and keeps alpha", "[colors][operations]")
{

    STATIC_REQUIRE(invert(SRGB{1.F, 0.25F, 0.F, 0.5F}) == SRGB{0.F, 0.75F, 1.F, 0.5F});
    STATIC_REQUIRE(invert(SRGB{0.5F, 0.5F, 0.5F}) == SRGB{0.5F, 0.5F, 0.5F});
    STATIC_REQUIRE(invert(invert(DisplayP3{0.25F, 0.5F, 0.875F}))
                   == DisplayP3{0.25F, 0.5F, 0.875F});

    STATIC_REQUIRE(Invertible<DisplayP3>);
    STATIC_REQUIRE_FALSE(Invertible<LinSRGB>);
    STATIC_REQUIRE_FALSE(Invertible<HSL>);
}

namespace
{

/**
 * @brief Checks the channels of @p color against expected CIELab values.
 * @param[in] color The color to check
 * @param[in] l Expected lightness
 * @param[in] a Expected a*
 * @param[in] b Expected b*
 */
void check_cielab(const CIELab& color, const double l, const double a, const double b)
{
    CHECK_THAT(color.lightness(), WithinAbs(l, 1e-5));
    CHECK_THAT(color.a(), WithinAbs(a, 1e-5));
    CHECK_THAT(color.b(), WithinAbs(b, 1e-5));
}
} // namespace

TEST_CASE("CIELab matches CSS lab(), relative to D50", "[colors][cielab]")
{

    STATIC_REQUIRE(CIELab::TYPE == "CIELab");
    check_cielab(convert<CIELab>(SRGB{1.F, 1.F, 1.F}), 100., 0., 0.);
    check_cielab(convert<CIELab>(SRGB{1.F, 0.F, 0.F}), 54.290541, 80.804928, 69.890965);
    check_cielab(convert<CIELab>(SRGB{0.F, 1.F, 0.F}), 87.818534, -79.271061, 80.994581);
    check_cielab(convert<CIELab>(SRGB{0.F, 0.F, 1.F}), 29.568302, 68.287365, -112.029710);
    check_cielab(convert<CIELab>(SRGB{0.5F, 0.5F, 0.5F}), 53.388965, 0., 0.);

    // Near black, the linear segment takes over from the cube root
    check_cielab(convert<CIELab>(SRGB{}), 0., 0., 0.);
    CHECK(convert<CIELab>(SRGB{0.5F, 0.5F, 0.5F, 0.25F}).alpha() == 0.25F);
}

TEST_CASE("CIELCH is the polar form of CIELab", "[colors][cielab]")
{

    STATIC_REQUIRE(CIELCH::TYPE == "CIELCH");
    STATIC_REQUIRE(CIELCH{50.F, -1.F, -10.F} == CIELCH{50.F, 0.F, 350.F});

    const CIELCH red = convert<CIELCH>(SRGB{1.F, 0.F, 0.F});
    CHECK_THAT(red.lightness(), WithinAbs(54.290541, 1e-5));
    CHECK_THAT(red.chroma(), WithinAbs(106.837182, 1e-5));
    CHECK_THAT(red.hue(), WithinAbs(40.857657, 1e-5));
    // One float step is about 3e-5 at 301 degrees
    CHECK_THAT(convert<CIELCH>(SRGB{0.F, 0.F, 1.F}).hue(), WithinAbs(301.364268, 3e-5));
}

TEST_CASE("CIELab and CIELCH round-trip through the tree", "[colors][cielab]")
{

    for (const SRGB color : {from_hex(0x33'99'CC), from_hex(0xE0'40'10), from_hex(0x01'02'03)})
    {
        const SRGB viaLab = convert<SRGB>(convert<CIELab>(color));
        const SRGB viaLch = convert<SRGB>(convert<CIELCH>(color));
        CHECK_THAT(viaLab.red(), WithinAbs(color.red(), 1e-5));
        CHECK_THAT(viaLab.green(), WithinAbs(color.green(), 1e-5));
        CHECK_THAT(viaLab.blue(), WithinAbs(color.blue(), 1e-5));
        CHECK_THAT(viaLch.green(), WithinAbs(color.green(), 1e-5));
    }

    // Unclamped, so HDR light and wide gamuts survive
    const LinDisplayP3 back = convert<LinDisplayP3>(convert<CIELab>(LinDisplayP3{2.F, 0.F, 0.F}));
    CHECK_THAT(back.red(), WithinAbs(2., 1e-5));
    CHECK_THAT(back.green(), WithinAbs(0., 1e-5));
    CHECK(convert<CIELab>(LinSRGB{4.F, 4.F, 4.F}).lightness() > 100.F);

    STATIC_REQUIRE(ConvertibleTo<CIELCH, OKLCH>);
}

TEST_CASE("de_76 is the Euclidean distance in CIELab", "[colors][distance]")
{

    const SRGB red  = from_hex(0xFF'00'00);
    const SRGB blue = from_hex(0x00'00'FF);
    CHECK_THAT(de_76(red, blue), WithinAbs(184.019049, 1e-5));
    CHECK(de_76(red, blue) == euclidean<CIELab>(red, blue));
    CHECK_THAT(de_76(SRGB{0.F, 0.F, 0.F}, SRGB{1.F, 1.F, 1.F}), WithinAbs(100., 1e-6));
    CHECK_THAT(de_76(CIELab{50.F, 0.F, 0.F}, CIELab{53.F, 4.F, 0.F}), WithinAbs(5., 1e-6));
    CHECK(de_76(red, red.opacity(0.F)) == 0.F);
}

TEST_CASE("de_94 weights chroma and hue by the reference", "[colors][distance]")
{

    // Lightness counts half in textiles
    const CIELab gray{50.F, 0.F, 0.F};
    CHECK_THAT(de_94(gray, CIELab{60.F, 0.F, 0.F}), WithinAbs(10., 1e-5));
    CHECK_THAT(de_94(gray, CIELab{60.F, 0.F, 0.F}, CIE94Application::textiles),
               WithinAbs(5., 1e-5));

    // Only the reference's chroma scales the difference, so the order matters
    const CIELab saturated{50.F, 10.F, 0.F};
    CHECK_THAT(de_94(gray, saturated), WithinAbs(10., 1e-5));
    CHECK_THAT(de_94(saturated, gray), WithinAbs(10. / 1.45, 1e-5));

    const CIELab blue1{50.F, 2.6772F, -79.7751F};
    const CIELab blue2{50.F, 0.F, -82.7485F};
    CHECK_THAT(de_94(blue1, blue2), WithinAbs(1.395039, 1e-5));
    CHECK_THAT(de_94(blue2, blue1), WithinAbs(1.365285, 1e-5));
    CHECK_THAT(de_94(blue1, blue2, CIE94Application::textiles), WithinAbs(1.423046, 1e-5));
    CHECK_THAT(de_94(from_hex(0xFF'00'00), from_hex(0x00'00'FF)), WithinAbs(73.826776, 1e-5));
    CHECK_THAT(de_94(from_hex(0xFF'00'00), from_hex(0x00'00'FF)), WithinAbs(73.826776, 1e-5));
}

TEST_CASE("de_2000 matches the Sharma reference data", "[colors][distance]")
{

    struct Pair
    {
        CIELab _color1;   ///< First color of the pair.
        CIELab _color2;   ///< Second color of the pair.
        double _expected; ///< ΔE00 published by Sharma, Wu and Dalal.
    };

    // From "The CIEDE2000 Color-Difference Formula" (2005), table 1: the
    // pairs exercise the mean hue across 0°, grays and near-black colors
    const std::array pairs = {
        Pair{{50.F, 2.6772F, -79.7751F}, {50.F, 0.F, -82.7485F}, 2.0425},
        Pair{{50.F, 0.F, 0.F}, {50.F, -1.F, 2.F}, 2.3669},
        Pair{{50.F, 2.49F, -0.001F}, {50.F, -2.49F, 0.0009F}, 7.1792},
        Pair{{50.F, 2.49F, -0.001F}, {50.F, -2.49F, 0.0011F}, 7.2195},
        Pair{{50.F, 2.5F, 0.F}, {73.F, 25.F, -18.F}, 27.1492},
        Pair{{60.2574F, -34.0099F, 36.2677F}, {60.4626F, -34.1751F, 39.4387F}, 1.2644},
        Pair{{2.0776F, 0.0795F, -1.135F}, {0.9033F, -0.0636F, -0.5514F}, 0.9082},
    };
    for (const auto& [color1, color2, expected] : pairs)
    {
        CHECK_THAT(de_2000(color1, color2), WithinAbs(expected, 1e-4));
        CHECK_THAT(de_2000(color2, color1), WithinAbs(expected, 1e-4));
    }

    // It converts any color, and ignores alpha
    const SRGB red = from_hex(0xFF'00'00);
    CHECK_THAT(de_2000(red, from_hex(0x00'00'FF)), WithinAbs(55.799773, 1e-5));
    CHECK(de_2000(red, red.opacity(0.5F)) == 0.F);
}

namespace
{
/** @brief A random bit generator that replays a fixed sequence, for exact results. */
struct SequenceGenerator
{
    /** @brief The type of the generated values. */
    using result_type = std::uint32_t;

    std::array<std::uint32_t, 3> _values{}; ///< The outputs, replayed in order.
    std::size_t _next = 0;                  ///< Index of the next output.

    /**
     * @brief The smallest value the generator returns.
     * @return 0.
     */
    static constexpr result_type min() { return 0; }

    /**
     * @brief The largest value the generator returns.
     * @return 2^32 - 1.
     */
    static constexpr result_type max() { return 0xFF'FF'FF'FFU; }

    /**
     * @brief Return the next value of the sequence, wrapping at its end.
     * @return The next value.
     */
    constexpr result_type operator()() { return _values[_next++ % _values.size()]; }
};

/**
 * @brief Draw a random SRGB color from a fixed sequence.
 * @param[in] values The three outputs the generator returns
 * @return The random color.
 */
constexpr SRGB random_from(const std::array<std::uint32_t, 3> values)
{
    SequenceGenerator generator{values};
    return random_color(generator);
}

/**
 * @brief Draw a random HSL hue for @p color from a single output.
 * @param[in] color The color whose hue to replace
 * @param[in] value The output the generator returns
 * @return The color with the drawn hue.
 */
constexpr HSL random_hue_from(const HSL& color, const std::uint32_t value)
{
    SequenceGenerator generator{{value, value, value}};
    return random_hue<HSL>(color, generator);
}
} // namespace

TEST_CASE("RandomBitGenerator takes generators with a power-of-two range", "[colors][random]")
{

    STATIC_REQUIRE(RandomBitGenerator<std::mt19937>);
    STATIC_REQUIRE(RandomBitGenerator<std::mt19937_64>);
    STATIC_REQUIRE(RandomBitGenerator<std::ranlux24>);
    STATIC_REQUIRE(RandomBitGenerator<std::ranlux48>);
    STATIC_REQUIRE(RandomBitGenerator<SequenceGenerator>);
    STATIC_REQUIRE_FALSE(RandomBitGenerator<std::minstd_rand>);
    STATIC_REQUIRE_FALSE(RandomBitGenerator<std::knuth_b>);
}

TEST_CASE("random_color scales the low 24 bits of each output", "[colors][random]")
{
    STATIC_REQUIRE(random_from({0U, 0x80'00'00U, 0xFF'FF'FFU}) == SRGB{0.F, 0.5F, 1.F - 0x1p-24F});

    // The high bits are ignored, and the channels take the draws in order
    STATIC_REQUIRE(random_from({0xAB'40'00'00U, 0xFF'00'00'00U, 0x01'C0'00'00U})
                   == SRGB{0.25F, 0.F, 0.75F});
}

TEST_CASE("random_color gives the same colors on every standard library", "[colors][random]")
{

    // The default-seeded std::mt19937 sequence is fixed by the standard
    std::mt19937 generator;
    CHECK(random_color(generator)
          == SRGB{0x91'BB'5C * 0x1p-24F, 0xAE'9E'F6 * 0x1p-24F, 0xE1'FA'EE * 0x1p-24F});

    // It advanced by three outputs
    CHECK(generator() == 3'586'334'585U);
}

TEST_CASE("random_color draws opaque colors in the given space", "[colors][random]")
{

    std::mt19937 generator{42U};
    std::mt19937 replay{42U};
    for (std::int32_t i = 0; i < 1000; ++i)
    {
        const DisplayP3 color = random_color<DisplayP3>(generator);
        for (const float channel : {color.red(), color.green(), color.blue()})
        {
            CHECK(channel >= 0.F);
            CHECK(channel < 1.F);
        }
        CHECK(color.alpha() == 1.F);

        // The same seed draws the same colors
        CHECK(random_color<DisplayP3>(replay) == color);
    }
}

TEST_CASE("random_hue replaces the hue and keeps the rest", "[colors][random]")
{

    STATIC_REQUIRE(random_hue_from(HSL{300.F, 0.8F, 0.4F, 0.5F}, 0x40'00'00U)
                   == HSL{90.F, 0.8F, 0.4F, 0.5F});
    STATIC_REQUIRE(random_hue_from(HSL{300.F, 0.8F, 0.4F}, 0U) == HSL{0.F, 0.8F, 0.4F});

    // OKLCH keeps the perceived lightness and chroma
    const OKLCH base{0.7F, 0.1F, 40.F, 0.25F};
    std::mt19937 generator{7U};
    for (std::int32_t i = 0; i < 100; ++i)
    {
        const OKLCH color = random_hue(base, generator);
        CHECK(color.lightness() == base.lightness());
        CHECK(color.chroma() == base.chroma());
        CHECK(color.alpha() == base.alpha());
        CHECK(color.hue() >= 0.F);
        CHECK(color.hue() < 360.F);
    }

    // OKLCH is the default, and in<> picks the space like the template argument
    std::mt19937 first{7U};
    std::mt19937 second{7U};
    const SRGB coral = from_hex(0xFF'7F'50);
    CHECK(random_hue(coral, first) == random_hue<OKLCH>(coral, second));
    CHECK(random_hue(coral, first, in<HSL>) == random_hue<HSL>(coral, second));

    // Gray colors have no hue and stay gray
    const SRGB gray{0.5F, 0.5F, 0.5F};
    const SRGB drawn = random_hue(gray, first);
    CHECK_THAT(drawn.red(), WithinAbs(0.5, 1e-5));
    CHECK_THAT(drawn.green(), WithinAbs(0.5, 1e-5));
    CHECK_THAT(drawn.blue(), WithinAbs(0.5, 1e-5));
}
} // namespace aest::colors::tests
