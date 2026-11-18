/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Rotation.test.cpp
 * @brief Unit tests for `aest.math:rotation`.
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

constexpr float QUARTER = HALF_PI<float>; ///< A quarter turn.
} // namespace

TEST_CASE("angle and oriented_angle measure between vectors", "[math][rotation]")
{
    CHECK_THAT(angle(Vec3<float>{1, 0, 0}, Vec3<float>{0, 3, 0}), WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(angle(Vec3<float>{2, 0, 0}, Vec3<float>{-1, 0, 0}), WithinAbs(PI<float>, 1e-6));
    CHECK_THAT(angle(Vec2<float>{1, 1}, Vec2<float>{2, 2}), WithinAbs(0, 1e-6));

    // Accurate for tiny angles, where acos of the dot product gives 0
    CHECK_THAT(angle(Vec3<float>{1, 0, 0}, Vec3<float>{1, 1e-4F, 0}), WithinAbs(1e-4, 1e-9));

    CHECK_THAT(oriented_angle(Vec2<float>{1, 0}, Vec2<float>{0, 2}), WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(oriented_angle(Vec2<float>{1, 0}, Vec2<float>{0, -2}), WithinAbs(-QUARTER, 1e-6));
    CHECK_THAT(oriented_angle(Vec3<float>{1, 0, 0}, Vec3<float>{0, 1, 0}, Vec3<float>{0, 0, 1}),
               WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(oriented_angle(Vec3<float>{1, 0, 0}, Vec3<float>{0, 1, 0}, Vec3<float>{0, 0, -1}),
               WithinAbs(-QUARTER, 1e-6));
}

TEST_CASE("rotation turns one direction into another", "[math][rotation]")
{
    const Vec3<float> from{1, 2, 3};
    const Vec3<float> to{-2, 0.5F, 1};
    const Quat<float> q = rotation(from, to);
    CHECK_THAT(length(q), WithinAbs(1, 1e-6));
    check_near(normalize(q * from), normalize(to));

    // The shortest turn: about their cross product
    check_near(axis(q), normalize(cross(from, to)));
    CHECK_THAT(angle(q), WithinAbs(angle(from, to), 1e-5));

    check_near(Vec4<float>{rotation(from, from * 2.F).w(), 0, 0, 0}, Vec4<float>{1, 0, 0, 0});

    // Opposite directions: a half turn about some perpendicular axis
    const Quat<float> half = rotation(Vec3<float>{0, 0, 2}, Vec3<float>{0, 0, -1});
    check_near(half * Vec3<float>{0, 0, 1}, Vec3<float>{0, 0, -1});
    CHECK_THAT(dot(axis(half), Vec3<float>{0, 0, 1}), WithinAbs(0, 1e-6));
    const Quat<float> flipX = rotation(Vec3<float>{1, 0, 0}, Vec3<float>{-1, 0, 0});
    check_near(flipX * Vec3<float>{1, 0, 0}, Vec3<float>{-1, 0, 0});
}

TEST_CASE("axis_angle and interpolate take rotations apart", "[math][rotation]")
{
    const auto parts = axis_angle(rotate(2.5F, Vec3<float>{0, 3, 4}).basis);
    check_near(parts.axis, Vec3<float>{0, 0.6F, 0.8F});
    CHECK_THAT(parts.angle, WithinAbs(2.5, 1e-5));

    // An angle over pi comes back under it, about the opposite axis
    const auto over = axis_angle(rotate(4.F, Vec3<float>{1, 0, 0}).matrix());
    check_near(over.axis, Vec3<float>{-1, 0, 0});
    CHECK_THAT(over.angle, WithinAbs(TWO_PI<float> - 4, 1e-5));

    const Mat4<float> from =
        (rotate(0.4F, Vec3<float>{0, 1, 0}) | translate(Vec3<float>{1, 2, 3})).matrix();
    const Mat4<float> to =
        (rotate(1.6F, Vec3<float>{0, 1, 0}) | translate(Vec3<float>{5, 2, -1})).matrix();
    check_near(interpolate(from, to, 0.F), from);
    check_near(interpolate(from, to, 1.F), to);
    check_near(interpolate(from, to, 0.25F),
               (rotate(0.7F, Vec3<float>{0, 1, 0}) | translate(Vec3<float>{2, 2, 2})).matrix());
}

TEST_CASE("slerp turns between vectors at a steady rate", "[math][rotation]")
{
    const Vec3<float> x{1, 0, 0};
    const Vec3<float> y{0, 1, 0};
    check_near(slerp(x, y, 0.5F),
               Vec3<float>{ONE_OVER_ROOT_TWO<float>, ONE_OVER_ROOT_TWO<float>, 0});
    check_near(slerp(x, y, 1.F / 3), Vec3<float>{std::cos(QUARTER / 3), std::sin(QUARTER / 3), 0});
    check_near(slerp(x, x, 0.3F), x);
    check_near(slerp(Vec2<float>{1, 0}, Vec2<float>{0, -1}, 0.5F),
               Vec2<float>{ONE_OVER_ROOT_TWO<float>, -ONE_OVER_ROOT_TWO<float>});
}

TEST_CASE("proj, perp and orthonormalize split vectors", "[math][rotation]")
{
    STATIC_REQUIRE(proj(Vec3<float>{3, 4, 5}, Vec3<float>{0, 2, 0}) == Vec3<float>{0, 4, 0});
    STATIC_REQUIRE(perp(Vec3<float>{3, 4, 5}, Vec3<float>{0, 2, 0}) == Vec3<float>{3, 0, 5});
    check_near(orthonormalize(Vec3<float>{1, 1, 0}, Vec3<float>{2, 0, 0}), Vec3<float>{0, 1, 0});

    const Mat3<float> skewed{Vec3<float>{2, 0, 0}, Vec3<float>{1, 3, 0}, Vec3<float>{1, 1, 5}};
    const Mat3<float> basis = orthonormalize(skewed);
    check_near(basis, Mat3<float>::identity());

    const Mat3<float> rotated = rotate(0.7F, Vec3<float>{1, 2, 3}).basis;
    check_near(orthonormalize(rotated * 1.5F), rotated);
}
} // namespace aest::math::tests
