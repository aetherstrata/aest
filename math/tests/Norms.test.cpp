/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Norms.test.cpp
 * @brief Unit tests for `aest.math:norms`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;

TEST_CASE("sums, products and the smallest and largest component", "[math][norms]")
{
    STATIC_REQUIRE(sum(Vec4<float>{1, 2, 3, 4}) == 10);
    STATIC_REQUIRE(product(Vec4<float>{1, 2, 3, 4}) == 24);
    STATIC_REQUIRE(sum(Vec3<std::int8_t>{100, 20, 7}) == 127);
    STATIC_REQUIRE(std::same_as<decltype(sum(Vec3<std::int8_t>{})), std::int8_t>);
    STATIC_REQUIRE(product(Vec2<std::uint32_t>{6, 7}) == 42);

    const Vec3<float> v{3, -1, 2};
    CHECK(sum(v.xz()) == 5);
    CHECK(std::ranges::min(v) == -1);
    CHECK(std::ranges::max(v) == 3);
    CHECK(std::ranges::max(v.yz()) == 2);
}

TEST_CASE("norms measure lengths", "[math][norms]")
{
    STATIC_REQUIRE(l1_norm(Vec3<float>{3, -4, 1}) == 8);
    STATIC_REQUIRE(linf_norm(Vec3<float>{3, -4, 1}) == 4);
    STATIC_REQUIRE(l1_norm(Vec2<std::int32_t>{-2, 5}) == 7);
    STATIC_REQUIRE(linf_norm(Vec2<std::uint8_t>{2, 5}) == 5);

    CHECK(l2_norm(Vec2<float>{3, 4}) == 5);
    CHECK(lx_norm<1>(Vec3<float>{3, -4, 1}) == 8);
    CHECK_THAT(lx_norm<2>(Vec2<float>{3, -4}), WithinAbs(5, 1e-6));
    CHECK_THAT(lx_norm<3>(Vec2<float>{-3, 3}), WithinAbs(std::cbrt(54.F), 1e-5));

    // Higher powers approach the largest component
    CHECK_THAT(lx_norm<64>(Vec2<double>{1, 2}), WithinAbs(2, 1e-2));
}
} // namespace aest::math::tests
