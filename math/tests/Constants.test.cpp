/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Constants.test.cpp
 * @brief Unit tests for `aest.math:constants`.
 */

#include <catch2/catch_test_macros.hpp>
#include <limits>
#include <numbers>
#include <type_traits>

import aest.math;

namespace math = aest::math;

TEST_CASE("constants are variable templates of float by default", "[math][constants]")
{
    STATIC_REQUIRE(std::is_same_v<decltype(math::PI<>), const float>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::PI<double>), const double>);
    STATIC_REQUIRE(math::PI<double> == std::numbers::pi);
    STATIC_REQUIRE(math::E<double> == std::numbers::e);
    STATIC_REQUIRE(math::EPSILON<> == std::numeric_limits<float>::epsilon());
    STATIC_REQUIRE(math::ZERO<double> == 0.0);
    STATIC_REQUIRE(math::ONE<> == 1.F);
}

TEST_CASE("derived constants agree with their definitions", "[math][constants]")
{
    // Scaling by a power of 2 is exact, so these hold bit for bit
    STATIC_REQUIRE(math::TWO_PI<double> == 2 * std::numbers::pi);
    STATIC_REQUIRE(math::HALF_PI<double> == std::numbers::pi / 2);
    STATIC_REQUIRE(math::QUARTER_PI<double> == std::numbers::pi / 4);
    STATIC_REQUIRE(math::TWO_PI<float> == 2 * std::numbers::pi_v<float>);
    STATIC_REQUIRE(math::ONE_OVER_TWO_PI<double> == std::numbers::inv_pi / 2);
    STATIC_REQUIRE(math::TWO_OVER_PI<double> == 2 * std::numbers::inv_pi);
    STATIC_REQUIRE(math::FOUR_OVER_PI<double> == 4 * std::numbers::inv_pi);
    STATIC_REQUIRE(math::TWO_OVER_ROOT_PI<double> == 2 * std::numbers::inv_sqrtpi);
    STATIC_REQUIRE(math::ONE_OVER_ROOT_TWO<double> == std::numbers::sqrt2 / 2);

    // The others match their value to the last bit or one off it
    const auto near = [](const double value, const double expected) {
        constexpr double tolerance = 2 * std::numeric_limits<double>::epsilon();
        const double difference    = value - expected;
        return (difference < 0 ? -difference : difference) <= tolerance * expected;
    };
    CHECK(near(math::THREE_OVER_TWO_PI<double>, 1.5 * std::numbers::pi));
    CHECK(near(math::ROOT_PI<double> * math::ROOT_PI<double>, std::numbers::pi));
    CHECK(near(math::ROOT_HALF_PI<double> * math::ROOT_HALF_PI<double>, std::numbers::pi / 2));
    CHECK(near(math::ROOT_TWO_PI<double> * math::ROOT_TWO_PI<double>, 2 * std::numbers::pi));
    CHECK(near(math::ROOT_LN_FOUR<double> * math::ROOT_LN_FOUR<double>, 2 * std::numbers::ln2));
    CHECK(near(math::ROOT_FIVE<double> * math::ROOT_FIVE<double>, 5));
    CHECK(near(math::GOLDEN_RATIO<double>, (1 + math::ROOT_FIVE<double>) / 2));
    CHECK(near(math::THIRD<double> * 3, 1));
    CHECK(near(math::TWO_THIRDS<double>, 2 * math::THIRD<double>));
    CHECK(near(-math::LN_LN_TWO<double>, 0.36651292058166432701));
    CHECK(near(math::COS_ONE_OVER_TWO<double>, 0.87758256189037271612));
}
