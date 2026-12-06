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

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;
using letters::X;
using letters::Y;
using letters::Z;

namespace
{
/**
 * @brief Checks that two vectors are close, component by component.
 * @param[in] value The vector to check
 * @param[in] expected The expected vector
 */
void check_near(const Vec3<double>& value, const Vec3<double>& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-12));
}

/**
 * @brief Checks that two matrices are close, element by element.
 * @param[in] value The matrix to check
 * @param[in] expected The expected matrix
 */
void check_near(const Mat3<double>& value, const Mat3<double>& expected)
{
    for (const auto [column, expectedColumn] : std::views::zip(value, expected))
        check_near(column, expectedColumn);
}

/**
 * @brief The unit vector of an axis.
 * @param[in] axis The axis: 0, 1 or 2
 * @return The unit vector along it.
 */
Vec3<double> unit(const std::size_t axis)
{
    Vec3<double> result;
    result[axis] = 1;
    return result;
}

/**
 * @brief The 24 rotations that map the axes onto the axes: their elements
 *        are exactly 0 and 1, so the Euler angles of many are in exact
 *        gimbal lock.
 * @return The rotation matrices.
 */
std::vector<Mat3<double>> axis_aligned_rotations()
{
    std::vector<Mat3<double>> result;
    std::array<std::size_t, 3> axes{0, 1, 2};
    do
    {
        for (const std::uint32_t signs : std::views::iota(0U, 8U))
        {
            Mat3<double> m;
            for (const std::size_t column : std::views::iota(0U, 3U))
                m[column] = unit(axes[column]) * ((signs >> column & 1U) != 0 ? -1.0 : 1.0);
            if (determinant(m) > 0)
                result.push_back(m);
        }
    } while (std::ranges::next_permutation(axes).found);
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
    const Vec3 angles{0.3, PROPER ? 1.9 : -0.7, -2.6};
    const auto euler = rotate<A, B, C>(angles.x(), angles.y(), angles.z());
    const auto chain =
        rotate(angles.x(), unit(A)) | rotate(angles.y(), unit(B)) | rotate(angles.z(), unit(C));
    check_near(Mat3<double>{euler.matrix()}, Mat3<double>{chain.matrix()});
    check_near(euler_angles<A, B, C>(euler.basis), angles);
    check_near(euler_angles<A, B, C>(euler.matrix()), angles);
    check_near(euler_angles<A, B, C>(euler), angles);

    // Any angles give some that make the same matrix
    const Vec3 wide{2.8, -2.9, 1.7};
    const Mat3<double> basis = rotate<A, B, C>(wide.x(), wide.y(), wide.z()).basis;
    const Vec3<double> found = euler_angles<A, B, C>(basis);
    check_near(rotate<A, B, C>(found.x(), found.y(), found.z()).basis, basis);
    if constexpr (PROPER)
        CHECK((found.y() >= 0 && found.y() <= PI<double>));
    else
        CHECK(std::abs(found.y()) <= HALF_PI<double>);

    // Exact gimbal lock, where the first angle is atan2 of zeros
    for (const Mat3<double>& aligned : axis_aligned_rotations())
    {
        const Vec3<double> exact = euler_angles<A, B, C>(aligned);
        check_near(rotate<A, B, C>(exact.x(), exact.y(), exact.z()).basis, aligned);
    }

    // The quaternion of the same order
    const Quat<double> q = Quat<double>::from_euler<A, B, C>(angles.x(), angles.y(), angles.z());
    check_near(q.basis(), euler.basis);
    check_near(euler_angles<A, B, C>(q), angles);
}
} // namespace

TEST_CASE("orders of Euler angles are lists of axes", "[math][euler_angles]")
{
    STATIC_REQUIRE(EulerOrder<X>);
    STATIC_REQUIRE(EulerOrder<Y, X>);
    STATIC_REQUIRE(EulerOrder<Y, X, Z>);
    STATIC_REQUIRE(EulerOrder<Z, X, Z>);
    STATIC_REQUIRE_FALSE(EulerOrder<>);
    STATIC_REQUIRE_FALSE(EulerOrder<X, X, Y>);
    STATIC_REQUIRE_FALSE(EulerOrder<X, Y, Y>);
    STATIC_REQUIRE_FALSE(EulerOrder<X, Y, Z, X>);
    STATIC_REQUIRE_FALSE(EulerOrder<3>);
}

TEST_CASE("rotate turns about the world axes in the listed order", "[math][euler_angles]")
{
    check_near(rotate<X>(0.5).basis, rotate(0.5, 1.0, 0.0, 0.0).basis);
    check_near(rotate<Z>(0.5).basis, rotate(0.5, 0.0, 0.0, 1.0).basis);
    check_near(rotate<Y, X>(0.5, -1.0).basis,
               Mat3<double>{(rotate(0.5, 0.0, 1.0, 0.0) | rotate(-1.0, 1.0, 0.0, 0.0)).matrix()});

    // A quarter turn about x, then about z: y goes to z, which stays
    const auto stage = rotate<X, Z>(HALF_PI<double>, HALF_PI<double>);
    check_near(point(Vec3{0.0, 1.0, 0.0}) | stage, Vec3{0.0, 0.0, 1.0});
    check_near(point(Vec3{1.0, 0.0, 0.0}) | stage, Vec3{0.0, 1.0, 0.0});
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
    const Mat3<double> locked = rotate<X, Y, Z>(0.4, HALF_PI<double>, 0.3).basis;
    const Vec3<double> found  = euler_angles<X, Y, Z>(locked);
    CHECK_THAT(found.y(), WithinAbs(HALF_PI<double>, 1e-7));
    check_near(rotate<X, Y, Z>(found.x(), found.y(), found.z()).basis, locked);

    const Mat3<double> flat = rotate<Z, X, Z>(0.4, 0.0, 0.3).basis;
    const Vec3<double> none = euler_angles<Z, X, Z>(flat);
    CHECK_THAT(none.y(), WithinAbs(0, 1e-7));
    check_near(rotate<Z, X, Z>(none.x(), none.y(), none.z()).basis, flat);
}
} // namespace aest::math::tests
