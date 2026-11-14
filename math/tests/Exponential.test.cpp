/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Exponential.test.cpp
 * @brief Unit tests for `aest.math:exponential`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <type_traits>

import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinRel;
using math::Vec2d;
using math::Vec3f;

TEST_CASE("exponential functions work on scalars and vectors", "[math][exponential]")
{
    CHECK(math::pow(2.F, 10.F) == 1024.F);
    CHECK(pow(Vec3f{2, 3, 4}, Vec3f{3, 2, 0.5F}) == Vec3f{8, 9, 2});
    CHECK(math::exp2(Vec3f{0, 3, -1}) == Vec3f{1, 8, 0.5F});
    CHECK(math::log2(Vec3f{1, 8, 0.5F}) == Vec3f{0, 3, -1});
    CHECK(math::sqrt(Vec3f{4, 9, 0.25F}) == Vec3f{2, 3, 0.5F});
    CHECK(math::inverse_sqrt(Vec3f{4, 16, 0.25F}) == Vec3f{0.5F, 0.25F, 2});
    CHECK(math::exp(0.0) == 1.0);
    CHECK(math::log(1.F) == 0.F);
    CHECK_THAT(math::exp(1.0), WithinRel(math::E<double>, 1e-15));
    CHECK_THAT(math::log(math::E<double>), WithinRel(1.0, 1e-15));
    STATIC_REQUIRE(std::is_same_v<decltype(math::sqrt(2.0)), double>);

    // Views read as vectors
    Vec2d vector{16, 25};
    CHECK(sqrt(vector.swizzle<1, 0>()) == Vec2d{5, 4});
}
