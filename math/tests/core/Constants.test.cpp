/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Constants.test.cpp
 * @brief Unit tests for `aest.math:constants`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
TEST_CASE("constants are variable templates of float by default", "[math][constants]")
{
    STATIC_REQUIRE(std::is_same_v<decltype(PI<>), const float>);
    STATIC_REQUIRE(std::is_same_v<decltype(PI<double>), const double>);
    STATIC_REQUIRE(PI<double> == std::numbers::pi);
    STATIC_REQUIRE(E<double> == std::numbers::e);
    STATIC_REQUIRE(EPSILON<> == std::numeric_limits<float>::epsilon());
}

TEST_CASE("derived constants agree with their definitions", "[math][constants]")
{
    // Scaling by a power of 2 is exact, so these hold bit for bit
    STATIC_REQUIRE(TWO_PI<double> == 2 * std::numbers::pi);
    STATIC_REQUIRE(HALF_PI<double> == std::numbers::pi / 2);
    STATIC_REQUIRE(QUARTER_PI<double> == std::numbers::pi / 4);
    STATIC_REQUIRE(TWO_PI<float> == 2 * std::numbers::pi_v<float>);
    STATIC_REQUIRE(ONE_OVER_ROOT_TWO<double> == std::numbers::sqrt2 / 2);
    STATIC_REQUIRE(GOLDEN_RATIO<double> == std::numbers::phi);
}
} // namespace aest::math::tests
