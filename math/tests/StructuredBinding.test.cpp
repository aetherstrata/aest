/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file StructuredBinding.test.cpp
 * @brief Unit tests for the structured bindings of vectors, points, directions, normals and
 * quaternions.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace math = aest::math;
using math::Quatf;
using math::Vec1f;
using math::Vec2f;
using math::Vec3f;
using math::Vec4f;

TEST_CASE("vectors opt into the tuple protocol", "[math][structured_binding]")
{
    STATIC_REQUIRE(std::tuple_size_v<Vec3f> == 3);
    STATIC_REQUIRE(std::tuple_size_v<const Vec4f> == 4);
    STATIC_REQUIRE(std::same_as<std::tuple_element_t<0, Vec2f>, float>);
    STATIC_REQUIRE(std::same_as<std::tuple_element_t<1, const Vec2f>, const float>);
    STATIC_REQUIRE(std::tuple_size_v<math::Point<float, 3>> == 3);
    STATIC_REQUIRE(std::tuple_size_v<Quatf> == 4);
    STATIC_REQUIRE(std::same_as<decltype(Vec3f{}.get<2>()), float&&>);
}

TEST_CASE("structured bindings take vectors apart", "[math][structured_binding]")
{
    // By value, at compile time, for every size
    STATIC_REQUIRE([]
    {
        const auto [x]          = Vec1f{5};
        const auto [a, b]       = Vec2f{1, 2};
        const auto [c, d, e]    = Vec3f{3, 4, 5};
        const auto [f, g, h, i] = Vec4f{6, 7, 8, 9};
        return x + a + b + c + d + e + f + g + h + i;
    }() == 50);

    // By reference, writing through
    Vec3f v{1, 2, 3};
    auto& [x, y, z] = v;
    x               = 10;
    z *= 2;
    CHECK(v == Vec3f{10, 2, 6});
    CHECK(&y == &v[1]);

    const auto& [cx, cy, cz] = v;
    STATIC_REQUIRE(std::same_as<decltype(cx), const float>);
    CHECK(cy == 2);

    // A temporary lives as long as its bindings
    auto&& [tx, ty] = Vec2f{7, 8};
    CHECK(tx + ty == 15);

    const auto [p, q] = math::Vec2<bool>{true, false};
    CHECK((p && !q));
}

TEST_CASE("points, directions, normals and quaternions take apart too",
          "[math][structured_binding]")
{
    const auto [x, y] = math::point(Vec2f{1, 2}) | math::translate(Vec2f{3, 4});
    CHECK((x == 4 && y == 6));

    const auto [dx, dy, dz] = math::direction(Vec3f{0, 1, 0}) | math::translate(Vec3f{9});
    CHECK((dx == 0 && dy == 1 && dz == 0));

    const auto [nx, ny, nz] = math::normal(Vec3f{0, 0, 1});
    CHECK(nz == 1);

    // In memory order, w last, unlike the constructor
    const auto [qx, qy, qz, qw] = Quatf{4, 1, 2, 3};
    CHECK((qx == 1 && qy == 2 && qz == 3 && qw == 4));
    Quatf q                = Quatf::identity();
    auto& [rx, ry, rz, rw] = q;
    rw                     = 0;
    rx                     = 1;
    CHECK(q == Quatf{0, 1, 0, 0});
}
