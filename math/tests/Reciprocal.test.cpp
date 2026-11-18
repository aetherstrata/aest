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

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Vec2;

namespace
{
/**
 * @brief Whether math::sec() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasSec = requires(const G& x) { math::sec(x); };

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
    STATIC_REQUIRE(HasSec<math::Vec3<float>>);
    STATIC_REQUIRE(!HasSec<double>);
    STATIC_REQUIRE(!HasSec<math::Vec2<std::int32_t>>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::cot(Vec2<double>{})), Vec2<double>>);
}

TEST_CASE("the reciprocal functions invert the trigonometric ones", "[math][reciprocal]")
{
    const Vec2<double> angles{0.5, 1.2};
    check_near(math::sec(angles) * cos(angles), Vec2<double>{1, 1});
    check_near(math::csc(angles) * sin(angles), Vec2<double>{1, 1});
    check_near(math::cot(angles) * tan(angles), Vec2<double>{1, 1});
    check_near(math::sec(Vec2<double>{0, math::PI<double>}), Vec2<double>{1, -1});
    check_near(math::cot(Vec2<double>{math::QUARTER_PI<double>, math::HALF_PI<double>}),
               Vec2<double>{1, 0});

    check_near(math::asec(math::sec(angles)), angles);
    check_near(math::acsc(math::csc(angles)), angles);
    check_near(math::acot(math::cot(angles)), angles);
    // acot covers (0, π): a negative cotangent gives an obtuse angle
    check_near(math::acot(Vec2<double>{-1, 0}),
               Vec2<double>{3 * math::QUARTER_PI<double>, math::HALF_PI<double>});
}

TEST_CASE("the hyperbolic reciprocal functions invert each other", "[math][reciprocal]")
{
    const Vec2<double> values{0.5, 1.5};
    check_near(math::sech(values) * cosh(values), Vec2<double>{1, 1});
    check_near(math::csch(values) * sinh(values), Vec2<double>{1, 1});
    check_near(math::coth(values) * tanh(values), Vec2<double>{1, 1});
    check_near(math::sech(Vec2<double>{0, 0}), Vec2<double>{1, 1});

    check_near(math::asech(math::sech(values)), values);
    check_near(math::acsch(math::csch(values)), values);
    check_near(math::acoth(math::coth(values)), values);
}
