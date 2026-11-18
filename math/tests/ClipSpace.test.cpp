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

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::LeftHanded;
using math::Mat4;
using math::NegativeOneToOne;
using math::ReversedZ;
using math::RightHanded;
using math::Vec3;
using math::Vec4;
using math::ZeroToOne;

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
    const Vec4<double> clip = projection * Vec4<double>{0, 0, z, 1};
    return clip.z() / clip.w();
}

constexpr double NEAR_PLANE = 0.5; ///< The near plane of the test projections.
constexpr double FAR_PLANE  = 50;  ///< The far plane of the test projections.
} // namespace

TEST_CASE("perspective maps the planes to the chosen depth range", "[math][clip_space]")
{
    const double fov = math::radians(60.0);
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
    check(map(math::perspective(fov, 1.5, NEAR_PLANE, FAR_PLANE), -1), 0, 1);
    check(
        map(math::perspective<RightHanded, NegativeOneToOne>(fov, 1.5, NEAR_PLANE, FAR_PLANE), -1),
        -1, 1);
    check(map(math::perspective<RightHanded, ReversedZ>(fov, 1.5, NEAR_PLANE, FAR_PLANE), -1), 1,
          0);
    check(map(math::perspective<LeftHanded>(fov, 1.5, NEAR_PLANE, FAR_PLANE), 1), 0, 1);
    check(map(math::perspective<LeftHanded, NegativeOneToOne>(fov, 1.5, NEAR_PLANE, FAR_PLANE), 1),
          -1, 1);
    check(map(math::perspective<LeftHanded, ReversedZ>(fov, 1.5, NEAR_PLANE, FAR_PLANE), 1), 1, 0);
    check(map(math::perspective_fov(fov, 300.0, 200.0, NEAR_PLANE, FAR_PLANE), -1), 0, 1);

    // The top edge of the field of view lands on y = 1
    const Mat4<double> projection = math::perspective(fov, 1.5, NEAR_PLANE, FAR_PLANE);
    const Vec4<double> top        = projection * Vec4<double>{0, std::tan(fov / 2) * 10, -10, 1};
    CHECK_THAT(top.y() / top.w(), WithinAbs(1, 1e-12));
    CHECK_THAT(math::perspective_fov(fov, 300.0, 200.0, NEAR_PLANE, FAR_PLANE)(0, 0),
               WithinAbs(projection(0, 0), 1e-12));
}

TEST_CASE("ortho and frustum map their boxes onto clip space", "[math][clip_space]")
{
    constexpr Mat4<double> box = math::ortho(-2.0, 2.0, -1.0, 1.0, NEAR_PLANE, FAR_PLANE);
    STATIC_REQUIRE(box * Vec4<double>{2, 1, -NEAR_PLANE, 1} == Vec4<double>{1, 1, 0, 1});
    STATIC_REQUIRE(box * Vec4<double>{-2, -1, -FAR_PLANE, 1} == Vec4<double>{-1, -1, 1, 1});

    constexpr Mat4<double> reversed =
        math::ortho<LeftHanded, ReversedZ>(-2.0, 2.0, -1.0, 1.0, 1.0, 3.0);
    STATIC_REQUIRE(reversed * Vec4<double>{0, 0, 1, 1} == Vec4<double>{0, 0, 1, 1});
    STATIC_REQUIRE(reversed * Vec4<double>{0, 0, 3, 1} == Vec4<double>{0, 0, 0, 1});

    // The 2D form keeps z, flipped
    STATIC_REQUIRE(math::ortho(0.0, 800.0, 600.0, 0.0) * Vec4<double>{800, 0, 0.5, 1}
                   == Vec4<double>{1, 1, -0.5, 1});

    // A symmetric frustum is a perspective
    const double fov              = math::radians(90.0);
    const Mat4<double> symmetric  = math::frustum(-1.0, 1.0, -1.0, 1.0, 1.0, FAR_PLANE);
    const Mat4<double> projection = math::perspective(fov, 1.0, 1.0, FAR_PLANE);
    for (const auto [column, expectedColumn] : std::views::zip(symmetric, projection))
        for (const auto [element, expected] : std::views::zip(column, expectedColumn))
            CHECK_THAT(element, WithinAbs(expected, 1e-12));

    // An off-center one shifts x and y, against the view direction when left-handed
    STATIC_REQUIRE(math::frustum(0.0, 2.0, 0.0, 2.0, 1.0, 2.0)(0, 2) == 1);
    STATIC_REQUIRE(math::frustum<LeftHanded>(0.0, 2.0, 0.0, 2.0, 1.0, 2.0)(0, 2) == -1);
}

TEST_CASE("infinite_perspective puts the far plane at infinity", "[math][clip_space]")
{
    const double fov = math::radians(60.0);
    CHECK_THAT(depth_at(math::infinite_perspective(fov, 1.0, NEAR_PLANE), -NEAR_PLANE),
               WithinAbs(0, 1e-12));
    CHECK_THAT(depth_at(math::infinite_perspective(fov, 1.0, NEAR_PLANE), -1e12),
               WithinAbs(1, 1e-9));
    CHECK_THAT(
        depth_at(math::infinite_perspective<RightHanded, NegativeOneToOne>(fov, 1.0, NEAR_PLANE),
                 -NEAR_PLANE),
        WithinAbs(-1, 1e-12));

    // Reversed: the near plane at 1, infinity at 0
    const Mat4<double> reversed =
        math::infinite_perspective<LeftHanded, ReversedZ>(fov, 1.0, NEAR_PLANE);
    CHECK_THAT(depth_at(reversed, NEAR_PLANE), WithinAbs(1, 1e-12));
    CHECK_THAT(depth_at(reversed, 1e12), WithinAbs(0, 1e-9));

    // The tweak keeps infinity just inside the clip volume
    const Mat4<double> tweaked = math::tweaked_infinite_perspective(fov, 1.0, NEAR_PLANE);
    CHECK(depth_at(tweaked, -1e300) < 1);
}

TEST_CASE("project and un_project map to the window and back", "[math][clip_space]")
{
    constexpr Mat4<double> model      = Mat4<double>::identity();
    constexpr Mat4<double> projection = math::ortho(-1.0, 1.0, -1.0, 1.0, 0.0, 2.0);
    constexpr math::Vec4<std::int32_t> viewport{0, 0, 800, 600};

    STATIC_REQUIRE(math::project(Vec3<double>{1, 1, -1}, model, projection, viewport)
                   == Vec3<double>{800, 600, 0.5});
    STATIC_REQUIRE(math::un_project(Vec3<double>{800, 600, 0.5}, model, projection, viewport)
                   == Vec3<double>{1, 1, -1});

    // With depth -1 to 1, window depth still runs 0 to 1
    constexpr Mat4<double> opengl =
        math::ortho<math::RightHanded, math::NegativeOneToOne>(-1.0, 1.0, -1.0, 1.0, 0.0, 2.0);
    STATIC_REQUIRE(
        math::project<math::NegativeOneToOne>(Vec3<double>{0, 0, -2}, model, opengl, viewport)
        == Vec3<double>{400, 300, 1});
    STATIC_REQUIRE(
        math::un_project<math::NegativeOneToOne>(Vec3<double>{400, 300, 1}, model, opengl, viewport)
        == Vec3<double>{0, 0, -2});

    const Mat4<double> perspective =
        math::perspective(math::radians(60.0), 4.0 / 3, NEAR_PLANE, FAR_PLANE);
    const Vec3<double> point{1, -2, -9};
    const Vec3<double> back = math::un_project(math::project(point, model, perspective, viewport),
                                               model, perspective, viewport);
    for (const auto [component, expected] : std::views::zip(back, point))
        CHECK_THAT(component, WithinAbs(expected, 1e-9));
}

TEST_CASE("pick_matrix maps a region to the whole viewport", "[math][clip_space]")
{
    constexpr math::Vec4<double> viewport{0, 0, 800, 600};
    constexpr Mat4<double> pick =
        math::pick_matrix(math::Vec2<double>{600, 450}, math::Vec2<double>{400, 300}, viewport);
    // The region's corners, in normalized device coordinates, go to the corners
    STATIC_REQUIRE(pick * Vec4<double>{0, 0, 0, 1} == Vec4<double>{-1, -1, 0, 1});
    STATIC_REQUIRE(pick * Vec4<double>{1, 1, 0, 1} == Vec4<double>{1, 1, 0, 1});
    STATIC_REQUIRE(math::pick_matrix(math::Vec2<double>{1, 1}, math::Vec2<double>{0, 1}, viewport)
                   == Mat4<double>::identity());
}

TEST_CASE("the conventions default to right-handed, depth 0 to 1", "[math][clip_space]")
{
    STATIC_REQUIRE(math::ortho(-1.0, 1, -1, 1, 1, 2)
                   == math::ortho<RightHanded, ZeroToOne>(-1.0, 1, -1, 1, 1, 2));
    STATIC_REQUIRE(math::frustum<LeftHanded>(-1.0, 1, -1, 1, 1, 2)
                   == math::frustum<LeftHanded, ZeroToOne>(-1.0, 1, -1, 1, 1, 2));
    CHECK(math::perspective(1.0, 1.5, 1, 9)
          == math::perspective<RightHanded, ZeroToOne>(1.0, 1.5, 1, 9));
    CHECK(math::infinite_perspective(1.0, 1.5, 1)
          == math::infinite_perspective<RightHanded, ZeroToOne>(1.0, 1.5, 1));
    STATIC_REQUIRE(math::project(Vec3<double>{1, 1, -1}, Mat4<double>::identity(),
                                 Mat4<double>::identity(), math::Vec4<double>{0, 0, 2, 2})
                   == math::project<ZeroToOne>(Vec3<double>{1, 1, -1}, Mat4<double>::identity(),
                                               Mat4<double>::identity(),
                                               math::Vec4<double>{0, 0, 2, 2}));

    // Scalars after the first convert to its type
    STATIC_REQUIRE(std::is_same_v<decltype(math::ortho(0.F, 800, 600, 0)), math::Mat4<float>>);
}
