/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Trigonometric.test.cpp
 * @brief Unit tests for `aest.math:trigonometric`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>

import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Vec2f;
using math::Vec3d;
using math::Vec4f;

TEST_CASE("radians and degrees convert at compile time", "[math][trigonometric]")
{
    STATIC_REQUIRE(math::radians(180.0) == math::PI<double>);
    STATIC_REQUIRE(math::degrees(math::PI<double>) == 180.0);
    STATIC_REQUIRE(math::radians(Vec2f{90, -360}) == Vec2f{math::HALF_PI<>, -math::TWO_PI<>});
    STATIC_REQUIRE(math::degrees(Vec2f{math::HALF_PI<>, 0}) == Vec2f{90, 0});
}

TEST_CASE("trigonometric functions work on scalars and vectors", "[math][trigonometric]")
{
    const Vec3d angles{0, math::HALF_PI<double>, math::PI<double>};
    const Vec3d sines   = sin(angles);
    const Vec3d cosines = cos(angles);
    const Vec3d expectedSines{0, 1, 0};
    const Vec3d expectedCosines{1, 0, -1};
    for (std::size_t index = 0; index < 3; ++index)
    {
        CHECK_THAT(sines[index], WithinAbs(expectedSines[index], 1e-15));
        CHECK_THAT(cosines[index], WithinAbs(expectedCosines[index], 1e-15));
    }
    CHECK_THAT(math::tan(math::QUARTER_PI<double>), WithinAbs(1, 1e-15));
    CHECK_THAT(math::asin(1.0), WithinAbs(math::HALF_PI<double>, 1e-15));
    CHECK_THAT(math::acos(-1.0), WithinAbs(math::PI<double>, 1e-15));
    CHECK_THAT(math::atan(1.0), WithinAbs(math::QUARTER_PI<double>, 1e-15));
    CHECK(math::sinh(0.F) == 0.F);
    CHECK(math::cosh(0.F) == 1.F);
    CHECK(math::tanh(0.F) == 0.F);
    CHECK(math::asinh(0.F) == 0.F);
    CHECK(math::acosh(1.F) == 0.F);
    CHECK(math::atanh(0.F) == 0.F);
}

TEST_CASE("atan of two arguments finds the quadrant", "[math][trigonometric]")
{
    const Vec4f y{1, 1, -1, -1};
    const Vec4f x{1, -1, -1, 1};
    const Vec4f angles = atan(y, x);
    const Vec4f expected{math::QUARTER_PI<>, 3 * math::QUARTER_PI<>, -3 * math::QUARTER_PI<>,
                         -math::QUARTER_PI<>};
    for (std::size_t index = 0; index < 4; ++index)
        CHECK_THAT(angles[index], WithinAbs(expected[index], 1e-6));
    CHECK(math::atan(0.F, -1.F) == math::PI<>);
}
