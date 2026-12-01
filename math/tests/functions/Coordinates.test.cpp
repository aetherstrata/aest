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
    check_near(unit_sphere(Vec2<float>{0, HALF_PI<float>}), Vec3<float>{1, 0, 0});
}

TEST_CASE("2D polar coordinates round-trip", "[math][coordinates]")
{
    const Vec2<float> p{-3, 4};
    const Vec2<float> coordinates = polar(p);
    CHECK_THAT(coordinates.y(), WithinAbs(5, 1e-6));
    check_near(euclidean(coordinates), p);

    // The angle runs from +x toward +y, the distance comes second
    check_near(polar(Vec2<float>{2, 0}), Vec2<float>{0, 2});
    check_near(polar(Vec2<float>{0, 3}), Vec2<float>{HALF_PI<float>, 3});
    check_near(polar(Vec2<double>{0, -1}), Vec2<double>{-HALF_PI<double>, 1});
    check_near(euclidean(Vec2<float>{HALF_PI<float>, 2}), Vec2<float>{0, 2});

    // Swizzle views take it too
    const Vec3<float> v{0, 1, 1};
    check_near(polar(v.zy()), Vec2<float>{QUARTER_PI<float>, std::sqrt(2.F)});
}

TEST_CASE("polar covers each side of a 3D point", "[math][coordinates]")
{
    // Below the xz plane the latitude is negative
    check_near(polar(Vec3<float>{0, -4, 0}), Vec3<float>{-HALF_PI<float>, 0, 4});
    check_near(polar(Vec3<float>{0, -1, 1}), Vec3<float>{-QUARTER_PI<float>, 0, std::sqrt(2.F)});

    // Toward -x the longitude is negative, and behind the origin it is pi
    check_near(polar(Vec3<float>{-1, 0, 0}), Vec3<float>{0, -HALF_PI<float>, 1});
    check_near(polar(Vec3<float>{0, 0, -2}), Vec3<float>{0, PI<float>, 2});

    // Double precision keeps its element type
    STATIC_REQUIRE(std::same_as<decltype(polar(Vec3<double>{})), Vec3<double>>);
    check_near(polar(Vec3<double>{1, 0, 1}), Vec3<double>{0, QUARTER_PI<double>, std::sqrt(2.0)});

    // Swizzle views give a vector of their size
    const Vec4<float> v{3, 0, 0, 7};
    STATIC_REQUIRE(std::same_as<decltype(polar(v.zyx())), Vec3<float>>);
    check_near(polar(v.zyx()), Vec3<float>{0, 0, 3});
    check_near(polar(v.xyz()), Vec3<float>{0, HALF_PI<float>, 3});
    const float radius = std::sqrt(58.F); // of (7, 3, 0)
    check_near(polar(v.wxy()), Vec3<float>{std::asin(3.F / radius), HALF_PI<float>, radius});
}

TEST_CASE("euclidean turns 3D polar coordinates into the point", "[math][coordinates]")
{
    check_near(euclidean(Vec3<float>{0, 0, 2}), Vec3<float>{0, 0, 2});
    check_near(euclidean(Vec3<float>{HALF_PI<float>, 0, 5}), Vec3<float>{0, 5, 0});
    check_near(euclidean(Vec3<float>{0, -HALF_PI<float>, 3}), Vec3<float>{-3, 0, 0});
    check_near(euclidean(Vec3<float>{-QUARTER_PI<float>, PI<float>, std::sqrt(2.F)}),
               Vec3<float>{0, -1, -1});

    // A zero distance is the origin, whatever the angles
    check_near(euclidean(Vec3<float>{1, 2, 0}), Vec3<float>{0, 0, 0});

    // Every octant comes back from polar()
    for (const float x : {-2.F, 3.F})
        for (const float y : {-1.F, 0.5F})
            for (const float z : {-4.F, 1.F})
                check_near(euclidean(polar(Vec3<float>{x, y, z})), Vec3<float>{x, y, z});

    // Swizzle views give a vector of their size
    const Vec3<float> c{5, HALF_PI<float>, 0};
    STATIC_REQUIRE(std::same_as<decltype(euclidean(c.yzx())), Vec3<float>>);
    check_near(euclidean(c.yzx()), Vec3<float>{0, 5, 0});
}

TEST_CASE("unit_sphere gives the unit vector of the angles", "[math][coordinates]")
{
    check_near(unit_sphere(Vec2<float>{0, 0}), Vec3<float>{0, 0, 1});
    check_near(unit_sphere(Vec2<float>{0, -HALF_PI<float>}), Vec3<float>{-1, 0, 0});

    // At the poles the longitude does not matter
    check_near(unit_sphere(Vec2<float>{HALF_PI<float>, 1.234F}), Vec3<float>{0, 1, 0});
    check_near(unit_sphere(Vec2<float>{-HALF_PI<float>, -2.5F}), Vec3<float>{0, -1, 0});

    // It is euclidean() at distance 1, so always of unit length
    const Vec2<float> angles{0.3F, -2.1F};
    check_near(unit_sphere(angles), euclidean(Vec3<float>{angles.x(), angles.y(), 1}));
    CHECK_THAT(length(unit_sphere(angles)), WithinAbs(1, 1e-6));

    // The 3D result keeps the element type
    STATIC_REQUIRE(std::same_as<decltype(unit_sphere(Vec2<double>{})), Vec3<double>>);

    // Swizzle views take it too
    const Vec3<float> v{0, 7, HALF_PI<float>};
    check_near(unit_sphere(v.xz()), Vec3<float>{1, 0, 0});
    check_near(unit_sphere(v.zx()), Vec3<float>{0, 1, 0});
}

TEST_CASE("euclidean turns 2D polar coordinates into the point", "[math][coordinates]")
{
    check_near(euclidean(Vec2<float>{0, 3}), Vec2<float>{3, 0});
    check_near(euclidean(Vec2<float>{PI<float>, 2}), Vec2<float>{-2, 0});
    check_near(euclidean(Vec2<float>{-HALF_PI<float>, 4}), Vec2<float>{0, -4});
    check_near(euclidean(Vec2<float>{QUARTER_PI<float>, std::sqrt(2.F)}), Vec2<float>{1, 1});

    // The origin has angle 0, and a zero distance is the origin again
    check_near(polar(Vec2<float>{0, 0}), Vec2<float>{0, 0});
    check_near(euclidean(Vec2<float>{1.5F, 0}), Vec2<float>{0, 0});

    // Every quadrant comes back from polar()
    for (const float x : {-2.F, 3.F})
        for (const float y : {-1.F, 0.5F})
            check_near(euclidean(polar(Vec2<float>{x, y})), Vec2<float>{x, y});

    // Swizzle views give a vector of their size
    const Vec3<float> w{2, 0, PI<float>};
    STATIC_REQUIRE(std::same_as<decltype(euclidean(w.zx())), Vec2<float>>);
    check_near(euclidean(w.zx()), Vec2<float>{-2, 0});
    STATIC_REQUIRE(std::same_as<decltype(polar(w.xy())), Vec2<float>>);
    check_near(polar(w.yx()), Vec2<float>{HALF_PI<float>, 2});
}
} // namespace aest::math::tests
