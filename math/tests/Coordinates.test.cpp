/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Coordinates.test.cpp
 * @brief Unit tests for `aest.math:coordinates`.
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
 * @brief Checks that two vector-like values are close, component by component.
 * @tparam A The type of @p value
 * @tparam B The type of @p expected, of the same size
 * @param[in] value The value to check
 * @param[in] expected The expected value
 */
template <VectorLike A, VectorLike B>
void check_near(const A& value, const B& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-5));
}
} // namespace
TEST_CASE("polar coordinates round-trip", "[math][coordinates]")
{
    const Vec3<float> p{1, 2, -3};
    const Vec3<float> coordinates = polar(p);
    CHECK_THAT(coordinates.z(), WithinAbs(length(p), 1e-6));
    check_near(euclidean(coordinates), p);

    // Latitude above the xz plane, longitude from +z toward +x
    check_near(polar(Vec3<float>{0, 0, 2}), Vec3<float>{0, 0, 2});
    check_near(polar(Vec3<float>{3, 0, 0}), Vec3<float>{0, HALF_PI<float>, 3});
    check_near(polar(Vec3<float>{0, 5, 0}), Vec3<float>{HALF_PI<float>, 0, 5});
    check_near(euclidean(Vec2<float>{0, HALF_PI<float>}), Vec3<float>{1, 0, 0});
}
} // namespace aest::math::tests
