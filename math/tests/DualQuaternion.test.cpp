/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file DualQuaternion.test.cpp
 * @brief Unit tests for `aest.math:dual_quaternion`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::direction;
using math::DualQuat;
using math::point;
using math::Quat;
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

/** @brief A quarter turn about +z. @return The rotation. */
Quat<float> quarter_turn()
{
    return math::angle_axis(math::HALF_PI<float>, Vec3<float>{0, 0, 1});
}
} // namespace

TEST_CASE("dual quaternions build, compare and convert", "[math][dual_quaternion]")
{
    STATIC_REQUIRE(math::AffineStage<DualQuat<float>>);
    STATIC_REQUIRE(std::same_as<math::DualQuat<float>, DualQuat<float>>);

    constexpr DualQuat<float> zero;
    STATIC_REQUIRE(zero.real == Quat<float>{} && zero.dual == Quat<float>{});
    constexpr DualQuat<float> identity = DualQuat<float>::identity();
    STATIC_REQUIRE(identity.real == Quat<float>::identity());
    STATIC_REQUIRE((point(Vec3<float>{1, 2, 3}) | identity) == Vec3<float>{1, 2, 3});

    // A pure translation is exact at compile time
    constexpr DualQuat<float> moved{Quat<float>::identity(), Vec3<float>{1, 2, 3}};
    STATIC_REQUIRE(moved.translation() == Vec3<float>{1, 2, 3});
    STATIC_REQUIRE((point(Vec3<float>{1, 1, 1}) | moved) == Vec3<float>{2, 3, 4});
    STATIC_REQUIRE((direction(Vec3<float>{1, 1, 1}) | moved) == Vec3<float>{1, 1, 1});
    STATIC_REQUIRE(DualQuat<float>{moved.columns()} == moved);
    STATIC_REQUIRE(-(-moved) == moved && +moved == moved);

    const math::DualQuat<double> wide{moved};
    CHECK(wide.translation() == math::Vec3<double>{1, 2, 3});
}

TEST_CASE("dual quaternions turn, then move", "[math][dual_quaternion]")
{
    const DualQuat<float> transform{quarter_turn(), Vec3<float>{10, 0, 0}};
    check_near(transform.translation(), Vec3<float>{10, 0, 0});

    // Turned first, so +x goes to +y, then moved
    const Vec3<float> p{1, 0, 0};
    check_near(point(p) | transform, Vec3<float>{10, 1, 0});
    check_near(transform * p, Vec3<float>{10, 1, 0});
    check_near(point(p) | transform,
               point(p) | quarter_turn() | math::translate(Vec3<float>{10, 0, 0}));
    check_near(direction(p) | transform, Vec3<float>{0, 1, 0});
    check_near(math::normal(p) | transform, Vec3<float>{0, 1, 0});
    check_near(Vec4<float>{1, 0, 0, 0} | transform, Vec4<float>{0, 1, 0, 0});
    check_near(Vec4<float>{1, 0, 0, 1} | transform, Vec4<float>{10, 1, 0, 1});

    // Its matrix, its affine form and a chain agree
    const math::Mat4<float> matrix = transform.matrix();
    check_near(matrix * Vec4<float>{1, 0, 0, 1}, Vec4<float>{10, 1, 0, 1});
    check_near(point(p) | (transform | math::scale(Vec3<float>{2})), Vec3<float>{20, 2, 0});
    check_near((math::translate(Vec3<float>{0, 0, 5}) | transform).matrix() * Vec4<float>{p, 1},
               Vec4<float>{10, 1, 5, 1});

    const DualQuat<float> back = DualQuat<float>::from_matrix(matrix);
    check_near(point(p) | back, Vec3<float>{10, 1, 0});
}

TEST_CASE("dual quaternions compose and invert", "[math][dual_quaternion]")
{
    const DualQuat<float> a{quarter_turn(), Vec3<float>{1, 2, 3}};
    const DualQuat<float> b{math::angle_axis(0.7F, Vec3<float>{1, 1, 0}), Vec3<float>{-4, 0, 2}};
    const Vec3<float> p{0.5F, -1, 2};

    // a | b applies a first, as a * b applies b first
    check_near(point(p) | (a | b), point(p) | a | b);
    check_near(point(p) | (b * a), point(p) | a | b);
    DualQuat<float> c = b;
    c *= a;
    check_near(point(p) | c, point(p) | a | b);

    check_near(point(p) | a | math::inverse(a), p);
    check_near(point(p) | (a | b) | math::inverse(a | b), p);
    check_near(point(p) | math::inverse(a | b), point(p) | (math::inverse(b) | math::inverse(a)));

    // Scaling a unit dual quaternion leaves it to normalize()
    const DualQuat<float> scaled = a * 3.F;
    check_near(point(p) | math::normalize(scaled), point(p) | a);
    check_near(point(p) | (scaled / 3.F), point(p) | a);
    check_near(point(p) | -a, point(p) | a);
}

TEST_CASE("dual quaternions blend rigidly", "[math][dual_quaternion]")
{
    const DualQuat<float> from{Quat<float>::identity(), Vec3<float>{0, 0, 0}};
    const DualQuat<float> to{quarter_turn(), Vec3<float>{2, 0, 0}};

    check_near(point(Vec3<float>{1, 0, 0}) | math::nlerp(from, to, 0.F), Vec3<float>{1, 0, 0});
    check_near(point(Vec3<float>{1, 0, 0}) | math::nlerp(from, to, 1.F), Vec3<float>{2, 1, 0});

    // The blend stays rigid: unit real part, no scale
    const DualQuat<float> half = math::nlerp(from, to, 0.5F);
    CHECK_THAT(half.real.length(), WithinAbs(1, 1e-6));
    CHECK_THAT(math::length(direction(Vec3<float>{1, 0, 0}) | half), WithinAbs(1, 1e-6));

    // -to is the same transform, and blends the same way
    check_near(point(Vec3<float>{1, 0, 0}) | math::nlerp(from, -to, 0.5F),
               point(Vec3<float>{1, 0, 0}) | half);

    // dlb() of two equal weights is the halfway nlerp()
    const std::array transforms{from, -to};
    const std::array weights{0.5F, 0.5F};
    check_near(point(Vec3<float>{1, 0, 0}) | math::dlb<float>(transforms, weights),
               point(Vec3<float>{1, 0, 0}) | half);
    check_near(point(Vec3<float>{1, 2, 3}) | math::dlb<float>({}, {}), Vec3<float>{1, 2, 3});
}
