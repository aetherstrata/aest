/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Intersect.test.cpp
 * @brief Unit tests for `aest.math:intersect`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Line;
using math::Plane;
using math::Ray;
using math::Segment;
using math::Sphere;
using math::Triangle;
using math::Vec2;
using math::Vec3;

namespace
{
/**
 * @brief Checks that two vectors are close, component by component.
 * @tparam N The number of components
 * @param[in] value The vector to check
 * @param[in] expected The expected vector
 */
template <std::size_t N>
void check_near(const math::Vector<float, N>& value, const math::Vector<float, N>& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-5));
}

constexpr Triangle<float> TRIANGLE{
    {0, 0, 0}, {2, 0, 0}, {0, 2, 0}}; ///< A triangle in the plane z = 0.
} // namespace

TEST_CASE("shapes are aggregates in 3D by default", "[math][intersect]")
{
    STATIC_REQUIRE(std::is_same_v<Ray<float>, math::Ray<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<math::Plane<double>, math::Plane<double, 3>>);
    STATIC_REQUIRE(std::is_aggregate_v<Ray<float>>);
    STATIC_REQUIRE(std::is_aggregate_v<Triangle<float>>);
    STATIC_REQUIRE(Ray<float>{{1, 2, 3}, {0, 0, 2}}.at(1.5F) == Vec3<float>{1, 2, 6});
    STATIC_REQUIRE(Plane<float>::through({0, 0, 3}, {0, 0, 2}).distance == 6);
}

TEST_CASE("rays and lines meet planes", "[math][intersect]")
{
    constexpr Plane<float> floor = Plane<float>::through({0, 0, 1}, {0, 0, 2});
    STATIC_REQUIRE(*math::intersect(Ray<float>{{0, 0, 5}, {0, 0, -2}}, floor) == 2);
    STATIC_REQUIRE(!math::intersect(Ray<float>{{0, 0, 5}, {0, 0, 1}}, floor));
    STATIC_REQUIRE(!math::intersect(Ray<float>{{0, 0, 5}, {1, 0, 0}}, floor));
    STATIC_REQUIRE(*math::intersect(Line<float>{{0, 0, 5}, {0, 0, 1}}, floor) == -4);

    // In 2D, a plane is a line
    constexpr math::Plane<float, 2> wall{{1, 0}, 3};
    STATIC_REQUIRE(*math::intersect(math::Ray<float, 2>{{0, 0}, {1, 1}}, wall) == 3);
}

TEST_CASE("rays and lines cross spheres", "[math][intersect]")
{
    const Sphere<float> sphere{{0, 0, 10}, 2};
    CHECK_THAT(*math::intersect(Ray<float>{{0, 0, 0}, {0, 0, 1}}, sphere), WithinAbs(8, 1e-6));
    CHECK_THAT(*math::intersect(Ray<float>{{0, 0, 0}, {0, 0, 4}}, sphere), WithinAbs(2, 1e-6));
    CHECK(!math::intersect(Ray<float>{{0, 0, 0}, {0, 0, -1}}, sphere));
    CHECK(!math::intersect(Ray<float>{{0, 3, 0}, {0, 0, 1}}, sphere));

    // From inside, the ray leaves
    CHECK_THAT(*math::intersect(Ray<float>{{0, 0, 10}, {0, 0, 1}}, sphere), WithinAbs(2, 1e-6));

    const auto hits = math::intersect(Line<float>{{0, 0, 0}, {0, 0, 1}}, sphere);
    REQUIRE(hits);
    CHECK_THAT(hits->entry, WithinAbs(8, 1e-6));
    CHECK_THAT(hits->exit, WithinAbs(12, 1e-6));
    const auto behind = math::intersect(Line<float>{{0, 0, 20}, {0, 0, 1}}, sphere);
    REQUIRE(behind);
    CHECK_THAT(behind->entry, WithinAbs(-12, 1e-6));

    // A tangent touches once
    const auto touch = math::intersect(Line<float>{{2, 0, 0}, {0, 0, 1}}, sphere);
    REQUIRE(touch);
    CHECK(touch->entry == touch->exit);
}

TEST_CASE("rays and lines meet triangles from either side", "[math][intersect]")
{
    constexpr auto hit = math::intersect(Ray<float>{{0.5F, 1, 3}, {0, 0, -1}}, TRIANGLE);
    STATIC_REQUIRE(hit);
    STATIC_REQUIRE(hit->distance == 3);
    STATIC_REQUIRE(hit->barycentric == Vec2<float>{0.25F, 0.5F});

    const auto below = math::intersect(Ray<float>{{0.5F, 1, -3}, {0, 0, 2}}, TRIANGLE);
    REQUIRE(below);
    CHECK_THAT(below->distance, WithinAbs(1.5, 1e-6));

    CHECK(!math::intersect(Ray<float>{{0.5F, 1, 3}, {0, 0, 1}}, TRIANGLE));
    CHECK(!math::intersect(Ray<float>{{1.5F, 1.5F, 3}, {0, 0, -1}}, TRIANGLE));
    CHECK(!math::intersect(Ray<float>{{-1, 1, 3}, {0, 0, -1}}, TRIANGLE));
    CHECK(!math::intersect(Ray<float>{{0.5F, 1, 0}, {1, 0, 0}}, TRIANGLE));

    const auto line = math::intersect(Line<float>{{0.5F, 1, 3}, {0, 0, 1}}, TRIANGLE);
    REQUIRE(line);
    CHECK_THAT(line->distance, WithinAbs(-3, 1e-6));

    // The barycentric coordinates give the point back
    const Ray<float> ray{{0.2F, 0.7F, 4}, {0.05F, -0.1F, -1}};
    const auto slanted = math::intersect(ray, TRIANGLE);
    REQUIRE(slanted);
    const float u = slanted->barycentric.x();
    const float v = slanted->barycentric.y();
    check_near(ray.at(slanted->distance),
               TRIANGLE.a * (1 - u - v) + TRIANGLE.b * u + TRIANGLE.c * v);
}

TEST_CASE("closest points on lines, rays, segments and planes", "[math][intersect]")
{
    constexpr Vec3<float> point{1, 5, 3};
    STATIC_REQUIRE(math::closest_point(Line<float>{{0, 0, 0}, {0, 2, 0}}, point)
                   == Vec3<float>{0, 5, 0});
    STATIC_REQUIRE(math::closest_point(Ray<float>{{0, 7, 0}, {0, 2, 0}}, point)
                   == Vec3<float>{0, 7, 0});
    STATIC_REQUIRE(math::closest_point(Segment<float>{{0, 0, 0}, {0, 4, 0}}, point)
                   == Vec3<float>{0, 4, 0});
    STATIC_REQUIRE(math::closest_point(Segment<float>{{0, 0, 0}, {0, 8, 0}}, point)
                   == Vec3<float>{0, 5, 0});
    STATIC_REQUIRE(math::closest_point(Segment<float>{{0, 6, 0}, {0, 8, 0}}, point)
                   == Vec3<float>{0, 6, 0});
    STATIC_REQUIRE(math::closest_point(Plane<float>{{0, 0, 2}, 2}, point) == Vec3<float>{1, 5, 1});

    STATIC_REQUIRE(math::closest_point(math::Segment<float, 2>{{0, 0}, {4, 0}}, Vec2<float>{1, 3})
                   == Vec2<float>{1, 0});
}

TEST_CASE("triangle_normal faces the counterclockwise side", "[math][intersect]")
{
    check_near(math::triangle_normal(TRIANGLE), Vec3<float>{0, 0, 1});
    check_near(math::triangle_normal(Triangle<float>{TRIANGLE.a, TRIANGLE.c, TRIANGLE.b}),
               Vec3<float>{0, 0, -1});
}
