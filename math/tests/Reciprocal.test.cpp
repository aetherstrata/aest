/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Reciprocal.test.cpp
 * @brief Unit tests for `aest.math:reciprocal`.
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

TEST_CASE("the reciprocal functions take vectors only", "[math][reciprocal]")
{
    STATIC_REQUIRE(HasSec<Vec2<double>>);
    STATIC_REQUIRE(HasSec<Vec3<float>>);
    STATIC_REQUIRE(!HasSec<double>);
    STATIC_REQUIRE(!HasSec<Vec2<std::int32_t>>);
    STATIC_REQUIRE(std::is_same_v<decltype(cot(Vec2<double>{})), Vec2<double>>);
}

TEST_CASE("the reciprocal functions invert the trigonometric ones", "[math][reciprocal]")
{
    const Vec2<double> angles{0.5, 1.2};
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

TEST_CASE("the hyperbolic reciprocal functions invert each other", "[math][reciprocal]")
{
    const Vec2<double> values{0.5, 1.5};
    check_near(sech(values) * cosh(values), Vec2<double>{1, 1});
    check_near(csch(values) * sinh(values), Vec2<double>{1, 1});
    check_near(coth(values) * tanh(values), Vec2<double>{1, 1});
    check_near(sech(Vec2<double>{0, 0}), Vec2<double>{1, 1});

    check_near(asech(sech(values)), values);
    check_near(acsch(csch(values)), values);
    check_near(acoth(coth(values)), values);
}
} // namespace aest::math::tests
