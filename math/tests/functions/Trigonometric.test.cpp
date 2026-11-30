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

/**
 * @brief Whether sec() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasSec = requires(const G& x) { sec(x); };

/**
 * @brief Checks that two vectors are close, component by component.
 * @param[in] value The vector to check
 * @param[in] expected The expected vector
 */
void check_near(const Vec2<double>& value, const Vec2<double>& expected)
{
    CHECK_THAT(value.x(), WithinAbs(expected.x(), 1e-12));
    CHECK_THAT(value.y(), WithinAbs(expected.y(), 1e-12));
}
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
    const Vec4 expected{QUARTER_PI<>, 3 * QUARTER_PI<>, -3 * QUARTER_PI<>, -QUARTER_PI<>};
    for (const auto [angle, expectedAngle] : std::views::zip(angles, expected))
        CHECK_THAT(angle, WithinAbs(expectedAngle, 1e-6));
    CHECK(atan(Vec2<float>{0, 0}, Vec2<float>{-1, -1}) == Vec2<float>{PI<>, PI<>});
}

TEST_CASE("the reciprocal functions take vectors only", "[math][trigonometric]")
{
    STATIC_REQUIRE(HasSec<Vec2<double>>);
    STATIC_REQUIRE(HasSec<Vec3<float>>);
    STATIC_REQUIRE(!HasSec<double>);
    STATIC_REQUIRE(!HasSec<Vec2<std::int32_t>>);
    STATIC_REQUIRE(std::is_same_v<decltype(cot(Vec2<double>{})), Vec2<double>>);
}

TEST_CASE("the reciprocal functions invert the trigonometric ones", "[math][trigonometric]")
{
    const Vec2 angles{0.5, 1.2};
    check_near(sec(angles) * cos(angles), Vec2<double>{1, 1});
    check_near(csc(angles) * sin(angles), Vec2<double>{1, 1});
    check_near(cot(angles) * tan(angles), Vec2<double>{1, 1});
    check_near(sec(Vec2<double>{0, PI<double>}), Vec2<double>{1, -1});
    check_near(cot(Vec2<double>{QUARTER_PI<double>, HALF_PI<double>}), Vec2<double>{1, 0});

    check_near(asec(sec(angles)), angles);
    check_near(acsc(csc(angles)), angles);
    check_near(acot(cot(angles)), angles);
    // acot covers (0, π): a negative cotangent gives an obtuse angle
    check_near(acot(Vec2<double>{-1, 0}), Vec2<double>{3 * QUARTER_PI<double>, HALF_PI<double>});
}

TEST_CASE("the hyperbolic reciprocal functions invert each other", "[math][trigonometric]")
{
    const Vec2 values{0.5, 1.5};
    check_near(sech(values) * cosh(values), Vec2<double>{1, 1});
    check_near(csch(values) * sinh(values), Vec2<double>{1, 1});
    check_near(coth(values) * tanh(values), Vec2<double>{1, 1});
    check_near(sech(Vec2<double>{0, 0}), Vec2<double>{1, 1});

    check_near(asech(sech(values)), values);
    check_near(acsch(csch(values)), values);
    check_near(acoth(coth(values)), values);
}
} // namespace aest::math::tests
