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

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Mat3f;
using math::Mat4f;
using math::Quatf;
using math::Vec2f;
using math::Vec3f;

namespace
{
/**
 * @brief Checks that two vectors are close, component by component.
 * @tparam N The number of components
 * @param[in] value The vector to check
 * @param[in] expected The expected vector
 */
template <std::size_t N>
void check_near(const math::Vector<float, N>& value, const math::Vector<float, N>& expected)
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
void check_near(const math::Matrix<float, N, N>& value, const math::Matrix<float, N, N>& expected)
{
    for (const auto [column, expectedColumn] : std::views::zip(value, expected))
        check_near(column, expectedColumn);
}

constexpr float QUARTER = math::HALF_PI<float>; ///< A quarter turn.
} // namespace

TEST_CASE("angle and oriented_angle measure between vectors", "[math][rotation]")
{
    CHECK_THAT(math::angle(Vec3f{1, 0, 0}, Vec3f{0, 3, 0}), WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(math::angle(Vec3f{2, 0, 0}, Vec3f{-1, 0, 0}), WithinAbs(math::PI<float>, 1e-6));
    CHECK_THAT(math::angle(Vec2f{1, 1}, Vec2f{2, 2}), WithinAbs(0, 1e-6));

    // Accurate for tiny angles, where acos of the dot product gives 0
    CHECK_THAT(math::angle(Vec3f{1, 0, 0}, Vec3f{1, 1e-4F, 0}), WithinAbs(1e-4, 1e-9));

    CHECK_THAT(math::oriented_angle(Vec2f{1, 0}, Vec2f{0, 2}), WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(math::oriented_angle(Vec2f{1, 0}, Vec2f{0, -2}), WithinAbs(-QUARTER, 1e-6));
    CHECK_THAT(math::oriented_angle(Vec3f{1, 0, 0}, Vec3f{0, 1, 0}, Vec3f{0, 0, 1}),
               WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(math::oriented_angle(Vec3f{1, 0, 0}, Vec3f{0, 1, 0}, Vec3f{0, 0, -1}),
               WithinAbs(-QUARTER, 1e-6));
}

TEST_CASE("rotation turns one direction into another", "[math][rotation]")
{
    const Vec3f from{1, 2, 3};
    const Vec3f to{-2, 0.5F, 1};
    const Quatf q = math::rotation(from, to);
    CHECK_THAT(math::length(q), WithinAbs(1, 1e-6));
    check_near(math::normalize(q * from), math::normalize(to));

    // The shortest turn: about their cross product
    check_near(math::axis(q), math::normalize(math::cross(from, to)));
    CHECK_THAT(math::angle(q), WithinAbs(math::angle(from, to), 1e-5));

    check_near(math::Vec4f{math::rotation(from, from * 2.F).w(), 0, 0, 0}, math::Vec4f{1, 0, 0, 0});

    // Opposite directions: a half turn about some perpendicular axis
    const Quatf half = math::rotation(Vec3f{0, 0, 2}, Vec3f{0, 0, -1});
    check_near(half * Vec3f{0, 0, 1}, Vec3f{0, 0, -1});
    CHECK_THAT(math::dot(math::axis(half), Vec3f{0, 0, 1}), WithinAbs(0, 1e-6));
    const Quatf flipX = math::rotation(Vec3f{1, 0, 0}, Vec3f{-1, 0, 0});
    check_near(flipX * Vec3f{1, 0, 0}, Vec3f{-1, 0, 0});
}

TEST_CASE("axis_angle and interpolate take rotations apart", "[math][rotation]")
{
    const auto parts = math::axis_angle(math::rotate(2.5F, Vec3f{0, 3, 4}).basis);
    check_near(parts.axis, Vec3f{0, 0.6F, 0.8F});
    CHECK_THAT(parts.angle, WithinAbs(2.5, 1e-5));

    // An angle over pi comes back under it, about the opposite axis
    const auto over = math::axis_angle(math::rotate(4.F, Vec3f{1, 0, 0}).matrix());
    check_near(over.axis, Vec3f{-1, 0, 0});
    CHECK_THAT(over.angle, WithinAbs(math::TWO_PI<float> - 4, 1e-5));

    const Mat4f from =
        (math::rotate(0.4F, Vec3f{0, 1, 0}) | math::translate(Vec3f{1, 2, 3})).matrix();
    const Mat4f to =
        (math::rotate(1.6F, Vec3f{0, 1, 0}) | math::translate(Vec3f{5, 2, -1})).matrix();
    check_near(math::interpolate(from, to, 0.F), from);
    check_near(math::interpolate(from, to, 1.F), to);
    check_near(math::interpolate(from, to, 0.25F),
               (math::rotate(0.7F, Vec3f{0, 1, 0}) | math::translate(Vec3f{2, 2, 2})).matrix());
}

TEST_CASE("slerp turns between vectors at a steady rate", "[math][rotation]")
{
    const Vec3f x{1, 0, 0};
    const Vec3f y{0, 1, 0};
    check_near(math::slerp(x, y, 0.5F),
               Vec3f{math::ONE_OVER_ROOT_TWO<float>, math::ONE_OVER_ROOT_TWO<float>, 0});
    check_near(math::slerp(x, y, 1.F / 3), Vec3f{std::cos(QUARTER / 3), std::sin(QUARTER / 3), 0});
    check_near(math::slerp(x, x, 0.3F), x);
    check_near(math::slerp(Vec2f{1, 0}, Vec2f{0, -1}, 0.5F),
               Vec2f{math::ONE_OVER_ROOT_TWO<float>, -math::ONE_OVER_ROOT_TWO<float>});
}

TEST_CASE("proj, perp and orthonormalize split vectors", "[math][rotation]")
{
    STATIC_REQUIRE(math::proj(Vec3f{3, 4, 5}, Vec3f{0, 2, 0}) == Vec3f{0, 4, 0});
    STATIC_REQUIRE(math::perp(Vec3f{3, 4, 5}, Vec3f{0, 2, 0}) == Vec3f{3, 0, 5});
    check_near(math::orthonormalize(Vec3f{1, 1, 0}, Vec3f{2, 0, 0}), Vec3f{0, 1, 0});

    const Mat3f skewed{Vec3f{2, 0, 0}, Vec3f{1, 3, 0}, Vec3f{1, 1, 5}};
    const Mat3f basis = math::orthonormalize(skewed);
    check_near(basis, Mat3f::identity());

    const Mat3f rotated = math::rotate(0.7F, Vec3f{1, 2, 3}).basis;
    check_near(math::orthonormalize(rotated * 1.5F), rotated);
}
