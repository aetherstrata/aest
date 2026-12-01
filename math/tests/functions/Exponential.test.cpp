/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Exponential.test.cpp
 * @brief Unit tests for `aest.math:exponential`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinRel;

namespace
{
/**
 * @brief Whether sqrt() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasSqrt = requires(const G& x) { sqrt(x); };
} // namespace

TEST_CASE("exponential functions take vectors of floating-point numbers", "[math][exponential]")
{
    STATIC_REQUIRE(HasSqrt<Vec3<float>>);
    STATIC_REQUIRE(!HasSqrt<float>);
    STATIC_REQUIRE(!HasSqrt<Vec3<std::int32_t>>);
}

TEST_CASE("exponential functions work component by component", "[math][exponential]")
{
    CHECK(pow(Vec3{2.F, 3.F, 4.F}, Vec3{3.F, 2.F, 0.5F}) == Vec3{8.F, 9.F, 2.F});
    CHECK(exp2(Vec3{0.F, 3.F, -1.F}) == Vec3{1.F, 8.F, 0.5F});
    CHECK(log2(Vec3{1.F, 8.F, 0.5F}) == Vec3{0.F, 3.F, -1.F});
    CHECK(sqrt(Vec3{4.F, 9.F, 0.25F}) == Vec3{2.F, 3.F, 0.5F});
    CHECK(inverse_sqrt(Vec3{4.F, 16.F, 0.25F}) == Vec3{0.5F, 0.25F, 2.F});
    CHECK(exp(Vec2{0.0, 0.0}) == Vec2{1.0, 1.0});
    CHECK(log(Vec2{1.0, 1.0}) == Vec2{0.0, 0.0});
    CHECK_THAT(exp(Vec2{1.0, 0.0}).x(), WithinRel(E<double>, 1e-15));
    CHECK_THAT(log(Vec2{E<double>, 1.0}).x(), WithinRel(1.0, 1e-15));
    STATIC_REQUIRE(std::is_same_v<decltype(sqrt(Vec2<double>{})), Vec2<double>>);

    // Views read as vectors
    Vec2 vector{16.0, 25.0};
    CHECK(sqrt(vector.yx()) == Vec2{5.0, 4.0});
}
} // namespace aest::math::tests
