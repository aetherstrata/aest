/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Bitfield.test.cpp
 * @brief Unit tests for `aest.math:bitfield`.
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
/**
 * @brief Whether math::rotl() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasRotate = requires(const G& x) { math::rotl(x, 1); };

/**
 * @brief Whether math::bitfield_interleave() accepts a value of type @p V.
 * @tparam V The argument type
 */
template <typename V>
concept HasInterleave = requires(const V& x) { math::bitfield_interleave(x); };
} // namespace

TEST_CASE("mask sets the lowest bits", "[math][bitfield]")
{
    STATIC_REQUIRE(math::mask(0U) == 0U);
    STATIC_REQUIRE(math::mask(5U) == 0b1'1111U);
    STATIC_REQUIRE(math::mask(32U) == 0xFFFF'FFFFU);
    STATIC_REQUIRE(math::mask(std::int32_t{31}) == std::numeric_limits<std::int32_t>::max());
    STATIC_REQUIRE(math::mask(Vec3<std::uint8_t>{1, 4, 8}) == Vec3<std::uint8_t>{1, 0xF, 0xFF});
}

TEST_CASE("rotations wrap the bits around", "[math][bitfield]")
{
    // Like std::rotl, unsigned elements only, and std::rotl serves scalars
    STATIC_REQUIRE(HasRotate<Vec2<std::uint32_t>>);
    STATIC_REQUIRE(!HasRotate<Vec2<std::int32_t>>);
    STATIC_REQUIRE(!HasRotate<std::uint32_t>);
    STATIC_REQUIRE(!HasRotate<Vec2<float>>);

    STATIC_REQUIRE(math::rotl(Vec2<std::uint8_t>{0b1000'0001, 1}, 1)
                   == Vec2<std::uint8_t>{0b0000'0011, 2});
    STATIC_REQUIRE(math::rotr(Vec2<std::uint32_t>{1, 2}, 1)
                   == Vec2<std::uint32_t>{0x8000'0000U, 1});
    STATIC_REQUIRE(math::rotl(Vec2<std::uint16_t>{1, 0x8000}, -1)
                   == Vec2<std::uint16_t>{0x8000, 0x4000});
}

TEST_CASE("bitfield_fill_one and bitfield_fill_zero set and clear ranges", "[math][bitfield]")
{
    STATIC_REQUIRE(math::bitfield_fill_one(0U, 4, 4) == 0xF0U);
    STATIC_REQUIRE(math::bitfield_fill_one(0x1U, 0, 32) == 0xFFFF'FFFFU);
    STATIC_REQUIRE(math::bitfield_fill_zero(0xFFU, 2, 4) == 0b1100'0011U);
    STATIC_REQUIRE(math::bitfield_fill_zero(std::int32_t{-1}, 31, 1)
                   == std::numeric_limits<std::int32_t>::max());
    STATIC_REQUIRE(math::bitfield_fill_one(Vec2<std::uint8_t>{0, 0x80}, 0, 2)
                   == Vec2<std::uint8_t>{3, 0x83});
}

TEST_CASE("bitfield_interleave builds Morton codes", "[math][bitfield]")
{
    STATIC_REQUIRE(HasInterleave<Vec2<std::uint8_t>>);
    STATIC_REQUIRE(HasInterleave<Vec3<std::uint32_t>>);
    STATIC_REQUIRE(HasInterleave<Vec4<std::uint16_t>>);
    STATIC_REQUIRE(!HasInterleave<Vec4<std::uint32_t>>);
    STATIC_REQUIRE(!HasInterleave<Vec2<std::uint64_t>>);
    STATIC_REQUIRE(!HasInterleave<Vec2<std::int32_t>>);
    STATIC_REQUIRE(!HasInterleave<math::Vector<std::uint8_t, 1>>);

    // The narrowest code that holds every bit
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::bitfield_interleave(Vec2<std::uint8_t>{})), std::uint16_t>);
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::bitfield_interleave(Vec3<std::uint8_t>{})), std::uint32_t>);
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::bitfield_interleave(Vec3<std::uint32_t>{})), std::uint64_t>);

    // Bit i of component c lands at bit i * size + c
    STATIC_REQUIRE(math::bitfield_interleave(Vec2<std::uint8_t>{0b11, 0b00}) == 0b0101);
    STATIC_REQUIRE(math::bitfield_interleave(Vec2<std::uint8_t>{0b00, 0b11}) == 0b1010);
    STATIC_REQUIRE(math::bitfield_interleave(Vec2<std::uint16_t>{0xFFFF, 0}) == 0x5555'5555U);
    STATIC_REQUIRE(math::bitfield_interleave(Vec2<std::uint32_t>{0, 0xFFFF'FFFFU})
                   == 0xAAAA'AAAA'AAAA'AAAAU);
    STATIC_REQUIRE(math::bitfield_interleave(Vec3<std::uint8_t>{1, 2, 4}) == 0b100'010'001);
    STATIC_REQUIRE(math::bitfield_interleave(Vec3<std::uint32_t>{0x1F'FFFF, 0, 0})
                   == 0x1249'2492'4924'9249U);
    STATIC_REQUIRE(math::bitfield_interleave(Vec4<std::uint8_t>{1, 1, 1, 1}) == 0xFU);
    STATIC_REQUIRE(math::bitfield_interleave(Vec4<std::uint16_t>{0, 0, 0, 0x8000})
                   == std::uint64_t{1} << 63U);
}

TEST_CASE("bitfield_deinterleave undoes a code of two components", "[math][bitfield]")
{
    STATIC_REQUIRE(std::is_same_v<decltype(math::bitfield_deinterleave(std::uint32_t{})),
                                  Vec2<std::uint16_t>>);
    STATIC_REQUIRE(math::bitfield_deinterleave(std::uint16_t{0b1010})
                   == Vec2<std::uint8_t>{0, 0b11});

    constexpr Vec2<std::uint32_t> pair{0xDEAD'BEEFU, 0x1234'5678U};
    STATIC_REQUIRE(math::bitfield_deinterleave(math::bitfield_interleave(pair)) == pair);
    constexpr Vec2<std::uint8_t> small{0xA5, 0x3C};
    STATIC_REQUIRE(math::bitfield_deinterleave(math::bitfield_interleave(small)) == small);
}
