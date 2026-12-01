/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Quaternion.test.cpp
 * @brief Unit tests for `aest.math:quaternion`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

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

/**
 * @brief Checks that two quaternions are the same rotation: equal, or
 *        opposite, since `q` and `-q` rotate alike.
 * @param[in] value The quaternion to check
 * @param[in] expected The expected quaternion
 */
void check_same_rotation(const Quat<float>& value, const Quat<float>& expected)
{
    CHECK_THAT(std::abs(dot(value, expected)), WithinAbs(1, 1e-5));
}

constexpr Quat<float> I{0, 1, 0, 0}; ///< The unit i.
constexpr Quat<float> J{0, 0, 1, 0}; ///< The unit j.
constexpr Quat<float> K{0, 0, 0, 1}; ///< The unit k.

/**
 * @brief Whether a value of type @p V can be piped into a stage of type @p S.
 * @tparam V The value type
 * @tparam S The stage type
 */
template <typename V, typename S>
concept Pipes = requires(const V& value, const S& stage) { value | stage; };
} // namespace

TEST_CASE("quaternions are four tightly packed coefficients", "[math][quaternion]")
{
    STATIC_REQUIRE(sizeof(Quat<float>) == 4 * sizeof(float));
    STATIC_REQUIRE(std::is_standard_layout_v<Quat<float>>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Quat<double>>);
    STATIC_REQUIRE(std::is_same_v<Quat<float>, Quat<float>>);

    // Zero by default, like vectors and matrices; the constructor takes w first
    STATIC_REQUIRE(Quat<float>{} == Quat<float>{0, 0, 0, 0});
    STATIC_REQUIRE(Quat<float>::identity() == Quat<float>{1, 0, 0, 0});
    constexpr Quat<float> q{4, 1, 2, 3};
    STATIC_REQUIRE(q.w() == 4 && q.x() == 1 && q.y() == 2 && q.z() == 3);
    STATIC_REQUIRE(Quat<float>{4, Vec3{1.F, 2.F, 3.F}} == q);
    STATIC_REQUIRE(Quat<double>{q} == Quat<double>{4, 1, 2, 3});
}

TEST_CASE("the product follows Hamilton's rules", "[math][quaternion]")
{
    STATIC_REQUIRE(I * I == Quat<float>{-1, 0, 0, 0});
    STATIC_REQUIRE(I * J == K);
    STATIC_REQUIRE(J * I == -K);
    STATIC_REQUIRE(J * K == I);
    STATIC_REQUIRE(K * I == J);
    STATIC_REQUIRE(Quat<float>::identity() * Quat<float>{4, 1, 2, 3} == Quat<float>{4, 1, 2, 3});

    // The pipe applies its left side first: a | b is b * a, still a quaternion
    STATIC_REQUIRE((I | J) == J * I);
    STATIC_REQUIRE(std::is_same_v<decltype(I | J), Quat<float>>);

    constexpr Quat<float> q{1, 2, 3, 4};
    STATIC_REQUIRE(q + q == q * 2);
    STATIC_REQUIRE(2 * q - q == q);
    STATIC_REQUIRE(q / 2 == Quat<float>{0.5F, 1, 1.5F, 2});
    Quat<float> r = q;
    r *= I;
    CHECK(r == q * I);
}

TEST_CASE("conjugate, inverse and length", "[math][quaternion]")
{
    constexpr Quat<float> q{1, 2, 3, 4};
    STATIC_REQUIRE(conjugate(q) == Quat<float>{1, -2, -3, -4});
    STATIC_REQUIRE(length2(q) == 30);
    STATIC_REQUIRE(dot(q, Quat<float>{1, 1, 1, 1}) == 10);
    STATIC_REQUIRE(inverse(Quat<float>{2, 0, 0, 0}) == Quat<float>{0.5F, 0, 0, 0});
    STATIC_REQUIRE(inverse(I) == -I);

    const Quat<float> product = q * inverse(q);
    CHECK_THAT(product.w(), WithinAbs(1, 1e-6));
    CHECK_THAT(product.x(), WithinAbs(0, 1e-6));
    CHECK_THAT(product.y(), WithinAbs(0, 1e-6));
    CHECK_THAT(product.z(), WithinAbs(0, 1e-6));
    CHECK_THAT(length(normalize(q)), WithinAbs(1, 1e-6));
    CHECK(normalize(Quat<float>{}) == Quat<float>::identity());
    CHECK(q.normalize() == normalize(q));
}

TEST_CASE("quaternions rotate vectors", "[math][quaternion]")
{
    const Quat<float> quarter = Quat<float>::from_axis_angle(radians(90.F), Vec3{0.F, 0.F, 2.F});
    check_near(quarter * Vec3{1.F, 0.F, 0.F}, Vec3{0.F, 1.F, 0.F});
    Vec4 w{0.F, 0.F, 1.F, 7.F};
    check_near(quarter * w.zyx(), Vec3{0.F, 1.F, 0.F}); // a swizzle view
    check_near(point(Vec3{1.F, 0.F, 0.F}) | quarter, Vec3{0.F, 1.F, 0.F});
    check_near(direction(Vec3{0.F, 1.F, 0.F}) | quarter, Vec3{-1.F, 0.F, 0.F});
    check_near(Vec4{1.F, 0.F, 0.F, 0.F} | quarter, Vec4{0.F, 1.F, 0.F, 0.F});
    check_near(quarter.basis() * Vec3{1.F, 2.F, 3.F}, quarter * Vec3{1.F, 2.F, 3.F});
    check_near(quarter.matrix() * Vec4{1.F, 2.F, 3.F, 1.F},
               Vec4{quarter * Vec3{1.F, 2.F, 3.F}, 1.F});

    // The same rotation as the pipeline's rotate()
    const auto turned = rotate(radians(90.F), 0.F, 0.F, 1.F);
    check_near(point(Vec3{1.F, 2.F, 3.F}) | quarter, point(Vec3{1.F, 2.F, 3.F}) | turned);

    // A plain Vec3 does not pipe, as with every stage; q * v takes it
    STATIC_REQUIRE(!Pipes<Vec3<float>, Quat<float>>);
    STATIC_REQUIRE(Pipes<Point<float, 3>, Quat<float>>);
}

TEST_CASE("quaternions join chains", "[math][quaternion]")
{
    const Quat<float> quarter = Quat<float>::from_axis_angle(radians(90.F), Vec3{0.F, 0.F, 1.F});
    const auto model          = translate(1.F, 0.F, 0.F) | quarter | scale(Vec3{2.F});
    check_near(point(Vec3{0.F, 0.F, 0.F}) | model, Vec3{0.F, 2.F, 0.F});
    check_near(point(point(Vec3{0.F, 0.F, 0.F}) | model) | inverse(model), Vec3{0.F, 0.F, 0.F});
    check_near(model.matrix() * Vec4{0.F, 0.F, 0.F, 1.F}, Vec4{0.F, 2.F, 0.F, 1.F});

    // Two rotations in a row stay one quaternion
    const Quat<float> half = quarter | quarter;
    check_near(half * Vec3{1.F, 0.F, 0.F}, Vec3{-1.F, 0.F, 0.F});
}

TEST_CASE("quaternions convert to and from matrices and Euler angles", "[math][quaternion]")
{
    const Quat<float> q = normalize(Quat<float>{0.7F, 0.1F, -0.5F, 0.3F});
    check_same_rotation(Quat<float>::from_matrix(q.basis()), q);
    check_same_rotation(Quat<float>::from_matrix(q.matrix()), q);

    // A 180 degree turn has w = 0: the matrix path picks another component
    check_same_rotation(Quat<float>::from_matrix(I.basis()), I);

    using letters::X;
    using letters::Y;
    using letters::Z;
    const Vec3 angles{0.3F, -0.4F, 1.2F};
    const Quat<float> fromEuler =
        Quat<float>::from_euler<X, Y, Z>(angles.x(), angles.y(), angles.z());
    check_near(euler_angles<X, Y, Z>(fromEuler), angles);

    // One axis turns about it alone
    check_same_rotation(Quat<float>::from_euler<X>(0.5F),
                        Quat<float>::from_axis_angle(0.5F, Vec3{1.F, 0.F, 0.F}));

    // The quaternion and the matrix of the same order agree, in any order
    check_same_rotation(Quat<float>::from_euler<Y, X, Z>(0.3F, -0.4F, 1.2F),
                        Quat<float>::from_matrix(rotate<Y, X, Z>(0.3F, -0.4F, 1.2F).basis));
    check_same_rotation(Quat<float>::from_euler<Z, X, Z>(0.3F, -0.4F, 1.2F),
                        Quat<float>::from_matrix(rotate<Z, X, Z>(0.3F, -0.4F, 1.2F).basis));
    check_same_rotation(Quat<float>::from_euler<X, Z>(0.3F, -0.4F),
                        Quat<float>::from_matrix(rotate<X, Z>(0.3F, -0.4F).basis));
}

TEST_CASE("axis_angle takes a quaternion apart", "[math][quaternion]")
{
    const AxisAngle<float> parts =
        axis_angle(Quat<float>::from_axis_angle(1.25F, Vec3{1.F, 2.F, 2.F}));
    CHECK_THAT(parts.angle, WithinAbs(1.25, 1e-5));
    check_near(parts.axis, Vec3{1.F, 2.F, 2.F} / 3);

    // -q is the same rotation, and gives the same axis and angle
    const AxisAngle<float> negated =
        axis_angle(-Quat<float>::from_axis_angle(1.25F, Vec3{1.F, 2.F, 2.F}));
    CHECK_THAT(negated.angle, WithinAbs(1.25, 1e-5));
    check_near(negated.axis, Vec3{1.F, 2.F, 2.F} / 3);

    // A turn over pi comes back under it, about the opposite axis
    const AxisAngle<float> over =
        axis_angle(Quat<float>::from_axis_angle(4.F, Vec3{1.F, 0.F, 0.F}));
    CHECK_THAT(over.angle, WithinAbs(TWO_PI<float> - 4, 1e-5));
    check_near(over.axis, Vec3{-1.F, 0.F, 0.F});

    // Near the identity the angle stays accurate
    CHECK_THAT(axis_angle(Quat<float>::from_axis_angle(1e-4F, Vec3{0.F, 1.F, 0.F})).angle,
               WithinRel(1e-4F, 1e-3F));

    const AxisAngle<float> none = axis_angle(Quat<float>::identity());
    CHECK(none.axis == Vec3{0.F, 0.F, 1.F});
    CHECK_THAT(none.angle, WithinAbs(0, 1e-6));
}

TEST_CASE("slerp and nlerp interpolate along the shorter arc", "[math][quaternion]")
{
    const Quat<float> from = Quat<float>::identity();
    const Quat<float> to   = Quat<float>::from_axis_angle(radians(90.F), Vec3{0.F, 0.F, 1.F});
    check_same_rotation(slerp(from, to, 0.F), from);
    check_same_rotation(slerp(from, to, 1.F), to);
    CHECK_THAT(axis_angle(slerp(from, to, 0.5F)).angle, WithinAbs(radians(45.F), 1e-5));
    CHECK_THAT(axis_angle(slerp(from, to, 0.25F)).angle, WithinAbs(radians(22.5F), 1e-5));

    // -to is the same rotation: still the short way, not 270 degrees
    CHECK_THAT(axis_angle(slerp(from, -to, 0.5F)).angle, WithinAbs(radians(45.F), 1e-5));

    // One spin adds a full turn on the way
    check_same_rotation(slerp(from, to, 1.F, 1), to);
    CHECK_THAT(std::abs(dot(slerp(from, to, 0.5F, 1), slerp(from, to, 0.5F))), WithinAbs(0, 1e-5));

    // nlerp stays unit length and lands on the same ends and middle
    CHECK_THAT(length(nlerp(from, to, 0.3F)), WithinAbs(1, 1e-6));
    check_same_rotation(nlerp(from, to, 0.5F), slerp(from, to, 0.5F));
    check_same_rotation(nlerp(from, -to, 1.F), to);
}

TEST_CASE("look_toward turns the forward axis to a direction", "[math][quaternion]")
{
    const Vec3 target = normalize(Vec3{1.F, 0.F, -1.F});
    const Vec3 up{0.F, 1.F, 0.F};
    check_near(Quat<float>::look_toward(target, up) * Vec3{0.F, 0.F, -1.F}, target);
    check_near(Quat<float>::look_toward<LeftHanded>(target, up) * Vec3{0.F, 0.F, 1.F}, target);
    check_near(Quat<float>::look_toward(target, up) * up, up);
}

TEST_CASE("quaternions compare coefficient by coefficient", "[math][quaternion]")
{
    constexpr Quat<float> a{1, 2, 3, 4};
    constexpr Quat<float> b{1, 2.5F, 3, 4};
    STATIC_REQUIRE(equal(a, b) == Vec4<bool>{false, true, true, true});
    STATIC_REQUIRE(not_equal(a, b) == Vec4<bool>{true, false, false, false});
    STATIC_REQUIRE(all(equal(a, b, 0.5F)));
    STATIC_REQUIRE(any(not_equal(a, b, 0.25F)));
    STATIC_REQUIRE(a != b);
}

TEST_CASE("quaternions copy their components from spans, w last", "[math][quaternion]")
{
    // Memory order, x, y, z, w, as glTF stores rotations
    constexpr std::array<float, 4> stored{0.5F, -0.5F, 0.5F, 0.5F};
    constexpr Quat<float> q{stored};
    STATIC_REQUIRE(q == Quat<float>{0.5F, 0.5F, -0.5F, 0.5F});
    STATIC_REQUIRE(q.w() == 0.5F);
    STATIC_REQUIRE(q.y() == -0.5F);
    CHECK(std::bit_cast<std::array<float, 4>>(q) == stored);

    STATIC_REQUIRE(!std::is_constructible_v<Quat<float>, std::array<float, 3>>);
    STATIC_REQUIRE(!std::is_constructible_v<Quat<float>, std::array<double, 4>>);
}
} // namespace aest::math::tests
