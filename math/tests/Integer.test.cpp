/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Integer.test.cpp
 * @brief Unit tests for `aest.math:integer`.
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
 * @brief Whether math::uadd_carry() accepts arguments of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasAddCarry = requires(const G& x, G& carry) { math::uadd_carry(x, x, carry); };

/**
 * @brief Whether math::popcount() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasPopcount = requires(const G& x) { math::popcount(x); };

/**
 * @brief Whether math::find_msb() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasFindMsb = requires(const G& x) { math::find_msb(x); };

/**
 * @brief Adds with math::uadd_carry() at compile time.
 * @param[in] x The first addend
 * @param[in] y The second addend
 * @return The sum and the carry.
 */
constexpr std::pair<Vec2<std::uint32_t>, Vec2<std::uint32_t>> add(const Vec2<std::uint32_t>& x,
                                                                  const Vec2<std::uint32_t>& y)
{
    Vec2<std::uint32_t> carry;
    const Vec2<std::uint32_t> sum = math::uadd_carry(x, y, carry);
    return {sum, carry};
}

/**
 * @brief Subtracts with math::usub_borrow() at compile time.
 * @param[in] x The minuend
 * @param[in] y The subtrahend
 * @return The difference and the borrow.
 */
constexpr std::pair<std::uint8_t, std::uint8_t> subtract(const std::uint8_t x, const std::uint8_t y)
{
    std::uint8_t borrow           = 0;
    const std::uint8_t difference = math::usub_borrow(x, y, borrow);
    return {difference, borrow};
}

/**
 * @brief Multiplies with math::umul_extended() at compile time.
 * @param[in] x The first factor
 * @param[in] y The second factor
 * @return The high and the low 32 bits of the product.
 */
constexpr std::pair<std::uint32_t, std::uint32_t> multiply(const std::uint32_t x,
                                                           const std::uint32_t y)
{
    std::uint32_t msb = 0;
    std::uint32_t lsb = 0;
    math::umul_extended(x, y, msb, lsb);
    return {msb, lsb};
}

/**
 * @brief Multiplies with math::imul_extended() at compile time.
 * @param[in] x The first factor
 * @param[in] y The second factor
 * @return The high and the low 32 bits of the product.
 */
constexpr std::pair<Vec2<std::int32_t>, Vec2<std::int32_t>> multiply(const Vec2<std::int32_t>& x,
                                                                     const Vec2<std::int32_t>& y)
{
    Vec2<std::int32_t> msb;
    Vec2<std::int32_t> lsb;
    math::imul_extended(x, y, msb, lsb);
    return {msb, lsb};
}
} // namespace

TEST_CASE("the integer functions take the types GLSL allows", "[math][integer]")
{
    STATIC_REQUIRE(HasAddCarry<std::uint32_t>);
    STATIC_REQUIRE(HasAddCarry<Vec2<std::uint32_t>>);
    STATIC_REQUIRE(!HasAddCarry<std::int32_t>);
    STATIC_REQUIRE(!HasAddCarry<float>);

    // Like std::popcount, unsigned elements only, and std::popcount serves scalars
    STATIC_REQUIRE(HasPopcount<Vec2<std::uint8_t>>);
    STATIC_REQUIRE(!HasPopcount<Vec2<std::int32_t>>);
    STATIC_REQUIRE(!HasPopcount<std::uint32_t>);
    STATIC_REQUIRE(!HasPopcount<Vec2<float>>);
    STATIC_REQUIRE(!HasPopcount<Vec2<bool>>);

    STATIC_REQUIRE(HasFindMsb<std::int64_t>);
    STATIC_REQUIRE(HasFindMsb<Vec3<std::uint16_t>>);
    STATIC_REQUIRE(!HasFindMsb<double>);
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::find_msb(Vec3<std::uint8_t>{})), Vec3<std::int32_t>>);
}

TEST_CASE("extended arithmetic keeps the bits that overflow", "[math][integer]")
{
    constexpr std::uint32_t MAX = std::numeric_limits<std::uint32_t>::max();
    STATIC_REQUIRE(add({MAX, 1}, {2, 2}).first == Vec2<std::uint32_t>{1, 3});
    STATIC_REQUIRE(add({MAX, 1}, {2, 2}).second == Vec2<std::uint32_t>{1, 0});

    STATIC_REQUIRE(subtract(1, 3) == std::pair<std::uint8_t, std::uint8_t>{254, 1});
    STATIC_REQUIRE(subtract(3, 1) == std::pair<std::uint8_t, std::uint8_t>{2, 0});

    STATIC_REQUIRE(multiply(MAX, MAX) == std::pair<std::uint32_t, std::uint32_t>{MAX - 1, 1});
    STATIC_REQUIRE(multiply(0x1'0000U, 0x1'0000U) == std::pair<std::uint32_t, std::uint32_t>{1, 0});

    // -1 * 2 is -2: all high bits set
    const auto [msb, lsb] = multiply(Vec2<std::int32_t>{-1, 1 << 30}, Vec2<std::int32_t>{2, 8});
    CHECK(msb == Vec2<std::int32_t>{-1, 2});
    CHECK(lsb == Vec2<std::int32_t>{-2, 0});
}

TEST_CASE("bitfield_extract and bitfield_insert work on ranges of bits", "[math][integer]")
{
    STATIC_REQUIRE(math::bitfield_extract(0b1011'0110U, 2, 4) == 0b1101U);
    STATIC_REQUIRE(math::bitfield_extract(0xFFU, 0, 0) == 0U);
    STATIC_REQUIRE(math::bitfield_extract(0xDEAD'BEEFU, 0, 32) == 0xDEAD'BEEFU);

    // A signed field copies its top bit up, as GLSL specifies
    STATIC_REQUIRE(math::bitfield_extract(std::int32_t{0b1100}, 2, 2) == -1);
    STATIC_REQUIRE(math::bitfield_extract(std::int32_t{0b0100}, 2, 2) == 1);
    STATIC_REQUIRE(math::bitfield_extract(std::int8_t{-128}, 0, 8) == -128);
    STATIC_REQUIRE(math::bitfield_extract(Vec2<std::uint8_t>{0xF0, 0x0F}, 4, 4)
                   == Vec2<std::uint8_t>{0xF, 0x0});

    STATIC_REQUIRE(math::bitfield_insert(0xFFFF'FFFFU, 0U, 8, 8) == 0xFFFF'00FFU);
    STATIC_REQUIRE(math::bitfield_insert(0U, 0xABCU, 4, 8) == 0xBC0U);
    STATIC_REQUIRE(math::bitfield_insert(0x12U, 0x34U, 0, 0) == 0x12U);
    STATIC_REQUIRE(math::bitfield_insert(0U, 0xFFFF'FFFFU, 0, 32) == 0xFFFF'FFFFU);
    STATIC_REQUIRE(math::bitfield_insert(Vec2<std::int32_t>{0, -1}, Vec2<std::int32_t>{1, 0}, 31, 1)
                   == Vec2<std::int32_t>{std::numeric_limits<std::int32_t>::min(),
                                         std::numeric_limits<std::int32_t>::max()});
}

TEST_CASE("bitfield_reverse mirrors the bits of each width", "[math][integer]")
{
    STATIC_REQUIRE(math::bitfield_reverse(std::uint8_t{0b0000'0001}) == 0b1000'0000);
    STATIC_REQUIRE(math::bitfield_reverse(std::uint16_t{0x00F1}) == 0x8F00);
    STATIC_REQUIRE(math::bitfield_reverse(1U) == 0x8000'0000U);
    STATIC_REQUIRE(math::bitfield_reverse(std::uint64_t{0x0123'4567'89AB'CDEF})
                   == std::uint64_t{0xF7B3'D591'E6A2'C480});
    STATIC_REQUIRE(math::bitfield_reverse(std::int32_t{1})
                   == std::numeric_limits<std::int32_t>::min());
    STATIC_REQUIRE(math::bitfield_reverse(Vec2<std::uint32_t>{0x8000'0000U, 0xF})
                   == Vec2<std::uint32_t>{1, 0xF000'0000U});
}

TEST_CASE("popcount, find_lsb and find_msb follow GLSL", "[math][integer]")
{
    STATIC_REQUIRE(math::popcount(Vec4<std::uint32_t>{0, 1, 0xFF, 0xFFFF'FFFFU})
                   == Vec4<std::int32_t>{0, 1, 8, 32});
    STATIC_REQUIRE(math::popcount(Vec2<std::uint8_t>{255, 3}) == Vec2<std::int32_t>{8, 2});

    STATIC_REQUIRE(math::find_lsb(0U) == -1);
    STATIC_REQUIRE(math::find_lsb(0b1000U) == 3);
    STATIC_REQUIRE(math::find_lsb(std::int32_t{-2}) == 1);
    STATIC_REQUIRE(math::find_lsb(Vec3<std::uint64_t>{1, 0, std::uint64_t{1} << 63U})
                   == Vec3<std::int32_t>{0, -1, 63});

    STATIC_REQUIRE(math::find_msb(0U) == -1);
    STATIC_REQUIRE(math::find_msb(1U) == 0);
    STATIC_REQUIRE(math::find_msb(0x8000'0000U) == 31);
    // A negative value finds its highest clear bit
    STATIC_REQUIRE(math::find_msb(std::int32_t{-1}) == -1);
    STATIC_REQUIRE(math::find_msb(std::int32_t{-2}) == 0);
    STATIC_REQUIRE(math::find_msb(std::numeric_limits<std::int32_t>::min()) == 30);
    STATIC_REQUIRE(math::find_msb(Vec2<std::int16_t>{0x100, -0x100}) == Vec2<std::int32_t>{8, 7});
}
