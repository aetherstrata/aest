/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file ClipSpace.test.cpp
 * @brief Unit tests for `aest.math:clip_space`.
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
 * @brief The depth a projection gives a point on the view axis.
 * @param[in] projection The projection matrix
 * @param[in] z The z of the point in view space
 * @return The normalized device z of the point.
 */
double depth_at(const Mat4<double>& projection, const double z)
{
    const Vec4 clip = projection * Vec4{0.0, 0.0, z, 1.0};
    return clip.z() / clip.w();
}

constexpr double NEAR_PLANE = 0.5; ///< The near plane of the test projections.
constexpr double FAR_PLANE  = 50;  ///< The far plane of the test projections.
} // namespace

TEST_CASE("perspective maps the planes to the chosen depth range", "[math][clip_space]")
{
    const double fov = radians(60.0);
    const auto map   = [](const Mat4<double>& projection, const double sign)
    {
        return std::pair{depth_at(projection, sign * NEAR_PLANE),
                         depth_at(projection, sign * FAR_PLANE)};
    };
    const auto check =
        [](const std::pair<double, double> planes, const double nearDepth, const double farDepth)
    {
        CHECK_THAT(planes.first, WithinAbs(nearDepth, 1e-12));
        CHECK_THAT(planes.second, WithinAbs(farDepth, 1e-12));
    };

    // Right-handed cameras look down -z, left-handed ones down +z
    check(map(perspective(fov, 1.5, NEAR_PLANE, FAR_PLANE), -1), 0, 1);
    check(map(perspective<RightHanded, NegativeOneToOne>(fov, 1.5, NEAR_PLANE, FAR_PLANE), -1), -1,
          1);
    check(map(perspective<RightHanded, ReversedZ>(fov, 1.5, NEAR_PLANE, FAR_PLANE), -1), 1, 0);
    check(map(perspective<LeftHanded>(fov, 1.5, NEAR_PLANE, FAR_PLANE), 1), 0, 1);
    check(map(perspective<LeftHanded, NegativeOneToOne>(fov, 1.5, NEAR_PLANE, FAR_PLANE), 1), -1,
          1);
    check(map(perspective<LeftHanded, ReversedZ>(fov, 1.5, NEAR_PLANE, FAR_PLANE), 1), 1, 0);
    check(map(perspective_fov(fov, 300.0, 200.0, NEAR_PLANE, FAR_PLANE), -1), 0, 1);

    // The top edge of the field of view lands on y = 1
    const Mat4 projection = perspective(fov, 1.5, NEAR_PLANE, FAR_PLANE);
    const Vec4 top        = projection * Vec4{0.0, std::tan(fov / 2) * 10, -10.0, 1.0};
    CHECK_THAT(top.y() / top.w(), WithinAbs(1, 1e-12));
    CHECK_THAT(perspective_fov(fov, 300.0, 200.0, NEAR_PLANE, FAR_PLANE)(0, 0),
               WithinAbs(projection(0, 0), 1e-12));
}

TEST_CASE("ortho and frustum map their boxes onto clip space", "[math][clip_space]")
{
    constexpr Mat4 box = ortho(-2.0, 2.0, -1.0, 1.0, NEAR_PLANE, FAR_PLANE);
    STATIC_REQUIRE(box * Vec4{2.0, 1.0, -NEAR_PLANE, 1.0} == Vec4{1.0, 1.0, 0.0, 1.0});
    STATIC_REQUIRE(box * Vec4{-2.0, -1.0, -FAR_PLANE, 1.0} == Vec4{-1.0, -1.0, 1.0, 1.0});

    constexpr Mat4<double> reversed = ortho<LeftHanded, ReversedZ>(-2.0, 2.0, -1.0, 1.0, 1.0, 3.0);
    STATIC_REQUIRE(reversed * Vec4{0.0, 0.0, 1.0, 1.0} == Vec4{0.0, 0.0, 1.0, 1.0});
    STATIC_REQUIRE(reversed * Vec4{0.0, 0.0, 3.0, 1.0} == Vec4{0.0, 0.0, 0.0, 1.0});

    // The 2D form keeps z, flipped
    STATIC_REQUIRE(ortho(0.0, 800.0, 600.0, 0.0) * Vec4{800.0, 0.0, 0.5, 1.0}
                   == Vec4{1.0, 1.0, -0.5, 1.0});

    // A symmetric frustum is a perspective
    const double fov      = radians(90.0);
    const Mat4 symmetric  = frustum(-1.0, 1.0, -1.0, 1.0, 1.0, FAR_PLANE);
    const Mat4 projection = perspective(fov, 1.0, 1.0, FAR_PLANE);
    for (const auto [column, expectedColumn] : std::views::zip(symmetric, projection))
        for (const auto [element, expected] : std::views::zip(column, expectedColumn))
            CHECK_THAT(element, WithinAbs(expected, 1e-12));

    // An off-center one shifts x and y, against the view direction when left-handed
    STATIC_REQUIRE(frustum(0.0, 2.0, 0.0, 2.0, 1.0, 2.0)(0, 2) == 1);
    STATIC_REQUIRE(frustum<LeftHanded>(0.0, 2.0, 0.0, 2.0, 1.0, 2.0)(0, 2) == -1);
}

TEST_CASE("infinite_perspective puts the far plane at infinity", "[math][clip_space]")
{
    const double fov = radians(60.0);
    CHECK_THAT(depth_at(infinite_perspective(fov, 1.0, NEAR_PLANE), -NEAR_PLANE),
               WithinAbs(0, 1e-12));
    CHECK_THAT(depth_at(infinite_perspective(fov, 1.0, NEAR_PLANE), -1e12), WithinAbs(1, 1e-9));
    CHECK_THAT(depth_at(infinite_perspective<RightHanded, NegativeOneToOne>(fov, 1.0, NEAR_PLANE),
                        -NEAR_PLANE),
               WithinAbs(-1, 1e-12));

    // Reversed: the near plane at 1, infinity at 0
    const Mat4<double> reversed = infinite_perspective<LeftHanded, ReversedZ>(fov, 1.0, NEAR_PLANE);
    CHECK_THAT(depth_at(reversed, NEAR_PLANE), WithinAbs(1, 1e-12));
    CHECK_THAT(depth_at(reversed, 1e12), WithinAbs(0, 1e-9));

    // The tweak keeps infinity just inside the clip volume
    const Mat4 tweaked = tweaked_infinite_perspective(fov, 1.0, NEAR_PLANE);
    CHECK(depth_at(tweaked, -1e300) < 1);
}

TEST_CASE("project and unproject map to the window and back", "[math][clip_space]")
{
    constexpr Mat4 model      = Mat4<double>::identity();
    constexpr Mat4 projection = ortho(-1.0, 1.0, -1.0, 1.0, 0.0, 2.0);
    constexpr Vec4 viewport{0, 0, 800, 600};

    STATIC_REQUIRE(project(Vec3{1.0, 1.0, -1.0}, model, projection, viewport)
                   == Vec3{800.0, 600.0, 0.5});
    STATIC_REQUIRE(unproject(Vec3{800.0, 600.0, 0.5}, model, projection, viewport)
                   == Vec3{1.0, 1.0, -1.0});

    // The point unprojected pipes as a point
    STATIC_REQUIRE(
        std::is_same_v<decltype(unproject(Vec3{0.0, 0.0, 0.0}, model, projection, viewport)),
                       Point<double, 3>>);
    STATIC_REQUIRE(
        (unproject(Vec3{800.0, 600.0, 0.5}, model, projection, viewport) | translate(1.0, 0, 0))
        == Vec3{2.0, 1.0, -1.0});

    // With depth -1 to 1, window depth still runs 0 to 1
    constexpr Mat4<double> opengl =
        ortho<RightHanded, NegativeOneToOne>(-1.0, 1.0, -1.0, 1.0, 0.0, 2.0);
    STATIC_REQUIRE(project<NegativeOneToOne>(Vec3{0.0, 0.0, -2.0}, model, opengl, viewport)
                   == Vec3{400.0, 300.0, 1.0});
    STATIC_REQUIRE(unproject<NegativeOneToOne>(Vec3{400.0, 300.0, 1.0}, model, opengl, viewport)
                   == Vec3{0.0, 0.0, -2.0});

    const Mat4 lens = perspective(radians(60.0), 4.0 / 3, NEAR_PLANE, FAR_PLANE);
    const Vec3 point{1.0, -2.0, -9.0};
    const Vec3<double> back =
        unproject(project(point, model, lens, viewport), model, lens, viewport);
    for (const auto [component, expected] : std::views::zip(back, point))
        CHECK_THAT(component, WithinAbs(expected, 1e-9));
}

TEST_CASE("pick_matrix maps a region to the whole viewport", "[math][clip_space]")
{
    constexpr Vec4 viewport{0.0, 0.0, 800.0, 600.0};
    constexpr Mat4 pick = pick_matrix(Vec2{600.0, 450.0}, Vec2{400.0, 300.0}, viewport);
    // The region's corners, in normalized device coordinates, go to the corners
    STATIC_REQUIRE(pick * Vec4{0.0, 0.0, 0.0, 1.0} == Vec4{-1.0, -1.0, 0.0, 1.0});
    STATIC_REQUIRE(pick * Vec4{1.0, 1.0, 0.0, 1.0} == Vec4{1.0, 1.0, 0.0, 1.0});
    STATIC_REQUIRE(pick_matrix(Vec2{1.0, 1.0}, Vec2{0.0, 1.0}, viewport)
                   == Mat4<double>::identity());

    // Swizzle views give the same matrix
    Vec4 region{400.0, 300.0, 600.0, 450.0};
    CHECK(pick_matrix(region.zw(), region.xy(), viewport) == pick);
}

TEST_CASE("the conventions default to right-handed, depth 0 to 1", "[math][clip_space]")
{
    STATIC_REQUIRE(ortho(-1.0, 1, -1, 1, 1, 2)
                   == ortho<RightHanded, ZeroToOne>(-1.0, 1, -1, 1, 1, 2));
    STATIC_REQUIRE(frustum<LeftHanded>(-1.0, 1, -1, 1, 1, 2)
                   == frustum<LeftHanded, ZeroToOne>(-1.0, 1, -1, 1, 1, 2));
    CHECK(perspective(1.0, 1.5, 1, 9) == perspective<RightHanded, ZeroToOne>(1.0, 1.5, 1, 9));
    CHECK(infinite_perspective(1.0, 1.5, 1)
          == infinite_perspective<RightHanded, ZeroToOne>(1.0, 1.5, 1));
    STATIC_REQUIRE(project(Vec3{1.0, 1.0, -1.0}, Mat4<double>::identity(), Mat4<double>::identity(),
                           Vec4{0.0, 0.0, 2.0, 2.0})
                   == project<ZeroToOne>(Vec3{1.0, 1.0, -1.0}, Mat4<double>::identity(),
                                         Mat4<double>::identity(), Vec4{0.0, 0.0, 2.0, 2.0}));

    // Scalars after the first convert to its type
    STATIC_REQUIRE(std::is_same_v<decltype(ortho(0.F, 800, 600, 0)), Mat4<float>>);
}
} // namespace aest::math::tests
