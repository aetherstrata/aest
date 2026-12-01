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

namespace aest::math::tests
{
TEST_CASE("vectors opt into the tuple protocol", "[math][structured_binding]")
{
    STATIC_REQUIRE(std::tuple_size_v<Vec3<float>> == 3);
    STATIC_REQUIRE(std::tuple_size_v<const Vec4<float>> == 4);
    STATIC_REQUIRE(std::same_as<std::tuple_element_t<0, Vec2<float>>, float>);
    STATIC_REQUIRE(std::same_as<std::tuple_element_t<1, const Vec2<float>>, const float>);
    STATIC_REQUIRE(std::tuple_size_v<Point<float, 3>> == 3);
    STATIC_REQUIRE(std::tuple_size_v<Quat<float>> == 4);
    STATIC_REQUIRE(std::same_as<decltype(Vec3<float>{}.get<2>()), float&&>);
}

TEST_CASE("structured bindings take vectors apart", "[math][structured_binding]")
{
    // By value, at compile time, for every size
    STATIC_REQUIRE([]
    {
        const auto [x]          = Vector<float, 1>{5};
        const auto [a, b]       = Vec2{1.F, 2.F};
        const auto [c, d, e]    = Vec3{3.F, 4.F, 5.F};
        const auto [f, g, h, i] = Vec4{6.F, 7.F, 8.F, 9.F};
        return x + a + b + c + d + e + f + g + h + i;
    }() == 50);

    // By reference, writing through
    Vec3 v{1.F, 2.F, 3.F};
    auto& [x, y, z] = v;
    x               = 10;
    z *= 2;
    CHECK(v == Vec3{10.F, 2.F, 6.F});
    CHECK(&y == &v[1]);

    const auto& [cx, cy, cz] = v;
    STATIC_REQUIRE(std::same_as<decltype(cx), const float>);
    CHECK(cy == 2);

    // A temporary lives as long as its bindings
    auto&& [tx, ty] = Vec2{7.F, 8.F};
    CHECK(tx + ty == 15);

    const auto [p, q] = Vec2<bool>{true, false};
    CHECK((p && !q));
}

TEST_CASE("points, directions, normals and quaternions take apart too",
          "[math][structured_binding]")
{
    const auto [x, y] = point(Vec2{1.F, 2.F}) | translate(3.F, 4.F);
    CHECK((x == 4 && y == 6));

    const auto [dx, dy, dz] = direction(Vec3{0.F, 1.F, 0.F}) | translate(Vec3{9.F});
    CHECK((dx == 0 && dy == 1 && dz == 0));

    const auto [nx, ny, nz] = normal(Vec3{0.F, 0.F, 1.F});
    CHECK(nz == 1);

    // In memory order, w last, unlike the constructor
    const auto [qx, qy, qz, qw] = Quat<float>{4, 1, 2, 3};
    CHECK((qx == 1 && qy == 2 && qz == 3 && qw == 4));
    Quat<float> q          = Quat<float>::identity();
    auto& [rx, ry, rz, rw] = q;
    rw                     = 0;
    rx                     = 1;
    CHECK(q == Quat<float>{0, 1, 0, 0});
}

TEST_CASE("swizzle views take apart into copies", "[math][structured_binding]")
{
    using View = decltype(std::declval<Vec4<float>&>().zx());
    STATIC_REQUIRE(std::tuple_size_v<View> == 2);
    STATIC_REQUIRE(std::same_as<std::tuple_element_t<0, View>, float>);

    // The names hold the values in the order of the view, not references
    Vec4 v{1.F, 2.F, 3.F, 4.F};
    const auto [z, x] = v.zx();
    v                 = Vec4{0.F};
    CHECK((z == 3 && x == 1));

    // Views of views too, and in constant expressions
    const auto [a, b, c] = v.wzyx().zyx();
    CHECK((a == 0 && b == 0 && c == 0));
    constexpr auto last = []
    {
        Vec3 u{1.F, 2.F, 3.F};
        const auto [first, second] = u.zy();
        return first * 10 + second;
    }();
    STATIC_REQUIRE(last == 32);
}
} // namespace aest::math::tests
