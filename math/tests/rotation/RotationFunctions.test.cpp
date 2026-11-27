/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file RotationFunctions.test.cpp
 * @brief Unit tests for `aest.math:rotation_functions`.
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
 * @brief Checks that two vectors are close, component by component.
 * @tparam N The number of components
 * @param[in] value The vector to check
 * @param[in] expected The expected vector
 */
template <std::size_t N>
void check_near(const Vector<float, N>& value, const Vector<float, N>& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-5));
}

/**
 * @brief Checks that two matrices are close, column by column.
 * @tparam N The size of the matrices
 * @param[in] value The matrix to check
 * @param[in] expected The expected matrix
 */
template <std::size_t N>
void check_near(const Matrix<float, N, N>& value, const Matrix<float, N, N>& expected)
{
    for (const auto [column, expectedColumn] : std::views::zip(value, expected))
        check_near(column, expectedColumn);
}
} // namespace

TEST_CASE("Quaternion::between turns one direction into another", "[math][rotation_functions]")
{
    const Vec3<float> from{1, 2, 3};
    const Vec3<float> to{-2, 0.5F, 1};
    const Quat<float> q = Quat<float>::between(from, to);
    CHECK_THAT(length(q), WithinAbs(1, 1e-6));
    check_near(normalize(q * from), normalize(to));

    // The shortest turn: about their cross product
    const AxisAngle<float> parts = axis_angle(q);
    check_near(parts.axis, normalize(cross(from, to)));
    CHECK_THAT(parts.angle, WithinAbs(angle(from, to), 1e-5));

    check_near(Vec4<float>{Quat<float>::between(from, from * 2.F).w(), 0, 0, 0},
               Vec4<float>{1, 0, 0, 0});

    // Opposite directions: a half turn about some perpendicular axis
    const Quat<float> half = Quat<float>::between(Vec3<float>{0, 0, 2}, Vec3<float>{0, 0, -1});
    check_near(half * Vec3<float>{0, 0, 1}, Vec3<float>{0, 0, -1});
    CHECK_THAT(dot(axis_angle(half).axis, Vec3<float>{0, 0, 1}), WithinAbs(0, 1e-6));
    const Quat<float> flipX = Quat<float>::between(Vec3<float>{1, 0, 0}, Vec3<float>{-1, 0, 0});
    check_near(flipX * Vec3<float>{1, 0, 0}, Vec3<float>{-1, 0, 0});
}

TEST_CASE("axis_angle and interpolate take rotations apart", "[math][rotation_functions]")
{
    const auto parts = axis_angle(rotate(2.5F, Vec3<float>{0, 3, 4}).basis);
    check_near(parts.axis, Vec3<float>{0, 0.6F, 0.8F});
    CHECK_THAT(parts.angle, WithinAbs(2.5, 1e-5));

    // It unpacks into a structured binding, axis first
    const auto [axis, angle] = parts;
    check_near(axis, parts.axis);
    CHECK(angle == parts.angle);

    // The stage itself gives the same
    const auto fromStage = axis_angle(rotate(2.5F, Vec3<float>{0, 3, 4}));
    check_near(fromStage.axis, parts.axis);
    CHECK_THAT(fromStage.angle, WithinAbs(2.5, 1e-5));

    // An angle over pi comes back under it, about the opposite axis
    const auto over = axis_angle(rotate(4.F, Vec3<float>{1, 0, 0}).matrix());
    check_near(over.axis, Vec3<float>{-1, 0, 0});
    CHECK_THAT(over.angle, WithinAbs(TWO_PI<float> - 4, 1e-5));

    const Mat4 from =
        (rotate(0.4F, Vec3<float>{0, 1, 0}) | translate(Vec3<float>{1, 2, 3})).matrix();
    const Mat4 to =
        (rotate(1.6F, Vec3<float>{0, 1, 0}) | translate(Vec3<float>{5, 2, -1})).matrix();
    check_near(interpolate(from, to, 0.F), from);
    check_near(interpolate(from, to, 1.F), to);
    check_near(interpolate(from, to, 0.25F),
               (rotate(0.7F, Vec3<float>{0, 1, 0}) | translate(Vec3<float>{2, 2, 2})).matrix());
}
} // namespace aest::math::tests
