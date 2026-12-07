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

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;

namespace
{
/**
 * @brief Checks that two vectors are close, component by component.
 * @tparam N The number of components
 * @param[in] value The vector to check
 * @param[in] expected The expected vector
 */
template <std::size_t N>
void check_near(const Vector<float, N>& value, const Vector<float, N>& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-5));
}

/**
 * @brief Whether Plane::through() takes a point and a normal of these types.
 * @tparam P The type of the point
 * @tparam M The type of the normal
 */
template <typename P, typename M>
concept ThroughTakes =
    requires(const P& point, const M& normal) { Plane<float>::through(point, normal); };

/// A triangle in the plane z = 0.
constexpr Triangle<float> TRIANGLE{{0, 0, 0}, {2, 0, 0}, {0, 2, 0}};
} // namespace

TEST_CASE("shapes are 3D by default and their parts are kinds", "[math][intersect]")
{
    STATIC_REQUIRE(std::is_same_v<Ray<float>, Ray<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<Plane<double>, Plane<double, 3>>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Ray<float>>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Triangle<float>>);
    STATIC_REQUIRE(Ray<float>{{1, 2, 3}, {0, 0, 2}}.at(1.5F) == Vec3{1.F, 2.F, 6.F});
    STATIC_REQUIRE(Plane<float>::through({0, 0, 3}, {0, 0, 2}).distance == 6);

    // Each part is of the kind its role always has, in any dimension
    STATIC_REQUIRE(std::is_same_v<decltype(Ray<float>::origin), Point<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Ray<float>::direction), Direction<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Line<float, 2>::origin), Point<float, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Line<float, 2>::direction), Direction<float, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Segment<float>::end), Point<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Plane<float>::normal), Normal<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Sphere<float, 2>::center), Point<float, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Triangle<float>::a), Point<float, 3>>);

    STATIC_REQUIRE(std::is_same_v<decltype(Ray<float, 4>::origin), Point<float, 4>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Plane<float, 4>::normal), Normal<float, 4>>);
    STATIC_REQUIRE(Ray<float, 4>{{1, 2, 3, 4}, {0, 0, 0, 2}}.at(1.5F) == Vec4{1.F, 2.F, 3.F, 7.F});

    // Plain vectors build them, and deduce their type
    constexpr Vec3 corner{1.F, 0.F, 0.F};
    STATIC_REQUIRE(std::is_same_v<decltype(Ray{corner, corner}), Ray<float, 3>>);
    STATIC_REQUIRE(
        std::is_same_v<decltype(Segment{Vec2{0.0, 1.0}, Vec2{1.0, 0.0}}), Segment<double, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Triangle{corner, corner, corner}), Triangle<float>>);

    // So arithmetic on the parts keeps the kind
    STATIC_REQUIRE(std::is_same_v<decltype(TRIANGLE.b - TRIANGLE.a), Direction<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Ray<float>{}.at(1.F)), Point<float, 3>>);
}

TEST_CASE("a plane through a point takes the point first", "[math][intersect]")
{
    STATIC_REQUIRE(ThroughTakes<Point<float, 3>, Normal<float, 3>>);
    STATIC_REQUIRE(ThroughTakes<Vec3<float>, Vec3<float>>);
    STATIC_REQUIRE(ThroughTakes<Point<float, 3>, Direction<float, 3>>);

    // Marked the wrong way round, it does not compile
    STATIC_REQUIRE(!ThroughTakes<Normal<float, 3>, Point<float, 3>>);
    STATIC_REQUIRE(
        Plane<float>::through(point(Vec3{0.F, 0.F, 3.F}), normal(Vec3{0.F, 0.F, 2.F})).distance
        == 6);
}

TEST_CASE("rays and lines meet planes", "[math][intersect]")
{
    constexpr Plane<float> floor = Plane<float>::through({0, 0, 1}, {0, 0, 2});
    STATIC_REQUIRE(*intersect(Ray<float>{{0, 0, 5}, {0, 0, -2}}, floor) == 2);
    STATIC_REQUIRE(!intersect(Ray<float>{{0, 0, 5}, {0, 0, 1}}, floor));
    STATIC_REQUIRE(!intersect(Ray<float>{{0, 0, 5}, {1, 0, 0}}, floor));
    STATIC_REQUIRE(*intersect(Line<float>{{0, 0, 5}, {0, 0, 1}}, floor) == -4);

    // In 2D, a plane is a line
    constexpr Plane<float, 2> wall{{1, 0}, 3};
    STATIC_REQUIRE(*intersect(Ray<float, 2>{{0, 0}, {1, 1}}, wall) == 3);
}

TEST_CASE("rays and lines cross spheres", "[math][intersect]")
{
    const Sphere<float> sphere{{0, 0, 10}, 2};
    CHECK_THAT(*intersect(Ray<float>{{0, 0, 0}, {0, 0, 1}}, sphere), WithinAbs(8, 1e-6));
    CHECK_THAT(*intersect(Ray<float>{{0, 0, 0}, {0, 0, 4}}, sphere), WithinAbs(2, 1e-6));
    CHECK(!intersect(Ray<float>{{0, 0, 0}, {0, 0, -1}}, sphere));
    CHECK(!intersect(Ray<float>{{0, 3, 0}, {0, 0, 1}}, sphere));

    // From inside, the ray leaves
    CHECK_THAT(*intersect(Ray<float>{{0, 0, 10}, {0, 0, 1}}, sphere), WithinAbs(2, 1e-6));

    const auto hits = intersect(Line<float>{{0, 0, 0}, {0, 0, 1}}, sphere);
    REQUIRE(hits);
    CHECK_THAT(hits->entry, WithinAbs(8, 1e-6));
    CHECK_THAT(hits->exit, WithinAbs(12, 1e-6));
    const auto behind = intersect(Line<float>{{0, 0, 20}, {0, 0, 1}}, sphere);
    REQUIRE(behind);
    CHECK_THAT(behind->entry, WithinAbs(-12, 1e-6));

    // A tangent touches once
    const auto touch = intersect(Line<float>{{2, 0, 0}, {0, 0, 1}}, sphere);
    REQUIRE(touch);
    CHECK(touch->entry == touch->exit);
}

TEST_CASE("rays and lines meet triangles from either side", "[math][intersect]")
{
    constexpr auto hit = intersect(Ray<float>{{0.5F, 1, 3}, {0, 0, -1}}, TRIANGLE);
    STATIC_REQUIRE(hit);
    STATIC_REQUIRE(hit->distance == 3);
    STATIC_REQUIRE(hit->barycentric == Vec2{0.25F, 0.5F});

    const auto below = intersect(Ray<float>{{0.5F, 1, -3}, {0, 0, 2}}, TRIANGLE);
    REQUIRE(below);
    CHECK_THAT(below->distance, WithinAbs(1.5, 1e-6));

    CHECK(!intersect(Ray<float>{{0.5F, 1, 3}, {0, 0, 1}}, TRIANGLE));
    CHECK(!intersect(Ray<float>{{1.5F, 1.5F, 3}, {0, 0, -1}}, TRIANGLE));
    CHECK(!intersect(Ray<float>{{-1, 1, 3}, {0, 0, -1}}, TRIANGLE));
    CHECK(!intersect(Ray<float>{{0.5F, 1, 0}, {1, 0, 0}}, TRIANGLE));

    const auto line = intersect(Line<float>{{0.5F, 1, 3}, {0, 0, 1}}, TRIANGLE);
    REQUIRE(line);
    CHECK_THAT(line->distance, WithinAbs(-3, 1e-6));

    // The barycentric coordinates give the point back
    const Ray<float> ray{{0.2F, 0.7F, 4}, {0.05F, -0.1F, -1}};
    const auto slanted = intersect(ray, TRIANGLE);
    REQUIRE(slanted);
    const float u = slanted->barycentric.x();
    const float v = slanted->barycentric.y();
    check_near(ray.at(slanted->distance),
               TRIANGLE.a * (1 - u - v) + TRIANGLE.b * u + TRIANGLE.c * v);
}

TEST_CASE("closest points on lines, rays, segments and planes", "[math][intersect]")
{
    constexpr Vec3 point{1.F, 5.F, 3.F};
    STATIC_REQUIRE(closest_point(Line<float>{{0, 0, 0}, {0, 2, 0}}, point) == Vec3{0.F, 5.F, 0.F});
    STATIC_REQUIRE(closest_point(Ray<float>{{0, 7, 0}, {0, 2, 0}}, point) == Vec3{0.F, 7.F, 0.F});
    STATIC_REQUIRE(closest_point(Segment<float>{{0, 0, 0}, {0, 4, 0}}, point)
                   == Vec3{0.F, 4.F, 0.F});
    STATIC_REQUIRE(closest_point(Segment<float>{{0, 0, 0}, {0, 8, 0}}, point)
                   == Vec3{0.F, 5.F, 0.F});
    STATIC_REQUIRE(closest_point(Segment<float>{{0, 6, 0}, {0, 8, 0}}, point)
                   == Vec3{0.F, 6.F, 0.F});
    STATIC_REQUIRE(closest_point(Plane<float>{{0, 0, 2}, 2}, point) == Vec3{1.F, 5.F, 1.F});

    STATIC_REQUIRE(closest_point(Segment<float, 2>{{0, 0}, {4, 0}}, Vec2{1.F, 3.F})
                   == Vec2{1.F, 0.F});

    // A point, which pipes as one, in the dimensions with kinds
    STATIC_REQUIRE(std::is_same_v<decltype(closest_point(Line<float>{}, point)), Point<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(closest_point(Ray<float>{}, point)), Point<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(closest_point(Segment<float, 2>{}, Vec2{1.F, 3.F})),
                                  Point<float, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(closest_point(Plane<float>{}, point)), Point<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(closest_point(Segment<float, 4>{}, Vec4<float>{})),
                                  Point<float, 4>>);
    STATIC_REQUIRE(
        closest_point(Segment<float, 4>{{0, 0, 0, 0}, {0, 4, 0, 0}}, Vec4{1.F, 5.F, 3.F, 0.F})
        == Vec4{0.F, 4.F, 0.F, 0.F});
}

TEST_CASE("triangle_normal faces the counterclockwise side", "[math][intersect]")
{
    STATIC_REQUIRE(std::is_same_v<decltype(triangle_normal(TRIANGLE)), Normal<float, 3>>);
    check_near(triangle_normal(TRIANGLE), Vec3{0.F, 0.F, 1.F});
    check_near(triangle_normal(Triangle<float>{TRIANGLE.a, TRIANGLE.c, TRIANGLE.b}),
               Vec3{0.F, 0.F, -1.F});
}
} // namespace aest::math::tests
