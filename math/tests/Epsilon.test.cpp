/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Epsilon.test.cpp
 * @brief Unit tests for `aest.math:epsilon`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace math = aest::math;
using math::Vec2;
using math::Vec3;

namespace
{
constexpr float INFINITY_F = std::numeric_limits<float>::infinity();   ///< Positive infinity.
constexpr float MAX_F      = std::numeric_limits<float>::max();        ///< Largest finite float.
constexpr float DENORM_F   = std::numeric_limits<float>::denorm_min(); ///< Smallest positive float.
constexpr float NAN_F      = std::numeric_limits<float>::quiet_NaN();  ///< A NaN.

/**
 * @brief Whether math::next_float() accepts a value and a number of ULPs.
 * @tparam G The value type
 * @tparam U The type of the number of ULPs
 */
template <typename G, typename U>
concept HasNextFloat = requires(const G& x, const U& ulps) { math::next_float(x, ulps); };
} // namespace

TEST_CASE("next_float and prev_float step one ULP", "[math][epsilon]")
{
    STATIC_REQUIRE(math::next_float(1.F) == 1.F + math::EPSILON<>);
    STATIC_REQUIRE(math::prev_float(1.F) == 1.F - math::EPSILON<> / 2);
    STATIC_REQUIRE(math::next_float(1.0) == 1.0 + math::EPSILON<double>);
    STATIC_REQUIRE(math::next_float(-1.F) == -1.F + math::EPSILON<> / 2);

    // Across zero, and on to the infinities
    STATIC_REQUIRE(math::next_float(0.F) == DENORM_F);
    STATIC_REQUIRE(math::next_float(-0.F) == DENORM_F);
    STATIC_REQUIRE(math::prev_float(0.F) == -DENORM_F);
    STATIC_REQUIRE(math::next_float(-DENORM_F) == 0);
    STATIC_REQUIRE(math::next_float(MAX_F) == INFINITY_F);
    STATIC_REQUIRE(math::next_float(INFINITY_F) == INFINITY_F);
    STATIC_REQUIRE(math::prev_float(INFINITY_F) == MAX_F);
    STATIC_REQUIRE(math::next_float(-INFINITY_F) == -MAX_F);
    STATIC_REQUIRE(math::isnan(math::next_float(Vec2<float>{NAN_F, 0}))
                   == math::Vec2<bool>{true, false});

    STATIC_REQUIRE(math::next_float(Vec2<float>{1, 0})
                   == Vec2<float>{1.F + math::EPSILON<>, DENORM_F});
    CHECK(math::next_float(1.5F) == std::nextafter(1.5F, INFINITY_F));
    CHECK(math::prev_float(-3.25) == std::nextafter(-3.25, -1e300));
}

TEST_CASE("next_float and prev_float step several ULPs", "[math][epsilon]")
{
    STATIC_REQUIRE(math::next_float(1.F, 2) == 1.F + 2 * math::EPSILON<>);
    STATIC_REQUIRE(math::next_float(1.F, -1) == math::prev_float(1.F));
    STATIC_REQUIRE(math::prev_float(1.F, 2) == 1.F - math::EPSILON<>);
    STATIC_REQUIRE(math::next_float(0.F, 3) == 3 * DENORM_F);
    STATIC_REQUIRE(math::prev_float(DENORM_F, 2) == -DENORM_F);
    STATIC_REQUIRE(math::next_float(MAX_F, 1000) == INFINITY_F);
    STATIC_REQUIRE(math::prev_float(0.F, std::numeric_limits<std::int32_t>::min()) > 0);

    // A vector of steps, one per component
    STATIC_REQUIRE(math::next_float(Vec2<float>{1, 1}, Vec2<std::int32_t>{0, 2})
                   == Vec2<float>{1, 1.F + 2 * math::EPSILON<>});

    STATIC_REQUIRE(HasNextFloat<float, std::int32_t>);
    STATIC_REQUIRE(HasNextFloat<Vec3<float>, std::int32_t>);
    STATIC_REQUIRE(HasNextFloat<Vec3<float>, Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasNextFloat<float, Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasNextFloat<Vec3<float>, Vec2<std::int32_t>>);
    STATIC_REQUIRE(!HasNextFloat<Vec3<float>, float>);
}

TEST_CASE("float_distance counts the ULPs between two numbers", "[math][epsilon]")
{
    STATIC_REQUIRE(math::float_distance(1.F, 1.F) == 0);
    STATIC_REQUIRE(math::float_distance(1.F, math::next_float(1.F, 5)) == 5);
    STATIC_REQUIRE(math::float_distance(math::next_float(1.F, 5), 1.F) == 5);
    STATIC_REQUIRE(math::float_distance(-0.F, 0.F) == 0);
    STATIC_REQUIRE(math::float_distance(-DENORM_F, DENORM_F) == 2);

    // Unsigned and as wide as the numbers, so the widest distances fit
    STATIC_REQUIRE(std::is_same_v<decltype(math::float_distance(1.F, 2.F)), std::uint32_t>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::float_distance(1.0, 2.0)), std::uint64_t>);
    STATIC_REQUIRE(math::float_distance(-INFINITY_F, INFINITY_F) == 0xFF00'0000U);
    STATIC_REQUIRE(math::float_distance(-std::numeric_limits<double>::infinity(),
                                        std::numeric_limits<double>::infinity())
                   == 0xFFE0'0000'0000'0000U);

    STATIC_REQUIRE(math::float_distance(Vec2<double>{1, 0}, Vec2<double>{math::next_float(1.0), 0})
                   == Vec2<std::uint64_t>{1, 0});
}

TEST_CASE("epsilon_equal compares within a strict tolerance", "[math][epsilon]")
{
    STATIC_REQUIRE(math::epsilon_equal(1.F, 1.05F, 0.1F));
    STATIC_REQUIRE(!math::epsilon_equal(1.F, 1.5F, 0.5F));
    STATIC_REQUIRE(math::epsilon_not_equal(1.F, 1.5F, 0.5F));
    STATIC_REQUIRE(!math::epsilon_not_equal(1.F, 1.05F, 0.1F));

    // Clang refuses to compute a NaN at compile time
    CHECK(!math::epsilon_equal(NAN_F, NAN_F, 1.F));
    CHECK(!math::epsilon_not_equal(NAN_F, 0.F, 1.F));

    STATIC_REQUIRE(math::epsilon_equal(Vec2<float>{1, 2}, Vec2<float>{1.05F, 3}, 0.1F)
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(
        math::epsilon_equal(Vec2<float>{1, 2}, Vec2<float>{1.05F, 3}, Vec2<float>{0.01F, 2})
        == Vec2<bool>{false, true});
    STATIC_REQUIRE(std::is_same_v<decltype(math::epsilon_equal(1.0, 1.0, 0.0)), bool>);
}
