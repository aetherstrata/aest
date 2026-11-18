/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Decompose.test.cpp
 * @brief Unit tests for `aest.math:decompose`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Decomposition;
using math::Mat4;
using math::Quat;
using math::Vec3;
using math::Vec4;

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
 * @brief Checks that two 4x4 matrices are close, column by column.
 * @param[in] value The matrix to check
 * @param[in] expected The expected matrix
 */
void check_near(const Mat4<float>& value, const Mat4<float>& expected)
{
    for (const auto [column, expectedColumn] : std::views::zip(value, expected))
        check_near(column, expectedColumn);
}

/**
 * @brief Checks that two quaternions are the same rotation: equal, or
 *        opposite, since `q` and `-q` rotate alike.
 * @param[in] value The quaternion to check
 * @param[in] expected The expected quaternion
 */
void check_same_rotation(const Quat<float>& value, const Quat<float>& expected)
{
    CHECK_THAT(std::abs(math::dot(value, expected)), WithinAbs(1, 1e-5));
}
} // namespace

TEST_CASE("a value-initialized decomposition is the identity", "[math][decompose]")
{
    STATIC_REQUIRE(Decomposition<float>{}.matrix() == Mat4<float>::identity());
}

TEST_CASE("decompose takes translation, rotation and scale apart", "[math][decompose]")
{
    const Quat<float> turn = math::angle_axis(1.1F, Vec3<float>{1, -2, 0.5F});
    const Mat4<float> model =
        (math::scale(Vec3<float>{2, 0.5F, 3}) | turn | math::translate(Vec3<float>{4, -5, 6}))
            .matrix();
    const auto parts = math::decompose(model);
    REQUIRE(parts);
    check_near(parts->translation, Vec3<float>{4, -5, 6});
    check_near(parts->scale, Vec3<float>{2, 0.5F, 3});
    check_near(parts->skew, Vec3<float>{});
    check_near(parts->perspective, Vec4<float>{0, 0, 0, 1});
    check_same_rotation(parts->rotation, turn);
    check_near(parts->matrix(), model);
}

TEST_CASE("decompose keeps mirror images, skew and perspective", "[math][decompose]")
{
    // A mirror image: the scales turn negative, the rest stays a rotation
    const Mat4<float> mirrored =
        (math::scale(Vec3<float>{-1, 2, 2}) | math::rotate(0.5F, Vec3<float>{0, 0, 1})).matrix();
    const auto flipped = math::decompose(mirrored);
    REQUIRE(flipped);
    CHECK(flipped->scale.x() * flipped->scale.y() * flipped->scale.z() < 0);
    CHECK_THAT(math::length(flipped->rotation), WithinAbs(1, 1e-6));
    check_near(flipped->matrix(), mirrored);

    // Any invertible affine matrix, sheared too, comes back
    const Mat4<float> sheared{Vec4<float>{2, 0.3F, -0.1F, 0}, Vec4<float>{0.7F, 1.5F, 0.2F, 0},
                              Vec4<float>{-0.4F, 0.6F, 2.5F, 0}, Vec4<float>{1, 2, 3, 1}};
    const auto skewed = math::decompose(sheared);
    REQUIRE(skewed);
    check_near(skewed->matrix(), sheared);

    // A perspective matrix comes back divided by its element (3, 3)
    Mat4<float> projective     = sheared;
    projective(3, 0)           = 0.1F;
    projective(3, 1)           = -0.2F;
    projective(3, 2)           = 0.05F;
    projective(3, 3)           = 2;
    const auto withPerspective = math::decompose(projective);
    REQUIRE(withPerspective);
    check_near(withPerspective->matrix(), projective * 0.5F);
}

TEST_CASE("decompose rejects singular matrices", "[math][decompose]")
{
    CHECK(!math::decompose(Mat4<float>{}));
    CHECK(!math::decompose((math::scale(Vec3<float>{1, 0, 1})).matrix()));
    Mat4<float> noW = Mat4<float>::identity();
    noW(3, 3)       = 0;
    CHECK(!math::decompose(noW));

    // Small scales are no reason to fail
    CHECK(math::decompose(math::scale(Vec3<float>{1e-3F, 1e-3F, 1e-3F}).matrix()));
}
