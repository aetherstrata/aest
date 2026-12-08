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
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-6));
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

TEST_CASE("angle and signed_angle measure between vectors", "[math][projection]")
{
    CHECK_THAT(angle(Vec3{1.F, 0.F, 0.F}, Vec3{0.F, 3.F, 0.F}), WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(angle(Vec3{2.F, 0.F, 0.F}, Vec3{-1.F, 0.F, 0.F}), WithinAbs(PI<float>, 1e-6));
    CHECK_THAT(angle(Vec2{1.F, 1.F}, Vec2{2.F, 2.F}), WithinAbs(0, 1e-6));

    // Swizzle views of a non-const vector, alone or with a vector
    Vec4 w{1.F, 0.F, 3.F, -2.F};
    CHECK_THAT(angle(w.xy(), w.yz()), WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(angle(w.xyw(), Vec3{-1.F, 0.F, 2.F}), WithinAbs(PI<float>, 1e-6));

    // Accurate for tiny angles, where acos of the dot product gives 0
    CHECK_THAT(angle(Vec3{1.F, 0.F, 0.F}, Vec3{1.F, 1e-4F, 0.F}), WithinAbs(1e-4, 1e-9));

    CHECK_THAT(signed_angle(Vec2{1.F, 0.F}, Vec2{0.F, 2.F}), WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(signed_angle(Vec2{1.F, 0.F}, Vec2{0.F, -2.F}), WithinAbs(-QUARTER, 1e-6));
    CHECK_THAT(signed_angle(Vec3{1.F, 0.F, 0.F}, Vec3{0.F, 1.F, 0.F}, Vec3{0.F, 0.F, 1.F}),
               WithinAbs(QUARTER, 1e-6));
    CHECK_THAT(signed_angle(Vec3{1.F, 0.F, 0.F}, Vec3{0.F, 1.F, 0.F}, Vec3{0.F, 0.F, -1.F}),
               WithinAbs(-QUARTER, 1e-6));
}

TEST_CASE("slerp turns between vectors at a steady rate", "[math][projection]")
{
    const Vec3 x{1.F, 0.F, 0.F};
    const Vec3 y{0.F, 1.F, 0.F};
    check_near(slerp(x, y, 0.5F), Vec3{INV_ROOT_TWO<float>, INV_ROOT_TWO<float>, 0.F});
    check_near(slerp(x, y, 1.F / 3), Vec3{std::cos(QUARTER / 3), std::sin(QUARTER / 3), 0.F});
    check_near(slerp(x, x, 0.3F), x);
    check_near(slerp(Vec2{1.F, 0.F}, Vec2{0.F, -1.F}, 0.5F),
               Vec2{INV_ROOT_TWO<float>, -INV_ROOT_TWO<float>});

    // Swizzle views of a non-const vector, alone or with a vector
    Vec4 w{0.F, 1.F, 0.F, 1.F};
    check_near(slerp(w.yxz(), w.xyz(), 0.5F), Vec3{INV_ROOT_TWO<float>, INV_ROOT_TWO<float>, 0.F});
    check_near(slerp(w.yz(), Vec2{0.F, -1.F}, 0.5F),
               Vec2{INV_ROOT_TWO<float>, -INV_ROOT_TWO<float>});
}

TEST_CASE("slerp stays accurate near equal and opposite vectors", "[math][projection]")
{
    // Turns close to 0 and to pi, where the rounded dot product alone loses
    // the angle, against slerp in double precision of the same float inputs
    // Directions spread over the sphere by the golden angle, so that the
    // rounding of some of them goes the bad way
    for (const std::uint32_t index : std::views::iota(0U, 256U))
    {
        const double height = 1.0 - (2.0 * index + 1.0) / 256.0;
        const double around = 2.39996322972865332 * index;
        const double ring   = std::sqrt(1.0 - height * height);
        const Vec3<double> start{ring * std::cos(around), ring * std::sin(around), height};
        const Vec3<double> side = normalize(cross(start, Vec3{0.6, 0.0, 0.8}));
        for (const double turn : {0.0, 1e-6, 1e-3, 2.0, 2.7, 3.1, 3.14})
        {
            const Vec3<float> from = normalize(Vec3<float>{start});
            const Vec3<float> to =
                normalize(Vec3<float>{start * std::cos(turn) + side * std::sin(turn)});
            const Vec3<double> fromExact{from};
            const Vec3<double> toExact{to};
            const double exactTurn =
                std::atan2(length(cross(fromExact, toExact)), dot(fromExact, toExact));
            const Vec3<double> expected =
                exactTurn <= 0.0
                    ? fromExact
                    : (fromExact * std::sin(0.7 * exactTurn) + toExact * std::sin(0.3 * exactTurn))
                          / std::sin(exactTurn);
            const Vec3<float> found = slerp(from, to, 0.3F);
            CHECK(std::isfinite(found.x()));
            CHECK_THAT(distance(Vec3<double>{found}, expected), WithinAbs(0, 1e-4));
        }
    }
}

TEST_CASE("proj, perp and orthonormalize split vectors", "[math][projection]")
{
    STATIC_REQUIRE(proj(Vec3{3.F, 4.F, 5.F}, Vec3{0.F, 2.F, 0.F}) == Vec3{0.F, 4.F, 0.F});
    STATIC_REQUIRE(perp(Vec3{3.F, 4.F, 5.F}, Vec3{0.F, 2.F, 0.F}) == Vec3{3.F, 0.F, 5.F});

    // Swizzle views of a non-const vector, alone or with a vector
    Vec4 w{3.F, 4.F, 5.F, 2.F};
    CHECK(proj(w.xyz(), Vec3{0.F, 2.F, 0.F}) == Vec3{0.F, 4.F, 0.F});
    CHECK(perp(w.zyx(), Vec3{0.F, 2.F, 0.F}) == Vec3{5.F, 0.F, 3.F});
    Vec4 onto{0.F, 2.F, 0.F, 9.F};
    CHECK(proj(Vec3{3.F, 4.F, 5.F}, onto.xyz()) == Vec3{0.F, 4.F, 0.F});
    CHECK(perp(w.xyz(), onto.xyz()) == Vec3{3.F, 0.F, 5.F});
    check_near(orthonormalize(Vec3{1.F, 1.F, 0.F}, Vec3{2.F, 0.F, 0.F}), Vec3{0.F, 1.F, 0.F});

    const Mat3 skewed{Vec3{2.F, 0.F, 0.F}, Vec3{1.F, 3.F, 0.F}, Vec3{1.F, 1.F, 5.F}};
    const Mat3 basis = orthonormalize(skewed);
    check_near(basis, Mat3<float>::identity());

    const Mat3 rotated = rotate(0.7F, 1.F, 2.F, 3.F).basis;
    check_near(orthonormalize(rotated * 1.5F), rotated);
}
} // namespace aest::math::tests
