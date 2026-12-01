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

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;

namespace
{
/**
 * @brief Checks that two vector-like values are close, component by component.
 * @tparam A The type of @p value
 * @tparam B The type of @p expected, of the same size
 * @param[in] value The value to check
 * @param[in] expected The expected value
 */
template <VectorLike A, VectorLike B>
void check_near(const A& value, const B& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-5));
}

/** @brief A quarter turn about +z. @return The rotation. */
Quat<float> quarter_turn()
{
    return Quat<float>::from_axis_angle(HALF_PI<float>, Vec3{0.F, 0.F, 1.F});
}
} // namespace

TEST_CASE("dual quaternions build, compare and convert", "[math][dual_quaternion]")
{
    STATIC_REQUIRE(AffineStage<DualQuat<float>>);
    STATIC_REQUIRE(std::same_as<DualQuat<float>, DualQuat<float>>);

    constexpr DualQuat<float> zero;
    STATIC_REQUIRE(zero.real == Quat<float>{} && zero.dual == Quat<float>{});
    constexpr DualQuat<float> identity = DualQuat<float>::identity();
    STATIC_REQUIRE(identity.real == Quat<float>::identity());
    STATIC_REQUIRE((point(Vec3{1.F, 2.F, 3.F}) | identity) == Vec3{1.F, 2.F, 3.F});

    // A pure translation is exact at compile time
    constexpr DualQuat<float> moved{Quat<float>::identity(), Vec3{1.F, 2.F, 3.F}};
    STATIC_REQUIRE(moved.translation() == Vec3{1.F, 2.F, 3.F});
    STATIC_REQUIRE((point(Vec3{1.F, 1.F, 1.F}) | moved) == Vec3{2.F, 3.F, 4.F});
    STATIC_REQUIRE((direction(Vec3{1.F, 1.F, 1.F}) | moved) == Vec3{1.F, 1.F, 1.F});
    STATIC_REQUIRE(DualQuat<float>{moved.columns()} == moved);
    STATIC_REQUIRE(-(-moved) == moved && +moved == moved);

    const DualQuat<double> wide{moved};
    CHECK(wide.translation() == Vec3{1.0, 2.0, 3.0});
}

TEST_CASE("dual quaternions turn, then move", "[math][dual_quaternion]")
{
    const DualQuat<float> transform{quarter_turn(), Vec3{10.F, 0.F, 0.F}};
    check_near(transform.translation(), Vec3{10.F, 0.F, 0.F});

    // Turned first, so +x goes to +y, then moved
    const Vec3 p{1.F, 0.F, 0.F};
    check_near(point(p) | transform, Vec3{10.F, 1.F, 0.F});
    check_near(transform * p, Vec3{10.F, 1.F, 0.F});
    Vec4 w{0.F, 0.F, 1.F, 7.F};
    check_near(transform * w.zyx(), Vec3{10.F, 1.F, 0.F}); // a swizzle view
    check_near(point(p) | transform, point(p) | quarter_turn() | translate(10.F, 0.F, 0.F));
    check_near(direction(p) | transform, Vec3{0.F, 1.F, 0.F});
    check_near(normal(p) | transform, Vec3{0.F, 1.F, 0.F});
    check_near(Vec4{1.F, 0.F, 0.F, 0.F} | transform, Vec4{0.F, 1.F, 0.F, 0.F});
    check_near(Vec4{1.F, 0.F, 0.F, 1.F} | transform, Vec4{10.F, 1.F, 0.F, 1.F});

    // Its matrix, its affine form and a chain agree
    const Mat4 matrix = transform.matrix();
    check_near(matrix * Vec4{1.F, 0.F, 0.F, 1.F}, Vec4{10.F, 1.F, 0.F, 1.F});
    check_near(point(p) | (transform | scale(Vec3{2.F})), Vec3{20.F, 2.F, 0.F});
    check_near((translate(0.F, 0.F, 5.F) | transform).matrix() * Vec4{p, 1.F},
               Vec4{10.F, 1.F, 5.F, 1.F});

    const DualQuat<float> back = DualQuat<float>::from_matrix(matrix);
    check_near(point(p) | back, Vec3{10.F, 1.F, 0.F});
}

TEST_CASE("dual quaternions compose and invert", "[math][dual_quaternion]")
{
    const DualQuat<float> a{quarter_turn(), Vec3{1.F, 2.F, 3.F}};
    const DualQuat<float> b{Quat<float>::from_axis_angle(0.7F, Vec3{1.F, 1.F, 0.F}),
                            Vec3{-4.F, 0.F, 2.F}};
    const Vec3 p{0.5F, -1.F, 2.F};

    // a | b applies a first, as a * b applies b first
    check_near(point(p) | (a | b), point(p) | a | b);
    check_near(point(p) | (b * a), point(p) | a | b);
    DualQuat<float> c = b;
    c *= a;
    check_near(point(p) | c, point(p) | a | b);

    check_near(point(p) | a | inverse(a), p);
    check_near(point(p) | (a | b) | inverse(a | b), p);
    check_near(point(p) | inverse(a | b), point(p) | (inverse(b) | inverse(a)));

    // Scaling a unit dual quaternion leaves it to normalize()
    const DualQuat<float> scaled = a * 3.F;
    check_near(point(p) | normalize(scaled), point(p) | a);
    check_near(point(p) | (scaled / 3.F), point(p) | a);
    check_near(point(p) | -a, point(p) | a);
}

TEST_CASE("dual quaternions blend rigidly", "[math][dual_quaternion]")
{
    const DualQuat<float> from{Quat<float>::identity(), Vec3{0.F, 0.F, 0.F}};
    const DualQuat<float> to{quarter_turn(), Vec3{2.F, 0.F, 0.F}};

    check_near(point(Vec3{1.F, 0.F, 0.F}) | nlerp(from, to, 0.F), Vec3{1.F, 0.F, 0.F});
    check_near(point(Vec3{1.F, 0.F, 0.F}) | nlerp(from, to, 1.F), Vec3{2.F, 1.F, 0.F});

    // The blend stays rigid: unit real part, no scale
    const DualQuat<float> half = nlerp(from, to, 0.5F);
    CHECK_THAT(half.real.length(), WithinAbs(1, 1e-6));
    CHECK_THAT(length(direction(Vec3{1.F, 0.F, 0.F}) | half), WithinAbs(1, 1e-6));

    // -to is the same transform, and blends the same way
    check_near(point(Vec3{1.F, 0.F, 0.F}) | nlerp(from, -to, 0.5F),
               point(Vec3{1.F, 0.F, 0.F}) | half);

    // dlb() of two equal weights is the halfway nlerp()
    const std::array transforms{from, -to};
    const std::array weights{0.5F, 0.5F};
    check_near(point(Vec3{1.F, 0.F, 0.F}) | dlb<float>(transforms, weights),
               point(Vec3{1.F, 0.F, 0.F}) | half);
    check_near(point(Vec3{1.F, 2.F, 3.F}) | dlb<float>({}, {}), Vec3{1.F, 2.F, 3.F});
}
} // namespace aest::math::tests
