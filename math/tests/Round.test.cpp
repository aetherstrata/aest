/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Round.test.cpp
 * @brief Unit tests for `aest.math:round`.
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
 * @brief Whether math::bit_ceil() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasBitCeil = requires(const G& x) { math::bit_ceil(x); };

/**
 * @brief Whether math::round_power_of_two() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasRoundPowerOfTwo = requires(const G& x) { math::round_power_of_two(x); };

/**
 * @brief Whether math::is_multiple() accepts arguments of types @p G and @p M.
 * @tparam G The value type
 * @tparam M The multiple type
 */
template <typename G, typename M>
concept HasIsMultiple = requires(const G& x, const M& m) { math::is_multiple(x, m); };
} // namespace

TEST_CASE("the rounding functions take the types they allow", "[math][round]")
{
    // Like std::bit_ceil, unsigned elements only, and std::bit_ceil serves scalars
    STATIC_REQUIRE(HasBitCeil<Vec2<std::uint32_t>>);
    STATIC_REQUIRE(!HasBitCeil<Vec2<std::int32_t>>);
    STATIC_REQUIRE(!HasBitCeil<std::uint32_t>);
    STATIC_REQUIRE(!HasBitCeil<Vec2<float>>);

    STATIC_REQUIRE(HasRoundPowerOfTwo<std::uint32_t>);
    STATIC_REQUIRE(HasRoundPowerOfTwo<Vec2<std::int8_t>>);
    STATIC_REQUIRE(!HasRoundPowerOfTwo<float>);

    STATIC_REQUIRE(HasIsMultiple<std::int32_t, std::int32_t>);
    STATIC_REQUIRE(HasIsMultiple<Vec2<std::int32_t>, std::int32_t>);
    STATIC_REQUIRE(!HasIsMultiple<std::int32_t, Vec2<std::int32_t>>);
    STATIC_REQUIRE(!HasIsMultiple<Vec2<float>, float>);
}

TEST_CASE("the power-of-two functions of <bit> work per component", "[math][round]")
{
    STATIC_REQUIRE(math::has_single_bit(Vec4<std::uint32_t>{0, 1, 6, 8})
                   == Vec4<bool>{false, true, false, true});
    STATIC_REQUIRE(math::has_single_bit(Vec2<std::uint8_t>{128, 127}) == Vec2<bool>{true, false});

    STATIC_REQUIRE(math::bit_ceil(Vec4<std::uint32_t>{0, 1, 5, 0x8000'0000U})
                   == Vec4<std::uint32_t>{1, 1, 8, 0x8000'0000U});

    STATIC_REQUIRE(math::bit_floor(Vec4<std::uint8_t>{0, 1, 5, 255})
                   == Vec4<std::uint8_t>{0, 1, 4, 128});
}

TEST_CASE("round_power_of_two rounds the magnitude and keeps the sign", "[math][round]")
{
    // Halfway, the smaller power wins
    STATIC_REQUIRE(math::round_power_of_two(0U) == 0U);
    STATIC_REQUIRE(math::round_power_of_two(5U) == 4U);
    STATIC_REQUIRE(math::round_power_of_two(6U) == 4U);
    STATIC_REQUIRE(math::round_power_of_two(7U) == 8U);
    STATIC_REQUIRE(math::round_power_of_two(std::uint8_t{200}) == 128);
    STATIC_REQUIRE(math::round_power_of_two(Vec3<std::int32_t>{-7, 3, 1})
                   == Vec3<std::int32_t>{-8, 2, 1});
}

TEST_CASE("integer multiples round towards their side", "[math][round]")
{
    STATIC_REQUIRE(math::is_multiple(12, 4));
    STATIC_REQUIRE(!math::is_multiple(13U, 4U));
    STATIC_REQUIRE(math::is_multiple(Vec3<std::int32_t>{-6, 7, 0}, 3)
                   == Vec3<bool>{true, false, true});

    STATIC_REQUIRE(math::ceil_multiple(Vec4<std::int32_t>{7, 8, -7, 0}, 4)
                   == Vec4<std::int32_t>{8, 8, -4, 0});
    STATIC_REQUIRE(math::floor_multiple(Vec4<std::int32_t>{7, 8, -7, -8}, 4)
                   == Vec4<std::int32_t>{4, 8, -8, -8});
    STATIC_REQUIRE(math::ceil_multiple(0U, 16U) == 0U);
    STATIC_REQUIRE(math::ceil_multiple(17U, 16U) == 32U);
    STATIC_REQUIRE(math::floor_multiple(31U, 16U) == 16U);
    STATIC_REQUIRE(math::ceil_multiple(Vec2<std::int32_t>{5, 5}, Vec2<std::int32_t>{2, 3})
                   == Vec2<std::int32_t>{6, 6});

    // Halfway, away from zero
    STATIC_REQUIRE(math::round_multiple(Vec4<std::int32_t>{5, 4, -5, -6}, 10)
                   == Vec4<std::int32_t>{10, 0, -10, -10});
    STATIC_REQUIRE(math::round_multiple(std::uint8_t{240}, std::uint8_t{100}) == 200);
}

TEST_CASE("floating-point multiples round as the integer ones", "[math][round]")
{
    CHECK(math::ceil_multiple(Vec4<float>{3.5F, 4, -3.5F, 0}, 2.F) == Vec4<float>{4, 4, -2, 0});
    CHECK(math::floor_multiple(Vec4<float>{3.5F, 4, -3.5F, -4}, 2.F) == Vec4<float>{2, 4, -4, -4});
    CHECK(math::round_multiple(Vec4<float>{2.9F, 3, -3, -2.9F}, 2.F) == Vec4<float>{2, 4, -4, -2});
    CHECK(math::floor_multiple(0.75, 0.25) == 0.75);
    CHECK(math::ceil_multiple(Vec2<float>{1, 1}, Vec2<float>{0.5F, 3}) == Vec2<float>{1, 3});
}
