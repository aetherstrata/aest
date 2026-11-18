/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Misc.test.cpp
 * @brief Unit tests for `aest.math:misc`, and for the extras of phase 14
 *        in other partitions: min() and max() of many values, the 2D cross
 *        product, adjugate() and matrix_cross().
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Vec2;
using math::Vec3;
using math::Vec4;

namespace
{
/**
 * @brief Checks that two vector-like values are close, component by component.
 * @tparam A The type of @p value
 * @tparam B The type of @p expected, of the same size
 * @param[in] value The value to check
 * @param[in] expected The expected value
 */
template <math::VectorLike A, math::VectorLike B>
void check_near(const A& value, const B& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-5));
}
} // namespace

TEST_CASE("sums, products and the smallest and largest component", "[math][misc]")
{
    STATIC_REQUIRE(math::sum(Vec4<float>{1, 2, 3, 4}) == 10);
    STATIC_REQUIRE(math::product(Vec4<float>{1, 2, 3, 4}) == 24);
    STATIC_REQUIRE(math::sum(math::Vec3<std::int8_t>{100, 20, 7}) == 127);
    STATIC_REQUIRE(std::same_as<decltype(math::sum(math::Vec3<std::int8_t>{})), std::int8_t>);
    STATIC_REQUIRE(math::product(math::Vec2<std::uint32_t>{6, 7}) == 42);

    const Vec3<float> v{3, -1, 2};
    CHECK(math::sum(math::swizzle<0, 2>(v)) == 5);
    CHECK(std::ranges::min(v) == -1);
    CHECK(std::ranges::max(v) == 3);
    CHECK(std::ranges::max(math::swizzle<1, 2>(v)) == 2);
}

TEST_CASE("norms measure lengths", "[math][misc]")
{
    STATIC_REQUIRE(math::l1_norm(Vec3<float>{3, -4, 1}) == 8);
    STATIC_REQUIRE(math::linf_norm(Vec3<float>{3, -4, 1}) == 4);
    STATIC_REQUIRE(math::l1_norm(math::Vec2<std::int32_t>{-2, 5}) == 7);
    STATIC_REQUIRE(math::linf_norm(math::Vec2<std::uint8_t>{2, 5}) == 5);

    CHECK(math::l2_norm(Vec2<float>{3, 4}) == 5);
    CHECK(math::lx_norm<1>(Vec3<float>{3, -4, 1}) == 8);
    CHECK_THAT(math::lx_norm<2>(Vec2<float>{3, -4}), WithinAbs(5, 1e-6));
    CHECK_THAT(math::lx_norm<3>(Vec2<float>{-3, 3}), WithinAbs(std::cbrt(54.F), 1e-5));

    // Higher powers approach the largest component
    CHECK_THAT(math::lx_norm<64>(math::Vec2<double>{1, 2}), WithinAbs(2, 1e-2));
}

TEST_CASE("polar coordinates round-trip", "[math][misc]")
{
    const Vec3<float> p{1, 2, -3};
    const Vec3<float> coordinates = math::polar(p);
    CHECK_THAT(coordinates.z(), WithinAbs(math::length(p), 1e-6));
    check_near(math::euclidean(coordinates), p);

    // Latitude above the xz plane, longitude from +z toward +x
    check_near(math::polar(Vec3<float>{0, 0, 2}), Vec3<float>{0, 0, 2});
    check_near(math::polar(Vec3<float>{3, 0, 0}), Vec3<float>{0, math::HALF_PI<float>, 3});
    check_near(math::polar(Vec3<float>{0, 5, 0}), Vec3<float>{math::HALF_PI<float>, 0, 5});
    check_near(math::euclidean(Vec2<float>{0, math::HALF_PI<float>}), Vec3<float>{1, 0, 0});
}

TEST_CASE("min and max take many values", "[math][misc]")
{
    STATIC_REQUIRE(math::min(Vec3<float>{1, 5, 3}, Vec3<float>{4, 2, 6}, Vec3<float>{7, 8, 0})
                   == Vec3<float>{1, 2, 0});
    STATIC_REQUIRE(math::max(Vec3<float>{1, 5, 3}, Vec3<float>{4, 2, 6}, 4.F, Vec3<float>{7, 0, 0})
                   == Vec3<float>{7, 5, 6});
}

TEST_CASE("the 2D cross product is a signed area", "[math][misc]")
{
    STATIC_REQUIRE(math::cross(Vec2<float>{1, 0}, Vec2<float>{0, 1}) == 1);
    STATIC_REQUIRE(math::cross(Vec2<float>{0, 1}, Vec2<float>{1, 0}) == -1);
    STATIC_REQUIRE(math::cross(Vec2<float>{2, 4}, Vec2<float>{1, 2}) == 0);
    STATIC_REQUIRE(math::cross(Vec2<float>{3, 1}, Vec2<float>{1, 2})
                   == math::cross(Vec3<float>{3, 1, 0}, Vec3<float>{1, 2, 0}).z());
}

TEST_CASE("adjugates and cross product matrices", "[math][misc]")
{
    // The adjugate times the matrix is the determinant times the identity
    constexpr auto m2 = math::Mat2<float>::from_rows({1, 2}, {3, 4});
    STATIC_REQUIRE(math::adjugate(m2) * m2 == math::Mat2<float>{math::determinant(m2)});
    constexpr auto m3 = math::Mat3<float>::from_rows({2, 0, 1}, {1, 3, 2}, {1, 1, 1});
    STATIC_REQUIRE(math::adjugate(m3) * m3 == math::Mat3<float>{math::determinant(m3)});
    constexpr auto m4 =
        math::Mat4<float>::from_rows({1, 0, 2, 0}, {0, 1, 0, 3}, {2, 0, 1, 0}, {0, 1, 0, 2});
    STATIC_REQUIRE(math::adjugate(m4) * m4 == math::Mat4<float>{math::determinant(m4)});

    // Defined for singular and integer matrices too
    constexpr auto singular = math::Mat3<std::int32_t>::from_rows({1, 2, 3}, {2, 4, 6}, {0, 1, 1});
    STATIC_REQUIRE(math::adjugate(singular) * singular == math::Mat3<std::int32_t>{});

    constexpr Vec3<float> a{1, 2, 3};
    constexpr Vec3<float> b{-2, 0.5F, 4};
    STATIC_REQUIRE(math::matrix_cross(a) * b == math::cross(a, b));
    STATIC_REQUIRE(math::matrix_cross<4>(a) * Vec4<float>{b, 1}
                   == Vec4<float>{math::cross(a, b), 0});
}
