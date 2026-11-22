/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Projection.test.cpp
 * @brief Unit tests for `aest.math:projection`.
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

TEST_CASE("angle and oriented_angle measure between vectors", "[math][projection]")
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

TEST_CASE("slerp turns between vectors at a steady rate", "[math][projection]")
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

TEST_CASE("proj, perp and orthonormalize split vectors", "[math][projection]")
{
    STATIC_REQUIRE(proj(Vec3<float>{3, 4, 5}, Vec3<float>{0, 2, 0}) == Vec3<float>{0, 4, 0});
    STATIC_REQUIRE(perp(Vec3<float>{3, 4, 5}, Vec3<float>{0, 2, 0}) == Vec3<float>{3, 0, 5});
    check_near(orthonormalize(Vec3<float>{1, 1, 0}, Vec3<float>{2, 0, 0}), Vec3<float>{0, 1, 0});

    const Mat3 skewed{Vec3<float>{2, 0, 0}, Vec3<float>{1, 3, 0}, Vec3<float>{1, 1, 5}};
    const Mat3 basis = orthonormalize(skewed);
    check_near(basis, Mat3<float>::identity());

    const Mat3 rotated = rotate(0.7F, Vec3<float>{1, 2, 3}).basis;
    check_near(orthonormalize(rotated * 1.5F), rotated);
}
} // namespace aest::math::tests
