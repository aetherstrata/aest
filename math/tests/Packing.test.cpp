/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Packing.test.cpp
 * @brief Unit tests for `aest.math:packing`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace math = aest::math;
using math::Vec2;
using math::Vec3;
using math::Vec4;

namespace
{
constexpr float NAN_F      = std::numeric_limits<float>::quiet_NaN(); ///< A NaN.
constexpr float INFINITY_F = std::numeric_limits<float>::infinity();  ///< Positive infinity.

/**
 * @brief Whether math::pack_unorm() packs a value of type @p G into @p U.
 * @tparam U The integer type
 * @tparam G The argument type
 */
template <typename U, typename G>
concept HasPackUnorm = requires(const G& x) { math::pack_unorm<U>(x); };

/**
 * @brief Whether math::pack_half() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasPackHalf = requires(const G& x) { math::pack_half(x); };

/**
 * @brief Whether math::pack_unorm4x8() accepts a value of type @p V.
 * @tparam V The argument type
 */
template <typename V>
concept HasPackUnorm4x8 = requires(const V& x) { math::pack_unorm4x8(x); };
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

    STATIC_REQUIRE(std::is_same_v<decltype(math::pack_snorm<std::int16_t>(Vec2<float>{})),
                                  Vec2<std::int16_t>>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::unpack_unorm(Vec2<std::uint8_t>{})), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::unpack_unorm<double>(std::uint32_t{})), double>);
}

TEST_CASE("pack_unorm and pack_snorm quantize per component", "[math][packing]")
{
    STATIC_REQUIRE(math::pack_unorm<std::uint8_t>(Vec4<float>{0, 0.5F, 1, 2})
                   == Vec4<std::uint8_t>{0, 128, 255, 255});
    STATIC_REQUIRE(math::pack_unorm<std::uint8_t>(-1.F) == 0);
    STATIC_REQUIRE(math::pack_unorm<std::uint8_t>(NAN_F) == 0);
    STATIC_REQUIRE(math::pack_unorm<std::uint16_t>(1.F) == 65535);
    STATIC_REQUIRE(math::pack_unorm<std::uint32_t>(1.0) == 0xFFFF'FFFFU);
    // Halfway rounds up, and just below it down: a 1-bit field scales by 1
    STATIC_REQUIRE(math::pack_unorm3x5_1x1(Vec4<float>{0, 0, 0, 0.5F}) == 0x8000);
    STATIC_REQUIRE(math::pack_unorm3x5_1x1(Vec4<float>{0, 0, 0, 0.49999997F}) == 0);

    STATIC_REQUIRE(math::pack_snorm<std::int8_t>(Vec4<float>{-1, 1, 0, 0.5F})
                   == Vec4<std::int8_t>{-127, 127, 0, 64});
    STATIC_REQUIRE(math::pack_snorm<std::int8_t>(Vec2<float>{-2, -0.5F})
                   == Vec2<std::int8_t>{-127, -64});
    STATIC_REQUIRE(math::pack_snorm<std::int16_t>(NAN_F) == 0);

    STATIC_REQUIRE(math::unpack_unorm(Vec2<std::uint8_t>{0, 255}) == Vec2<float>{0, 1});
    STATIC_REQUIRE(math::unpack_unorm(std::uint8_t{51}) == 0.2F);
    STATIC_REQUIRE(math::unpack_snorm(Vec3<std::int8_t>{-128, -127, 127})
                   == Vec3<float>{-1, -1, 1});
    STATIC_REQUIRE(math::unpack_snorm<double>(std::int16_t{0}) == 0.0);

    // Every byte survives the round trip
    for (std::uint32_t byte = 0; byte < 256; ++byte)
    {
        const auto value = static_cast<std::uint8_t>(byte);
        CHECK(math::pack_unorm<std::uint8_t>(math::unpack_unorm(value)) == value);
        const auto signedValue = static_cast<std::int8_t>(value);
        if (signedValue != -128)
            CHECK(math::pack_snorm<std::int8_t>(math::unpack_snorm(signedValue)) == signedValue);
    }
}

TEST_CASE("pack_half rounds to nearest even and keeps the special values", "[math][packing]")
{
    STATIC_REQUIRE(math::pack_half(1.F) == 0x3C00);
    STATIC_REQUIRE(math::pack_half(-2.F) == 0xC000);
    STATIC_REQUIRE(math::pack_half(65504.F) == 0x7BFF);
    STATIC_REQUIRE(math::pack_half(65519.F) == 0x7BFF);
    STATIC_REQUIRE(math::pack_half(65520.F) == 0x7C00);
    STATIC_REQUIRE(math::pack_half(INFINITY_F) == 0x7C00);
    STATIC_REQUIRE(math::pack_half(-INFINITY_F) == 0xFC00);
    STATIC_REQUIRE(math::pack_half(NAN_F) == 0x7E00);
    STATIC_REQUIRE(math::pack_half(-0.F) == 0x8000);

    // Subnormals: 2^-24 is the smallest, half of it ties to 0, 1.5 of it to 2
    constexpr float SMALLEST = 1.F / (1 << 24);
    STATIC_REQUIRE(math::pack_half(SMALLEST) == 0x0001);
    STATIC_REQUIRE(math::pack_half(SMALLEST / 2) == 0x0000);
    STATIC_REQUIRE(math::pack_half(SMALLEST * 1.5F) == 0x0002);
    STATIC_REQUIRE(math::pack_half(Vec2<float>{1, 0.5F}) == Vec2<std::uint16_t>{0x3C00, 0x3800});

    STATIC_REQUIRE(math::unpack_half(std::uint16_t{0x3C00}) == 1.F);
    STATIC_REQUIRE(math::unpack_half(std::uint16_t{0x0001}) == SMALLEST);
    STATIC_REQUIRE(math::unpack_half(std::uint16_t{0xFC00}) == -INFINITY_F);
    STATIC_REQUIRE(math::unpack_half(Vec2<std::uint16_t>{0x7BFF, 0x8000})
                   == Vec2<float>{65504, -0.F});
    CHECK(std::isnan(math::unpack_half(std::uint16_t{0x7E00})));

    // Every finite half survives the round trip
    for (std::uint32_t bits = 0; bits < 0x1'0000; ++bits)
    {
        const auto half = static_cast<std::uint16_t>(bits);
        if ((half & 0x7C00U) != 0x7C00U)
            CHECK(math::pack_half(math::unpack_half(half)) == half);
    }
}

TEST_CASE("the GLSL words put the first component lowest", "[math][packing]")
{
    STATIC_REQUIRE(math::pack_unorm4x8(Vec4<float>{1, 0, 0.5F, 1}) == 0xFF80'00FFU);
    STATIC_REQUIRE(math::unpack_unorm4x8(0xFF00'33FFU) == Vec4<float>{1, 0.2F, 0, 1});
    STATIC_REQUIRE(math::pack_snorm4x8(Vec4<float>{-1, 1, 0, 0.5F}) == 0x4000'7F81U);
    STATIC_REQUIRE(math::unpack_snorm4x8(0x0000'7F80U) == Vec4<float>{-1, 1, 0, 0});
    STATIC_REQUIRE(math::pack_unorm2x16(Vec2<float>{1, 0}) == 0x0000'FFFFU);
    STATIC_REQUIRE(math::unpack_unorm2x16(0xFFFF'0000U) == Vec2<float>{0, 1});
    STATIC_REQUIRE(math::pack_snorm2x16(Vec2<float>{-1, 1}) == 0x7FFF'8001U);
    STATIC_REQUIRE(math::unpack_snorm2x16(0x7FFF'8001U) == Vec2<float>{-1, 1});
    STATIC_REQUIRE(math::pack_half2x16(Vec2<float>{1, -2}) == 0xC000'3C00U);
    STATIC_REQUIRE(math::unpack_half2x16(0xC000'3C00U) == Vec2<float>{1, -2});

    // A view packs as the vector it reads as
    Vec4<float> color{0.25F, 0.5F, 0.75F, 1};
    CHECK(math::pack_unorm2x16(color.swizzle<3, 0>())
          == math::pack_unorm2x16(Vec2<float>{1, 0.25F}));
}

TEST_CASE("the small unorm layouts pack fields of their widths", "[math][packing]")
{
    STATIC_REQUIRE(math::pack_unorm2x4(Vec2<float>{1, 0.5F}) == 0x8F);
    STATIC_REQUIRE(math::unpack_unorm2x4(0x8F) == Vec2<float>{1, 8.F / 15});
    STATIC_REQUIRE(math::pack_unorm4x4(Vec4<float>{1, 0, 0, 1}) == 0xF00F);
    STATIC_REQUIRE(math::unpack_unorm4x4(0xF00F) == Vec4<float>{1, 0, 0, 1});
    STATIC_REQUIRE(math::pack_unorm1x5_1x6_1x5(Vec3<float>{1, 0, 1}) == 0xF81F);
    STATIC_REQUIRE(math::pack_unorm1x5_1x6_1x5(Vec3<float>{0, 1, 0}) == 0x07E0);
    STATIC_REQUIRE(math::unpack_unorm1x5_1x6_1x5(0x07E0) == Vec3<float>{0, 1, 0});
    STATIC_REQUIRE(math::pack_unorm3x5_1x1(Vec4<float>{1, 0, 0, 1}) == 0x801F);
    STATIC_REQUIRE(math::unpack_unorm3x5_1x1(0x801F) == Vec4<float>{1, 0, 0, 1});
    STATIC_REQUIRE(math::pack_unorm2x3_1x2(Vec3<float>{1, 0, 1}) == 0xC7);
    STATIC_REQUIRE(math::unpack_unorm2x3_1x2(0xC7) == Vec3<float>{1, 0, 1});
}

TEST_CASE("the 10-10-10-2 layouts pack normalized and integer fields", "[math][packing]")
{
    STATIC_REQUIRE(math::pack_unorm3x10_1x2(Vec4<float>{1, 0, 0, 1}) == 0xC000'03FFU);
    STATIC_REQUIRE(math::unpack_unorm3x10_1x2(0xC000'03FFU) == Vec4<float>{1, 0, 0, 1});
    STATIC_REQUIRE(math::pack_snorm3x10_1x2(Vec4<float>{-1, 1, 0, -1}) == 0xC007'FE01U);
    STATIC_REQUIRE(math::unpack_snorm3x10_1x2(0xC007'FE01U) == Vec4<float>{-1, 1, 0, -1});
    // The lowest field reads as -1 too
    STATIC_REQUIRE(math::unpack_snorm3x10_1x2(0x8000'0200U) == Vec4<float>{-1, 0, 0, -1});

    STATIC_REQUIRE(math::pack_u3x10_1x2(Vec4<std::uint32_t>{1023, 0, 5, 3}) == 0xC050'03FFU);
    STATIC_REQUIRE(math::unpack_u3x10_1x2(0xC050'03FFU) == Vec4<std::uint32_t>{1023, 0, 5, 3});
    STATIC_REQUIRE(math::pack_i3x10_1x2(Vec4<std::int32_t>{-512, 511, -1, -2}) == 0xBFF7'FE00U);
    STATIC_REQUIRE(math::unpack_i3x10_1x2(0xBFF7'FE00U) == Vec4<std::int32_t>{-512, 511, -1, -2});
}

TEST_CASE("the floating-point layouts keep the range of half", "[math][packing]")
{
    STATIC_REQUIRE(math::pack_f2x11_1x10(Vec3<float>{1, 2, 0.5F}) == 0x7020'03C0U);
    STATIC_REQUIRE(math::unpack_f2x11_1x10(0x7020'03C0U) == Vec3<float>{1, 2, 0.5F});
    STATIC_REQUIRE(math::pack_f2x11_1x10(Vec3<float>{-1, 65024, 64512})
                   == (0U | 0x7BFU << 11U | 0x3DFU << 22U));
    // Past the largest finite value, infinity; NaN stays NaN
    STATIC_REQUIRE(math::pack_f2x11_1x10(Vec3<float>{66000, INFINITY_F, NAN_F})
                   == (0x7C0U | 0x7C0U << 11U | 0x3FFU << 22U));
    CHECK(math::unpack_f2x11_1x10(0x7C0U).x() == INFINITY_F);
    CHECK(std::isnan(math::unpack_f2x11_1x10(0x3FFU << 22U).z()));

    STATIC_REQUIRE(math::pack_f3x9_e1x5(Vec3<float>{1, 0, 0}) == 0x8000'0100U);
    STATIC_REQUIRE(math::unpack_f3x9_e1x5(0x8000'0100U) == Vec3<float>{1, 0, 0});
    STATIC_REQUIRE(math::unpack_f3x9_e1x5(math::pack_f3x9_e1x5(Vec3<float>{65408, 0.5F, 0}))
                   == Vec3<float>{65408, 0, 0});
    STATIC_REQUIRE(math::unpack_f3x9_e1x5(math::pack_f3x9_e1x5(Vec3<float>{1e9F, -1, NAN_F}))
                   == Vec3<float>{65408, 0, 0});
    STATIC_REQUIRE(math::unpack_f3x9_e1x5(math::pack_f3x9_e1x5(Vec3<float>{0.75F, 0.5F, 0.25F}))
                   == Vec3<float>{0.75F, 0.5F, 0.25F});
}
