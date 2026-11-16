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

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::direction;
using math::point;
using math::Quatd;
using math::Quatf;
using math::Vec3f;
using math::Vec4f;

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

/**
 * @brief Checks that two quaternions are the same rotation: equal, or
 *        opposite, since `q` and `-q` rotate alike.
 * @param[in] value The quaternion to check
 * @param[in] expected The expected quaternion
 */
void check_same_rotation(const Quatf& value, const Quatf& expected)
{
    CHECK_THAT(std::abs(math::dot(value, expected)), WithinAbs(1, 1e-5));
}

constexpr Quatf I{0, 1, 0, 0}; ///< The unit i.
constexpr Quatf J{0, 0, 1, 0}; ///< The unit j.
constexpr Quatf K{0, 0, 0, 1}; ///< The unit k.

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
    STATIC_REQUIRE(sizeof(Quatf) == 4 * sizeof(float));
    STATIC_REQUIRE(std::is_standard_layout_v<Quatf>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Quatd>);
    STATIC_REQUIRE(std::is_same_v<math::Quat<>, Quatf>);

    // Zero by default, like vectors and matrices; the constructor takes w first
    STATIC_REQUIRE(Quatf{} == Quatf{0, 0, 0, 0});
    STATIC_REQUIRE(Quatf::identity() == Quatf{1, 0, 0, 0});
    constexpr Quatf q{4, 1, 2, 3};
    STATIC_REQUIRE(q.w() == 4 && q.x() == 1 && q.y() == 2 && q.z() == 3);
    STATIC_REQUIRE(Quatf{4, Vec3f{1, 2, 3}} == q);
    STATIC_REQUIRE(Quatd{q} == Quatd{4, 1, 2, 3});
}

TEST_CASE("the product follows Hamilton's rules", "[math][quaternion]")
{
    STATIC_REQUIRE(I * I == Quatf{-1, 0, 0, 0});
    STATIC_REQUIRE(I * J == K);
    STATIC_REQUIRE(J * I == -K);
    STATIC_REQUIRE(J * K == I);
    STATIC_REQUIRE(K * I == J);
    STATIC_REQUIRE(Quatf::identity() * Quatf{4, 1, 2, 3} == Quatf{4, 1, 2, 3});

    // The pipe applies its left side first: a | b is b * a, still a quaternion
    STATIC_REQUIRE((I | J) == J * I);
    STATIC_REQUIRE(std::is_same_v<decltype(I | J), Quatf>);

    constexpr Quatf q{1, 2, 3, 4};
    STATIC_REQUIRE(q + q == q * 2);
    STATIC_REQUIRE(2 * q - q == q);
    STATIC_REQUIRE(q / 2 == Quatf{0.5F, 1, 1.5F, 2});
    Quatf r = q;
    r *= I;
    CHECK(r == q * I);
}

TEST_CASE("conjugate, inverse and length", "[math][quaternion]")
{
    constexpr Quatf q{1, 2, 3, 4};
    STATIC_REQUIRE(math::conjugate(q) == Quatf{1, -2, -3, -4});
    STATIC_REQUIRE(math::length2(q) == 30);
    STATIC_REQUIRE(math::dot(q, Quatf{1, 1, 1, 1}) == 10);
    STATIC_REQUIRE(math::inverse(Quatf{2, 0, 0, 0}) == Quatf{0.5F, 0, 0, 0});
    STATIC_REQUIRE(math::inverse(I) == -I);

    const Quatf product = q * math::inverse(q);
    CHECK_THAT(product.w(), WithinAbs(1, 1e-6));
    CHECK_THAT(product.x(), WithinAbs(0, 1e-6));
    CHECK_THAT(product.y(), WithinAbs(0, 1e-6));
    CHECK_THAT(product.z(), WithinAbs(0, 1e-6));
    CHECK_THAT(math::length(math::normalize(q)), WithinAbs(1, 1e-6));
    CHECK(math::normalize(Quatf{}) == Quatf::identity());
    CHECK(q.normalize() == math::normalize(q));
}

TEST_CASE("quaternions rotate vectors", "[math][quaternion]")
{
    const Quatf quarter = math::angle_axis(math::radians(90.F), Vec3f{0, 0, 2});
    check_near(quarter * Vec3f{1, 0, 0}, Vec3f{0, 1, 0});
    check_near(point(Vec3f{1, 0, 0}) | quarter, Vec3f{0, 1, 0});
    check_near(direction(Vec3f{0, 1, 0}) | quarter, Vec3f{-1, 0, 0});
    check_near(Vec4f{1, 0, 0, 0} | quarter, Vec4f{0, 1, 0, 0});
    check_near(quarter.basis() * Vec3f{1, 2, 3}, quarter * Vec3f{1, 2, 3});
    check_near(quarter.matrix() * Vec4f{1, 2, 3, 1}, Vec4f{quarter * Vec3f{1, 2, 3}, 1});

    // The same rotation as the pipeline's rotate()
    const auto turned = math::rotate(math::radians(90.F), Vec3f{0, 0, 1});
    check_near(point(Vec3f{1, 2, 3}) | quarter, point(Vec3f{1, 2, 3}) | turned);

    // A plain Vec3 does not pipe, as with every stage; q * v takes it
    STATIC_REQUIRE(!Pipes<Vec3f, Quatf>);
    STATIC_REQUIRE(Pipes<math::Point<float, 3>, Quatf>);
}

TEST_CASE("quaternions join chains", "[math][quaternion]")
{
    const Quatf quarter = math::angle_axis(math::radians(90.F), Vec3f{0, 0, 1});
    const auto model    = math::translate(Vec3f{1, 0, 0}) | quarter | math::scale(Vec3f{2});
    check_near(point(Vec3f{0, 0, 0}) | model, Vec3f{0, 2, 0});
    check_near(point(point(Vec3f{0, 0, 0}) | model) | math::inverse(model), Vec3f{0, 0, 0});
    check_near(model.matrix() * Vec4f{0, 0, 0, 1}, Vec4f{0, 2, 0, 1});

    // Two rotations in a row stay one quaternion
    const Quatf half = quarter | quarter;
    check_near(half * Vec3f{1, 0, 0}, Vec3f{-1, 0, 0});
}

TEST_CASE("quaternions convert to and from matrices and Euler angles", "[math][quaternion]")
{
    const Quatf q = math::normalize(Quatf{0.7F, 0.1F, -0.5F, 0.3F});
    check_same_rotation(Quatf::from_matrix(q.basis()), q);
    check_same_rotation(Quatf::from_matrix(q.matrix()), q);

    // A 180 degree turn has w = 0: the matrix path picks another component
    check_same_rotation(Quatf::from_matrix(I.basis()), I);

    using math::letters::X;
    using math::letters::Y;
    using math::letters::Z;
    const Vec3f angles{0.3F, -0.4F, 1.2F};
    const Quatf fromEuler = Quatf::from_euler<X, Y, Z>(angles.x(), angles.y(), angles.z());
    check_near(math::euler_angles<X, Y, Z>(fromEuler), angles);
    CHECK_THAT(math::pitch(fromEuler), WithinAbs(0.3, 1e-5));
    CHECK_THAT(math::yaw(fromEuler), WithinAbs(-0.4, 1e-5));
    CHECK_THAT(math::roll(fromEuler), WithinAbs(1.2, 1e-5));

    // One axis turns about it alone
    check_same_rotation(Quatf::from_euler<X>(0.5F), math::angle_axis(0.5F, Vec3f{1, 0, 0}));

    // The quaternion and the matrix of the same order agree, in any order
    check_same_rotation(Quatf::from_euler<Y, X, Z>(0.3F, -0.4F, 1.2F),
                        Quatf::from_matrix(math::rotate<Y, X, Z>(0.3F, -0.4F, 1.2F).basis));
    check_same_rotation(Quatf::from_euler<Z, X, Z>(0.3F, -0.4F, 1.2F),
                        Quatf::from_matrix(math::rotate<Z, X, Z>(0.3F, -0.4F, 1.2F).basis));
    check_same_rotation(Quatf::from_euler<X, Z>(0.3F, -0.4F),
                        Quatf::from_matrix(math::rotate<X, Z>(0.3F, -0.4F).basis));
}

TEST_CASE("angle and axis take a rotation apart", "[math][quaternion]")
{
    const Quatf q = math::angle_axis(1.25F, Vec3f{1, 2, 2});
    CHECK_THAT(math::angle(q), WithinAbs(1.25, 1e-5));
    check_near(math::axis(q), Vec3f{1, 2, 2} / 3);
    CHECK(math::axis(Quatf::identity()) == Vec3f{0, 0, 1});
    CHECK_THAT(math::angle(Quatf::identity()), WithinAbs(0, 1e-6));
}

TEST_CASE("slerp and nlerp interpolate along the shorter arc", "[math][quaternion]")
{
    const Quatf from = Quatf::identity();
    const Quatf to   = math::angle_axis(math::radians(90.F), Vec3f{0, 0, 1});
    check_same_rotation(math::slerp(from, to, 0.F), from);
    check_same_rotation(math::slerp(from, to, 1.F), to);
    CHECK_THAT(math::angle(math::slerp(from, to, 0.5F)), WithinAbs(math::radians(45.F), 1e-5));
    CHECK_THAT(math::angle(math::slerp(from, to, 0.25F)), WithinAbs(math::radians(22.5F), 1e-5));

    // -to is the same rotation: still the short way, not 270 degrees
    CHECK_THAT(math::angle(math::slerp(from, -to, 0.5F)), WithinAbs(math::radians(45.F), 1e-5));

    // One spin adds a full turn on the way
    check_same_rotation(math::slerp(from, to, 1.F, 1), to);
    CHECK_THAT(std::abs(math::dot(math::slerp(from, to, 0.5F, 1), math::slerp(from, to, 0.5F))),
               WithinAbs(0, 1e-5));

    // nlerp stays unit length and lands on the same ends and middle
    CHECK_THAT(math::length(math::nlerp(from, to, 0.3F)), WithinAbs(1, 1e-6));
    check_same_rotation(math::nlerp(from, to, 0.5F), math::slerp(from, to, 0.5F));
    check_same_rotation(math::nlerp(from, -to, 1.F), to);
}

TEST_CASE("look_rotation turns the forward axis to a direction", "[math][quaternion]")
{
    const Vec3f target = math::normalize(Vec3f{1, 0, -1});
    const Vec3f up{0, 1, 0};
    check_near(math::look_rotation(target, up) * Vec3f{0, 0, -1}, target);
    check_near(math::look_rotation<math::LeftHanded>(target, up) * Vec3f{0, 0, 1}, target);
    check_near(math::look_rotation(target, up) * up, up);
}

TEST_CASE("quaternions compare coefficient by coefficient", "[math][quaternion]")
{
    constexpr Quatf a{1, 2, 3, 4};
    constexpr Quatf b{1, 2.5F, 3, 4};
    STATIC_REQUIRE(math::equal(a, b) == math::Vec4<bool>{false, true, true, true});
    STATIC_REQUIRE(math::not_equal(a, b) == math::Vec4<bool>{true, false, false, false});
    STATIC_REQUIRE(all(math::equal(a, b, 0.5F)));
    STATIC_REQUIRE(any(math::not_equal(a, b, 0.25F)));
    STATIC_REQUIRE(a != b);
}

TEST_CASE("quaternions copy their components from spans, w last", "[math][quaternion]")
{
    // Memory order, x, y, z, w, as glTF stores rotations
    constexpr std::array<float, 4> stored{0.5F, -0.5F, 0.5F, 0.5F};
    constexpr Quatf q{stored};
    STATIC_REQUIRE(q == Quatf{0.5F, 0.5F, -0.5F, 0.5F});
    STATIC_REQUIRE(q.w() == 0.5F);
    STATIC_REQUIRE(q.y() == -0.5F);
    CHECK(std::bit_cast<std::array<float, 4>>(q) == stored);

    STATIC_REQUIRE(!std::is_constructible_v<Quatf, std::array<float, 3>>);
    STATIC_REQUIRE(!std::is_constructible_v<Quatf, std::array<double, 4>>);
}
