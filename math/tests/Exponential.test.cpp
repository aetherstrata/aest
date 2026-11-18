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

namespace math = aest::math;
using Catch::Matchers::WithinRel;
using math::Vec2;
using math::Vec3;

namespace
{
/**
 * @brief Whether math::sqrt() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasSqrt = requires(const G& x) { math::sqrt(x); };
} // namespace

TEST_CASE("exponential functions take vectors of floating-point numbers", "[math][exponential]")
{
    STATIC_REQUIRE(HasSqrt<Vec3<float>>);
    STATIC_REQUIRE(!HasSqrt<float>);
    STATIC_REQUIRE(!HasSqrt<math::Vec3<std::int32_t>>);
}

TEST_CASE("exponential functions work component by component", "[math][exponential]")
{
    CHECK(pow(Vec3<float>{2, 3, 4}, Vec3<float>{3, 2, 0.5F}) == Vec3<float>{8, 9, 2});
    CHECK(math::exp2(Vec3<float>{0, 3, -1}) == Vec3<float>{1, 8, 0.5F});
    CHECK(math::log2(Vec3<float>{1, 8, 0.5F}) == Vec3<float>{0, 3, -1});
    CHECK(math::sqrt(Vec3<float>{4, 9, 0.25F}) == Vec3<float>{2, 3, 0.5F});
    CHECK(math::inverse_sqrt(Vec3<float>{4, 16, 0.25F}) == Vec3<float>{0.5F, 0.25F, 2});
    CHECK(math::exp(Vec2<double>{0, 0}) == Vec2<double>{1, 1});
    CHECK(math::log(Vec2<double>{1, 1}) == Vec2<double>{0, 0});
    CHECK_THAT(math::exp(Vec2<double>{1, 0}).x(), WithinRel(math::E<double>, 1e-15));
    CHECK_THAT(math::log(Vec2<double>{math::E<double>, 1}).x(), WithinRel(1.0, 1e-15));
    STATIC_REQUIRE(std::is_same_v<decltype(math::sqrt(Vec2<double>{})), Vec2<double>>);

    // Views read as vectors
    Vec2<double> vector{16, 25};
    CHECK(sqrt(vector.swizzle<1, 0>()) == Vec2<double>{5, 4});
}
