/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Packing.test.cpp
 * @brief Unit tests for `aest.math:packing`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
namespace
{
constexpr float NAN_F      = std::numeric_limits<float>::quiet_NaN(); ///< A NaN.
constexpr float INFINITY_F = std::numeric_limits<float>::infinity();  ///< Positive infinity.

/**
 * @brief Whether pack_unorm() packs arguments of types @p G into @p U.
 * @tparam U The integer type
 * @tparam G The argument types: a value, or its components
 */
template <typename U, typename... G>
concept HasPackUnorm = requires(const G&... x) { pack_unorm<U>(x...); };

/**
 * @brief Whether pack_half() accepts arguments of types @p G.
 * @tparam G The argument types: a value, or its components
 */
template <typename... G>
concept HasPackHalf = requires(const G&... x) { pack_half(x...); };

/**
 * @brief Whether pack_unorm4x8() accepts arguments of types @p V.
 * @tparam V The argument types: a vector, or its components
 */
template <typename... V>
concept HasPackUnorm4x8 = requires(const V&... x) { pack_unorm4x8(x...); };
} // namespace

TEST_CASE("the packing functions take the types they can hold", "[math][packing]")
{
    // The integer must have fewer bits than the significand
    STATIC_REQUIRE(HasPackUnorm<std::uint16_t, float>);
    STATIC_REQUIRE(HasPackUnorm<std::uint8_t, Vec4<float>>);
    STATIC_REQUIRE(!HasPackUnorm<std::uint32_t, float>);
    STATIC_REQUIRE(HasPackUnorm<std::uint32_t, double>);
    STATIC_REQUIRE(!HasPackUnorm<std::int8_t, float>);
    STATIC_REQUIRE(!HasPackUnorm<bool, float>);

    STATIC_REQUIRE(HasPackHalf<float>);
    STATIC_REQUIRE(HasPackHalf<Vec3<float>>);
    STATIC_REQUIRE(!HasPackHalf<double>);

    STATIC_REQUIRE(HasPackUnorm4x8<Vec4<float>>);
    STATIC_REQUIRE(!HasPackUnorm4x8<Vec4<double>>);
    STATIC_REQUIRE(!HasPackUnorm4x8<Vec3<float>>);

    STATIC_REQUIRE(
        std::is_same_v<decltype(pack_snorm<std::int16_t>(Vec2<float>{})), Vec2<std::int16_t>>);
    STATIC_REQUIRE(std::is_same_v<decltype(unpack_unorm(Vec2<std::uint8_t>{})), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(unpack_unorm<double>(std::uint32_t{})), double>);
}

TEST_CASE("pack_unorm and pack_snorm quantize per component", "[math][packing]")
{
    STATIC_REQUIRE(pack_unorm<std::uint8_t>(Vec4{0.F, 0.5F, 1.F, 2.F})
                   == Vec4<std::uint8_t>{0, 128, 255, 255});
    STATIC_REQUIRE(pack_unorm<std::uint8_t>(-1.F) == 0);
    STATIC_REQUIRE(pack_unorm<std::uint8_t>(NAN_F) == 0);
    STATIC_REQUIRE(pack_unorm<std::uint16_t>(1.F) == 65535);
    STATIC_REQUIRE(pack_unorm<std::uint32_t>(1.0) == 0xFFFF'FFFFU);
    // Halfway rounds up, and just below it down: a 1-bit field scales by 1
    STATIC_REQUIRE(pack_unorm3x5_1x1(Vec4{0.F, 0.F, 0.F, 0.5F}) == 0x8000);
    STATIC_REQUIRE(pack_unorm3x5_1x1(Vec4{0.F, 0.F, 0.F, 0.49999997F}) == 0);

    STATIC_REQUIRE(pack_snorm<std::int8_t>(Vec4{-1.F, 1.F, 0.F, 0.5F})
                   == Vec4<std::int8_t>{-127, 127, 0, 64});
    STATIC_REQUIRE(pack_snorm<std::int8_t>(Vec2{-2.F, -0.5F}) == Vec2<std::int8_t>{-127, -64});
    STATIC_REQUIRE(pack_snorm<std::int16_t>(NAN_F) == 0);

    STATIC_REQUIRE(unpack_unorm(Vec2<std::uint8_t>{0, 255}) == Vec2{0.F, 1.F});
    STATIC_REQUIRE(unpack_unorm(std::uint8_t{51}) == 0.2F);
    STATIC_REQUIRE(unpack_snorm(Vec3<std::int8_t>{-128, -127, 127}) == Vec3{-1.F, -1.F, 1.F});
    STATIC_REQUIRE(unpack_snorm<double>(std::int16_t{0}) == 0.0);

    // Every byte survives the round trip
    for (std::uint32_t byte = 0; byte < 256; ++byte)
    {
        const auto value = static_cast<std::uint8_t>(byte);
        CHECK(pack_unorm<std::uint8_t>(unpack_unorm(value)) == value);
        const auto signedValue = static_cast<std::int8_t>(value);
        if (signedValue != -128)
            CHECK(pack_snorm<std::int8_t>(unpack_snorm(signedValue)) == signedValue);
    }
}

TEST_CASE("pack_half rounds to nearest even and keeps the special values", "[math][packing]")
{
    STATIC_REQUIRE(pack_half(1.F) == 0x3C00);
    STATIC_REQUIRE(pack_half(-2.F) == 0xC000);
    STATIC_REQUIRE(pack_half(65504.F) == 0x7BFF);
    STATIC_REQUIRE(pack_half(65519.F) == 0x7BFF);
    STATIC_REQUIRE(pack_half(65520.F) == 0x7C00);
    STATIC_REQUIRE(pack_half(INFINITY_F) == 0x7C00);
    STATIC_REQUIRE(pack_half(-INFINITY_F) == 0xFC00);
    STATIC_REQUIRE(pack_half(NAN_F) == 0x7E00);
    STATIC_REQUIRE(pack_half(-0.F) == 0x8000);

    // Subnormals: 2^-24 is the smallest, half of it ties to 0, 1.5 of it to 2
    constexpr float SMALLEST = 1.F / (1 << 24);
    STATIC_REQUIRE(pack_half(SMALLEST) == 0x0001);
    STATIC_REQUIRE(pack_half(SMALLEST / 2) == 0x0000);
    STATIC_REQUIRE(pack_half(SMALLEST * 1.5F) == 0x0002);
    STATIC_REQUIRE(pack_half(Vec2{1.F, 0.5F}) == Vec2<std::uint16_t>{0x3C00, 0x3800});

    STATIC_REQUIRE(unpack_half(std::uint16_t{0x3C00}) == 1.F);
    STATIC_REQUIRE(unpack_half(std::uint16_t{0x0001}) == SMALLEST);
    STATIC_REQUIRE(unpack_half(std::uint16_t{0xFC00}) == -INFINITY_F);
    STATIC_REQUIRE(unpack_half(Vec2<std::uint16_t>{0x7BFF, 0x8000}) == Vec2{65504.F, -0.F});
    CHECK(std::isnan(unpack_half(std::uint16_t{0x7E00})));

    // Every finite half survives the round trip
    for (std::uint32_t bits = 0; bits < 0x1'0000; ++bits)
    {
        const auto half = static_cast<std::uint16_t>(bits);
        if ((half & 0x7C00U) != 0x7C00U)
            CHECK(pack_half(unpack_half(half)) == half);
    }
}

TEST_CASE("the GLSL words put the first component lowest", "[math][packing]")
{
    STATIC_REQUIRE(pack_unorm4x8(Vec4{1.F, 0.F, 0.5F, 1.F}) == 0xFF80'00FFU);
    STATIC_REQUIRE(unpack_unorm4x8(0xFF00'33FFU) == Vec4{1.F, 0.2F, 0.F, 1.F});
    STATIC_REQUIRE(pack_snorm4x8(Vec4{-1.F, 1.F, 0.F, 0.5F}) == 0x4000'7F81U);
    STATIC_REQUIRE(unpack_snorm4x8(0x0000'7F80U) == Vec4{-1.F, 1.F, 0.F, 0.F});
    STATIC_REQUIRE(pack_unorm2x16(Vec2{1.F, 0.F}) == 0x0000'FFFFU);
    STATIC_REQUIRE(unpack_unorm2x16(0xFFFF'0000U) == Vec2{0.F, 1.F});
    STATIC_REQUIRE(pack_snorm2x16(Vec2{-1.F, 1.F}) == 0x7FFF'8001U);
    STATIC_REQUIRE(unpack_snorm2x16(0x7FFF'8001U) == Vec2{-1.F, 1.F});
    STATIC_REQUIRE(pack_half2x16(Vec2{1.F, -2.F}) == 0xC000'3C00U);
    STATIC_REQUIRE(unpack_half2x16(0xC000'3C00U) == Vec2{1.F, -2.F});

    // A view packs as the vector it reads as
    Vec4 color{0.25F, 0.5F, 0.75F, 1.F};
    CHECK(pack_unorm2x16(color.wx()) == pack_unorm2x16(Vec2{1.F, 0.25F}));
}

TEST_CASE("the small unorm layouts pack fields of their widths", "[math][packing]")
{
    STATIC_REQUIRE(pack_unorm2x4(Vec2{1.F, 0.5F}) == 0x8F);
    STATIC_REQUIRE(unpack_unorm2x4(0x8F) == Vec2{1.F, 8.F / 15});
    STATIC_REQUIRE(pack_unorm4x4(Vec4{1.F, 0.F, 0.F, 1.F}) == 0xF00F);
    STATIC_REQUIRE(unpack_unorm4x4(0xF00F) == Vec4{1.F, 0.F, 0.F, 1.F});
    STATIC_REQUIRE(pack_unorm1x5_1x6_1x5(Vec3{1.F, 0.F, 1.F}) == 0xF81F);
    STATIC_REQUIRE(pack_unorm1x5_1x6_1x5(Vec3{0.F, 1.F, 0.F}) == 0x07E0);
    STATIC_REQUIRE(unpack_unorm1x5_1x6_1x5(0x07E0) == Vec3{0.F, 1.F, 0.F});
    STATIC_REQUIRE(pack_unorm3x5_1x1(Vec4{1.F, 0.F, 0.F, 1.F}) == 0x801F);
    STATIC_REQUIRE(unpack_unorm3x5_1x1(0x801F) == Vec4{1.F, 0.F, 0.F, 1.F});
    STATIC_REQUIRE(pack_unorm2x3_1x2(Vec3{1.F, 0.F, 1.F}) == 0xC7);
    STATIC_REQUIRE(unpack_unorm2x3_1x2(0xC7) == Vec3{1.F, 0.F, 1.F});
}

TEST_CASE("the 10-10-10-2 layouts pack normalized and integer fields", "[math][packing]")
{
    STATIC_REQUIRE(pack_unorm3x10_1x2(Vec4{1.F, 0.F, 0.F, 1.F}) == 0xC000'03FFU);
    STATIC_REQUIRE(unpack_unorm3x10_1x2(0xC000'03FFU) == Vec4{1.F, 0.F, 0.F, 1.F});
    STATIC_REQUIRE(pack_snorm3x10_1x2(Vec4{-1.F, 1.F, 0.F, -1.F}) == 0xC007'FE01U);
    STATIC_REQUIRE(unpack_snorm3x10_1x2(0xC007'FE01U) == Vec4{-1.F, 1.F, 0.F, -1.F});
    // The lowest field reads as -1 too
    STATIC_REQUIRE(unpack_snorm3x10_1x2(0x8000'0200U) == Vec4{-1.F, 0.F, 0.F, -1.F});

    STATIC_REQUIRE(pack_u3x10_1x2(Vec4<std::uint32_t>{1023, 0, 5, 3}) == 0xC050'03FFU);
    STATIC_REQUIRE(unpack_u3x10_1x2(0xC050'03FFU) == Vec4<std::uint32_t>{1023, 0, 5, 3});
    STATIC_REQUIRE(pack_i3x10_1x2(Vec4<std::int32_t>{-512, 511, -1, -2}) == 0xBFF7'FE00U);
    STATIC_REQUIRE(unpack_i3x10_1x2(0xBFF7'FE00U) == Vec4<std::int32_t>{-512, 511, -1, -2});
}

TEST_CASE("the floating-point layouts keep the range of half", "[math][packing]")
{
    STATIC_REQUIRE(pack_f2x11_1x10(Vec3{1.F, 2.F, 0.5F}) == 0x7020'03C0U);
    STATIC_REQUIRE(unpack_f2x11_1x10(0x7020'03C0U) == Vec3{1.F, 2.F, 0.5F});
    STATIC_REQUIRE(pack_f2x11_1x10(Vec3{-1.F, 65024.F, 64512.F})
                   == (0U | 0x7BFU << 11U | 0x3DFU << 22U));
    // Past the largest finite value, infinity; NaN stays NaN
    STATIC_REQUIRE(pack_f2x11_1x10(Vec3{66000.F, INFINITY_F, NAN_F})
                   == (0x7C0U | 0x7C0U << 11U | 0x3FFU << 22U));
    CHECK(unpack_f2x11_1x10(0x7C0U).x() == INFINITY_F);
    CHECK(std::isnan(unpack_f2x11_1x10(0x3FFU << 22U).z()));

    STATIC_REQUIRE(pack_f3x9_e1x5(Vec3{1.F, 0.F, 0.F}) == 0x8000'0100U);
    STATIC_REQUIRE(unpack_f3x9_e1x5(0x8000'0100U) == Vec3{1.F, 0.F, 0.F});
    STATIC_REQUIRE(unpack_f3x9_e1x5(pack_f3x9_e1x5(Vec3{65408.F, 0.5F, 0.F}))
                   == Vec3{65408.F, 0.F, 0.F});
    STATIC_REQUIRE(unpack_f3x9_e1x5(pack_f3x9_e1x5(Vec3{1e9F, -1.F, NAN_F}))
                   == Vec3{65408.F, 0.F, 0.F});
    STATIC_REQUIRE(unpack_f3x9_e1x5(pack_f3x9_e1x5(Vec3{0.75F, 0.5F, 0.25F}))
                   == Vec3{0.75F, 0.5F, 0.25F});
}

TEST_CASE("the packing functions take components", "[math][packing]")
{
    // Per component: 2 to 4 components give a vector, of their common type and float
    STATIC_REQUIRE(pack_half(1.F, 2.F, 3.F, 4.F) == pack_half(Vec4{1.F, 2.F, 3.F, 4.F}));
    STATIC_REQUIRE(pack_half(1, 0.5F) == pack_half(Vec2{1.F, 0.5F}));
    STATIC_REQUIRE(pack_unorm<std::uint8_t>(1, 0.5F, 0, 1)
                   == pack_unorm<std::uint8_t>(Vec4{1.F, 0.5F, 0.F, 1.F}));
    STATIC_REQUIRE(pack_snorm<std::int16_t>(-1.F, 0.25F, 1.F)
                   == pack_snorm<std::int16_t>(Vec3{-1.F, 0.25F, 1.F}));
    STATIC_REQUIRE(pack_unorm<std::uint32_t>(0.5, 1) == pack_unorm<std::uint32_t>(Vec2{0.5, 1.0}));
    STATIC_REQUIRE(std::same_as<decltype(pack_half(1.F, 2.F, 3.F)), Vec3<std::uint16_t>>);

    // The same rules as the vector forms: float only for half, bits below the significand
    STATIC_REQUIRE(HasPackHalf<float, std::int32_t>);
    STATIC_REQUIRE(!HasPackHalf<double, float>);
    STATIC_REQUIRE(!HasPackHalf<float, float, float, float, float>);
    STATIC_REQUIRE(HasPackUnorm<std::uint32_t, double, float>);
    STATIC_REQUIRE(!HasPackUnorm<std::uint32_t, float, float>);

    // The GLSL words
    STATIC_REQUIRE(pack_unorm4x8(1, 0.5F, 0, 1) == pack_unorm4x8(Vec4{1.F, 0.5F, 0.F, 1.F}));
    STATIC_REQUIRE(pack_snorm4x8(-1.F, 0.F, 0.5F, 1.F)
                   == pack_snorm4x8(Vec4{-1.F, 0.F, 0.5F, 1.F}));
    STATIC_REQUIRE(pack_unorm2x16(0.25F, 1.F) == pack_unorm2x16(Vec2{0.25F, 1.F}));
    STATIC_REQUIRE(pack_snorm2x16(-0.5F, 0.75F) == pack_snorm2x16(Vec2{-0.5F, 0.75F}));
    STATIC_REQUIRE(pack_half2x16(1.F, -2.F) == pack_half2x16(Vec2{1.F, -2.F}));
    STATIC_REQUIRE(HasPackUnorm4x8<float, float, float, float>);
    STATIC_REQUIRE(!HasPackUnorm4x8<float, float, float>);
    STATIC_REQUIRE(!HasPackUnorm4x8<double, float, float, float>);

    // The other layouts
    STATIC_REQUIRE(pack_unorm2x4(0.2F, 0.8F) == pack_unorm2x4(Vec2{0.2F, 0.8F}));
    STATIC_REQUIRE(pack_unorm4x4(0.F, 0.4F, 0.6F, 1.F)
                   == pack_unorm4x4(Vec4{0.F, 0.4F, 0.6F, 1.F}));
    STATIC_REQUIRE(pack_unorm1x5_1x6_1x5(1.F, 0.5F, 0.F)
                   == pack_unorm1x5_1x6_1x5(Vec3{1.F, 0.5F, 0.F}));
    STATIC_REQUIRE(pack_unorm3x5_1x1(0.25F, 0.5F, 0.75F, 1.F)
                   == pack_unorm3x5_1x1(Vec4{0.25F, 0.5F, 0.75F, 1.F}));
    STATIC_REQUIRE(pack_unorm2x3_1x2(1.F, 0.F, 0.5F) == pack_unorm2x3_1x2(Vec3{1.F, 0.F, 0.5F}));
    STATIC_REQUIRE(pack_unorm3x10_1x2(0.1F, 0.2F, 0.3F, 1.F)
                   == pack_unorm3x10_1x2(Vec4{0.1F, 0.2F, 0.3F, 1.F}));
    STATIC_REQUIRE(pack_snorm3x10_1x2(-0.1F, 0.2F, -0.3F, 1.F)
                   == pack_snorm3x10_1x2(Vec4{-0.1F, 0.2F, -0.3F, 1.F}));
    STATIC_REQUIRE(pack_u3x10_1x2(1, 2, 1023, 3)
                   == pack_u3x10_1x2(Vec4<std::uint32_t>{1, 2, 1023, 3}));
    STATIC_REQUIRE(pack_i3x10_1x2(-1, 2, -512, 1)
                   == pack_i3x10_1x2(Vec4<std::int32_t>{-1, 2, -512, 1}));
    STATIC_REQUIRE(pack_f2x11_1x10(1.F, 0.5F, 2.F) == pack_f2x11_1x10(Vec3{1.F, 0.5F, 2.F}));
    STATIC_REQUIRE(pack_f3x9_e1x5(0.75F, 0.5F, 0.25F) == pack_f3x9_e1x5(Vec3{0.75F, 0.5F, 0.25F}));

    // Integers convert to float in every parameter of every form
    STATIC_REQUIRE(pack_half(1, 2, 3) == pack_half(Vec3{1.F, 2.F, 3.F}));
    STATIC_REQUIRE(pack_unorm<std::uint16_t>(0, 1) == pack_unorm<std::uint16_t>(Vec2{0.F, 1.F}));
    STATIC_REQUIRE(pack_snorm<std::int8_t>(-1, 0, 1, 1)
                   == pack_snorm<std::int8_t>(Vec4{-1.F, 0.F, 1.F, 1.F}));
    STATIC_REQUIRE(pack_unorm4x8(1, 0, 0, 1) == pack_unorm4x8(Vec4{1.F, 0.F, 0.F, 1.F}));
    STATIC_REQUIRE(pack_snorm4x8(-1, 0, 1, 1) == pack_snorm4x8(Vec4{-1.F, 0.F, 1.F, 1.F}));
    STATIC_REQUIRE(pack_unorm2x16(0, 1) == pack_unorm2x16(Vec2{0.F, 1.F}));
    STATIC_REQUIRE(pack_snorm2x16(-1, 1) == pack_snorm2x16(Vec2{-1.F, 1.F}));
    STATIC_REQUIRE(pack_half2x16(1, -2) == pack_half2x16(Vec2{1.F, -2.F}));
    STATIC_REQUIRE(pack_unorm2x4(1, 0) == pack_unorm2x4(Vec2{1.F, 0.F}));
    STATIC_REQUIRE(pack_unorm4x4(0, 1, 0, 1) == pack_unorm4x4(Vec4{0.F, 1.F, 0.F, 1.F}));
    STATIC_REQUIRE(pack_unorm1x5_1x6_1x5(1, 0, 1) == pack_unorm1x5_1x6_1x5(Vec3{1.F, 0.F, 1.F}));
    STATIC_REQUIRE(pack_unorm3x5_1x1(1, 0, 1, 1) == pack_unorm3x5_1x1(Vec4{1.F, 0.F, 1.F, 1.F}));
    STATIC_REQUIRE(pack_unorm2x3_1x2(0, 1, 1) == pack_unorm2x3_1x2(Vec3{0.F, 1.F, 1.F}));
    STATIC_REQUIRE(pack_unorm3x10_1x2(1, 0, 1, 0) == pack_unorm3x10_1x2(Vec4{1.F, 0.F, 1.F, 0.F}));
    STATIC_REQUIRE(pack_snorm3x10_1x2(-1, 0, 1, -1)
                   == pack_snorm3x10_1x2(Vec4{-1.F, 0.F, 1.F, -1.F}));
    STATIC_REQUIRE(pack_f2x11_1x10(1, 2, 0) == pack_f2x11_1x10(Vec3{1.F, 2.F, 0.F}));
    STATIC_REQUIRE(pack_f3x9_e1x5(1, 0, 2) == pack_f3x9_e1x5(Vec3{1.F, 0.F, 2.F}));
}
} // namespace aest::math::tests
