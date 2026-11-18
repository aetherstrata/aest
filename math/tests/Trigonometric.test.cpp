/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Trigonometric.test.cpp
 * @brief Unit tests for `aest.math:trigonometric`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;

namespace
{
/**
 * @brief Whether sin() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasSin = requires(const G& x) { sin(x); };
} // namespace

TEST_CASE("radians and degrees convert at compile time", "[math][trigonometric]")
{
    STATIC_REQUIRE(radians(180.0) == PI<double>);
    STATIC_REQUIRE(degrees(PI<double>) == 180.0);
    STATIC_REQUIRE(radians(Vec2<float>{90, -360}) == Vec2<float>{HALF_PI<>, -TWO_PI<>});
    STATIC_REQUIRE(degrees(Vec2<float>{HALF_PI<>, 0}) == Vec2<float>{90, 0});
}

TEST_CASE("only radians and degrees take scalars", "[math][trigonometric]")
{
    STATIC_REQUIRE(HasSin<Vec3<double>>);
    STATIC_REQUIRE(!HasSin<double>);
    STATIC_REQUIRE(!HasSin<Vec3<std::int32_t>>);
    STATIC_REQUIRE(std::is_same_v<decltype(radians(1.F)), float>);
    STATIC_REQUIRE(std::is_same_v<decltype(radians(Vec2<float>{})), Vec2<float>>);
}

TEST_CASE("trigonometric functions work component by component", "[math][trigonometric]")
{
    const Vec3<double> angles{0, HALF_PI<double>, PI<double>};
    const Vec3<double> sines   = sin(angles);
    const Vec3<double> cosines = cos(angles);
    const Vec3<double> expectedSines{0, 1, 0};
    const Vec3<double> expectedCosines{1, 0, -1};
    for (const auto [sine, cosine, expectedSine, expectedCosine] :
         std::views::zip(sines, cosines, expectedSines, expectedCosines))
    {
        CHECK_THAT(sine, WithinAbs(expectedSine, 1e-15));
        CHECK_THAT(cosine, WithinAbs(expectedCosine, 1e-15));
    }
    CHECK_THAT(tan(Vec2<float>{QUARTER_PI<>, 0}).x(), WithinAbs(1, 1e-6));
    CHECK_THAT(asin(Vec2<float>{1, 0}).x(), WithinAbs(HALF_PI<>, 1e-6));
    CHECK_THAT(acos(Vec2<float>{-1, 1}).x(), WithinAbs(PI<>, 1e-6));
    CHECK_THAT(atan(Vec2<float>{1, 0}).x(), WithinAbs(QUARTER_PI<>, 1e-6));
    CHECK(sinh(Vec2<float>{}) == Vec2<float>{});
    CHECK(cosh(Vec2<float>{}) == Vec2<float>{1, 1});
    CHECK(tanh(Vec2<float>{}) == Vec2<float>{});
    CHECK(asinh(Vec2<float>{}) == Vec2<float>{});
    CHECK(acosh(Vec2<float>{1, 1}) == Vec2<float>{});
    CHECK(atanh(Vec2<float>{}) == Vec2<float>{});
}

TEST_CASE("atan of two arguments finds the quadrant", "[math][trigonometric]")
{
    const Vec4<float> y{1, 1, -1, -1};
    const Vec4<float> x{1, -1, -1, 1};
    const Vec4<float> angles = atan(y, x);
    const Vec4<float> expected{QUARTER_PI<>, 3 * QUARTER_PI<>, -3 * QUARTER_PI<>, -QUARTER_PI<>};
    for (const auto [angle, expectedAngle] : std::views::zip(angles, expected))
        CHECK_THAT(angle, WithinAbs(expectedAngle, 1e-6));
    CHECK(atan(Vec2<float>{0, 0}, Vec2<float>{-1, -1}) == Vec2<float>{PI<>, PI<>});
}
} // namespace aest::math::tests
