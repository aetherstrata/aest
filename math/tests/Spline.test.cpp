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

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Vec2;
using math::Vec3;

TEST_CASE("curves pass through their ends", "[math][spline]")
{
    constexpr Vec3<float> p0{0, 0, 0};
    constexpr Vec3<float> p1{1, 2, 0};
    constexpr Vec3<float> p2{3, 2, 1};
    constexpr Vec3<float> p3{4, 0, 1};

    STATIC_REQUIRE(math::catmull_rom(p0, p1, p2, p3, 0.F) == p1);
    STATIC_REQUIRE(math::catmull_rom(p0, p1, p2, p3, 1.F) == p2);
    STATIC_REQUIRE(math::hermite(p0, p1, p2, p3, 0.F) == p0);
    STATIC_REQUIRE(math::hermite(p0, p1, p2, p3, 1.F) == p2);
    STATIC_REQUIRE(math::bezier(p0, p1, p2, p3, 0.F) == p0);
    STATIC_REQUIRE(math::bezier(p0, p1, p2, p3, 1.F) == p3);
    STATIC_REQUIRE(math::cubic(p0, p1, p2, p3, 0.F) == p3);
    STATIC_REQUIRE(math::cubic(1.F, 2.F, 3.F, 4.F, 2.F) == 26.F);
}

TEST_CASE("curves take scalars, vectors and swizzles", "[math][spline]")
{
    // On a line of evenly spaced points, Catmull-Rom moves evenly
    CHECK_THAT(math::catmull_rom(0.F, 1.F, 2.F, 3.F, 0.25F), WithinAbs(1.25, 1e-6));
    CHECK_THAT(math::catmull_rom(0.0, 1.0, 2.0, 3.0, 0.5), WithinAbs(1.5, 1e-12));

    // Hermite with tangents of the chord is the straight line
    CHECK_THAT(math::hermite(0.F, 1.F, 1.F, 1.F, 0.3F), WithinAbs(0.3, 1e-6));

    // A Bézier with its control points on thirds of a line is that line
    CHECK_THAT(math::bezier(0.F, 1.F, 2.F, 3.F, 0.4F), WithinAbs(1.2, 1e-6));

    const Vec3<float> v{1, 2, 3};
    const Vec2<float> mid = math::bezier(math::swizzle<0, 1>(v), Vec2<float>{1, 2},
                                         Vec2<float>{1, 2}, Vec2<float>{1, 2}, 0.5F);
    CHECK(mid == Vec2<float>{1, 2});
}

TEST_CASE("curve types keep their control points", "[math][spline]")
{
    constexpr Vec3<float> p0{0, 0, 0};
    constexpr Vec3<float> p1{1, 2, 0};
    constexpr Vec3<float> p2{3, 2, 1};
    constexpr Vec3<float> p3{4, 0, 1};

    constexpr math::CatmullRom path{p0, p1, p2, p3};
    STATIC_REQUIRE(std::same_as<decltype(path), const math::CatmullRom<Vec3<float>>>);
    STATIC_REQUIRE(path(0.5F) == math::catmull_rom(p0, p1, p2, p3, 0.5F));
    STATIC_REQUIRE(math::Hermite{p0, p1, p2, p3}(0.5F) == math::hermite(p0, p1, p2, p3, 0.5F));
    STATIC_REQUIRE(math::Bezier{p0, p1, p2, p3}(0.5F) == math::bezier(p0, p1, p2, p3, 0.5F));
    STATIC_REQUIRE(math::Cubic{1.F, 2.F, 3.F, 4.F}(2.F) == 26.F);

    // Only plain values make curves: no views, no integers
    STATIC_REQUIRE(math::CurveValue<float>);
    STATIC_REQUIRE(math::CurveValue<Vec3<float>>);
    STATIC_REQUIRE_FALSE(math::CurveValue<std::int32_t>);
    STATIC_REQUIRE_FALSE(math::CurveValue<math::Vec3<std::int32_t>>);
}
