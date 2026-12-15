/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Spline.test.cpp
 * @brief Unit tests for `aest.math:spline`.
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
 * @brief Whether aest::math::CatmullRom takes a type
 * @tparam G The type to check
 */
template <typename G>
concept CurveOf = requires { typename CatmullRom<G>; };
} // namespace

TEST_CASE("curves pass through their ends", "[math][spline]")
{
    constexpr Vec3 p0{0.F, 0.F, 0.F};
    constexpr Vec3 p1{1.F, 2.F, 0.F};
    constexpr Vec3 p2{3.F, 2.F, 1.F};
    constexpr Vec3 p3{4.F, 0.F, 1.F};

    STATIC_REQUIRE(catmull_rom(p0, p1, p2, p3, 0.F) == p1);
    STATIC_REQUIRE(catmull_rom(p0, p1, p2, p3, 1.F) == p2);
    STATIC_REQUIRE(hermite(p0, p1, p2, p3, 0.F) == p0);
    STATIC_REQUIRE(hermite(p0, p1, p2, p3, 1.F) == p2);
    STATIC_REQUIRE(bezier(p0, p1, p2, p3, 0.F) == p0);
    STATIC_REQUIRE(bezier(p0, p1, p2, p3, 1.F) == p3);
    STATIC_REQUIRE(cubic(p0, p1, p2, p3, 0.F) == p3);
    STATIC_REQUIRE(cubic(1.F, 2.F, 3.F, 4.F, 2.F) == 26.F);
}

TEST_CASE("curves take scalars, vectors and swizzles", "[math][spline]")
{
    // On a line of evenly spaced points, Catmull-Rom moves evenly
    CHECK_THAT(catmull_rom(0.F, 1.F, 2.F, 3.F, 0.25F), WithinAbs(1.25, 1e-6));
    CHECK_THAT(catmull_rom(0.0, 1.0, 2.0, 3.0, 0.5), WithinAbs(1.5, 1e-12));

    // Hermite with tangents of the chord is the straight line
    CHECK_THAT(hermite(0.F, 1.F, 1.F, 1.F, 0.3F), WithinAbs(0.3, 1e-6));

    // A Bézier with its control points on thirds of a line is that line
    CHECK_THAT(bezier(0.F, 1.F, 2.F, 3.F, 0.4F), WithinAbs(1.2, 1e-6));

    const Vec3 v{1.F, 2.F, 3.F};
    const Vec2<float> mid = bezier(v.xy(), Vec2{1.F, 2.F}, Vec2{1.F, 2.F}, Vec2{1.F, 2.F}, 0.5F);
    CHECK(mid == Vec2{1.F, 2.F});
}

TEST_CASE("curve types keep their control points", "[math][spline]")
{
    constexpr Vec3 p0{0.F, 0.F, 0.F};
    constexpr Vec3 p1{1.F, 2.F, 0.F};
    constexpr Vec3 p2{3.F, 2.F, 1.F};
    constexpr Vec3 p3{4.F, 0.F, 1.F};

    constexpr CatmullRom path{p0, p1, p2, p3};
    STATIC_REQUIRE(std::same_as<decltype(path), const CatmullRom<Vec3<float>>>);
    STATIC_REQUIRE(path(0.5F) == catmull_rom(p0, p1, p2, p3, 0.5F));
    STATIC_REQUIRE(Hermite{p0, p1, p2, p3}(0.5F) == hermite(p0, p1, p2, p3, 0.5F));
    STATIC_REQUIRE(Bezier{p0, p1, p2, p3}(0.5F) == bezier(p0, p1, p2, p3, 0.5F));
    STATIC_REQUIRE(Cubic{1.F, 2.F, 3.F, 4.F}(2.F) == 26.F);

    // Curves keep floating-point elements only
    STATIC_REQUIRE(CurveOf<Vec3<float>>);
    STATIC_REQUIRE_FALSE(CurveOf<std::int32_t>);
    STATIC_REQUIRE_FALSE(CurveOf<Vec3<std::int32_t>>);
}
} // namespace aest::math::tests
