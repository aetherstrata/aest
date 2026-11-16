/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file EulerAngles.test.cpp
 * @brief Unit tests for `aest.math:euler_angles`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Mat3d;
using math::Vec3d;
using math::letters::X;
using math::letters::Y;
using math::letters::Z;

namespace
{
/**
 * @brief Checks that two vectors are close, component by component.
 * @param[in] value The vector to check
 * @param[in] expected The expected vector
 */
void check_near(const Vec3d& value, const Vec3d& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-12));
}

/**
 * @brief Checks that two matrices are close, element by element.
 * @param[in] value The matrix to check
 * @param[in] expected The expected matrix
 */
void check_near(const Mat3d& value, const Mat3d& expected)
{
    for (const auto [column, expectedColumn] : std::views::zip(value, expected))
        check_near(column, expectedColumn);
}

/**
 * @brief The unit vector of an axis.
 * @param[in] axis The axis: 0, 1 or 2
 * @return The unit vector along it.
 */
Vec3d unit(const std::size_t axis)
{
    Vec3d result;
    result[axis] = 1;
    return result;
}

/**
 * @brief Checks one order of three axes: rotate() against the chain of
 *        single rotations, and euler_angles() turning it back.
 * @tparam A The first axis
 * @tparam B The second axis
 * @tparam C The third axis
 */
template <std::size_t A, std::size_t B, std::size_t C>
void check_order()
{
    // The middle angle in the range euler_angles() returns
    constexpr bool PROPER = A == C;
    const Vec3d angles{0.3, PROPER ? 1.9 : -0.7, -2.6};
    const auto euler = math::rotate<A, B, C>(angles.x(), angles.y(), angles.z());
    const auto chain = math::rotate(angles.x(), unit(A)) | math::rotate(angles.y(), unit(B))
                     | math::rotate(angles.z(), unit(C));
    check_near(Mat3d{euler.matrix()}, Mat3d{chain.matrix()});
    check_near(math::euler_angles<A, B, C>(euler.basis), angles);
    check_near(math::euler_angles<A, B, C>(euler.matrix()), angles);

    // Any angles give some that make the same matrix
    const Vec3d wide{2.8, -2.9, 1.7};
    const Mat3d basis = math::rotate<A, B, C>(wide.x(), wide.y(), wide.z()).basis;
    const Vec3d found = math::euler_angles<A, B, C>(basis);
    check_near(math::rotate<A, B, C>(found.x(), found.y(), found.z()).basis, basis);
    if constexpr (PROPER)
        CHECK((found.y() >= 0 && found.y() <= math::PI<double>));
    else
        CHECK(std::abs(found.y()) <= math::HALF_PI<double>);

    // The quaternion of the same order
    const math::Quatd q = math::Quatd::from_euler<A, B, C>(angles.x(), angles.y(), angles.z());
    check_near(q.basis(), euler.basis);
    check_near(math::euler_angles<A, B, C>(q), angles);
}
} // namespace

TEST_CASE("orders of Euler angles are lists of axes", "[math][euler_angles]")
{
    STATIC_REQUIRE(math::EulerOrder<X>);
    STATIC_REQUIRE(math::EulerOrder<Y, X>);
    STATIC_REQUIRE(math::EulerOrder<Y, X, Z>);
    STATIC_REQUIRE(math::EulerOrder<Z, X, Z>);
    STATIC_REQUIRE_FALSE(math::EulerOrder<>);
    STATIC_REQUIRE_FALSE(math::EulerOrder<X, X, Y>);
    STATIC_REQUIRE_FALSE(math::EulerOrder<X, Y, Y>);
    STATIC_REQUIRE_FALSE(math::EulerOrder<X, Y, Z, X>);
    STATIC_REQUIRE_FALSE(math::EulerOrder<3>);
}

TEST_CASE("rotate turns about the world axes in the listed order", "[math][euler_angles]")
{
    check_near(math::rotate<X>(0.5).basis, math::rotate(0.5, Vec3d{1, 0, 0}).basis);
    check_near(math::rotate<Z>(0.5).basis, math::rotate(0.5, Vec3d{0, 0, 1}).basis);
    check_near(
        math::rotate<Y, X>(0.5, -1.0).basis,
        Mat3d{(math::rotate(0.5, Vec3d{0, 1, 0}) | math::rotate(-1.0, Vec3d{1, 0, 0})).matrix()});

    // A quarter turn about x, then about z: y goes to z, which stays
    const auto stage = math::rotate<X, Z>(math::HALF_PI<double>, math::HALF_PI<double>);
    check_near(math::point(Vec3d{0, 1, 0}) | stage, Vec3d{0, 0, 1});
    check_near(math::point(Vec3d{1, 0, 0}) | stage, Vec3d{0, 1, 0});
}

TEST_CASE("euler_angles turns every order back", "[math][euler_angles]")
{
    check_order<X, Y, Z>();
    check_order<X, Z, Y>();
    check_order<Y, X, Z>();
    check_order<Y, Z, X>();
    check_order<Z, X, Y>();
    check_order<Z, Y, X>();
    check_order<X, Y, X>();
    check_order<X, Z, X>();
    check_order<Y, X, Y>();
    check_order<Y, Z, Y>();
    check_order<Z, X, Z>();
    check_order<Z, Y, Z>();
}

TEST_CASE("euler_angles handles gimbal lock", "[math][euler_angles]")
{
    // A quarter turn about y lines x up with z: only the sum of the first
    // and last angles is fixed, and the angles found still give the matrix
    const Mat3d locked = math::rotate<X, Y, Z>(0.4, math::HALF_PI<double>, 0.3).basis;
    const Vec3d found  = math::euler_angles<X, Y, Z>(locked);
    CHECK_THAT(found.y(), WithinAbs(math::HALF_PI<double>, 1e-7));
    check_near(math::rotate<X, Y, Z>(found.x(), found.y(), found.z()).basis, locked);

    const Mat3d flat = math::rotate<Z, X, Z>(0.4, 0.0, 0.3).basis;
    const Vec3d none = math::euler_angles<Z, X, Z>(flat);
    CHECK_THAT(none.y(), WithinAbs(0, 1e-7));
    check_near(math::rotate<Z, X, Z>(none.x(), none.y(), none.z()).basis, flat);
}
