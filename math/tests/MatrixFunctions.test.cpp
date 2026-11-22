/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file MatrixFunctions.test.cpp
 * @brief Unit tests for `aest.math:matrix_functions`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;

TEST_CASE("transpose swaps rows and columns", "[math][matrix_functions]")
{

    constexpr auto matrix = Matrix<std::int32_t, 2, 3>::from_rows({1, 2, 3}, {4, 5, 6});
    STATIC_REQUIRE(transpose(matrix)
                   == Matrix<std::int32_t, 3, 2>::from_rows({1, 4}, {2, 5}, {3, 6}));
    STATIC_REQUIRE(transpose(transpose(matrix)) == matrix);
}

TEST_CASE("diagonal puts a vector on the diagonal", "[math][matrix_functions]")
{

    constexpr Vec3<double> scale{2, 3, 4};
    STATIC_REQUIRE(diagonal(scale) == Mat3<double>::from_rows({2, 0, 0}, {0, 3, 0}, {0, 0, 4}));
    STATIC_REQUIRE(diagonal(scale) * Vec3<double>{1} == scale);
}

TEST_CASE("determinant of a 3x3 matrix", "[math][matrix_functions]")
{
    using IMat3 = Mat3<std::int32_t>;

    STATIC_REQUIRE(determinant(IMat3::from_rows({2, 0, 0}, {0, 3, 0}, {0, 0, 4})) == 24);
    STATIC_REQUIRE(determinant(IMat3::from_rows({1, 2, 3}, {4, 5, 6}, {7, 8, 10})) == -3);
    STATIC_REQUIRE(determinant(IMat3::from_rows({1, 2, 3}, {4, 5, 6}, {7, 8, 9})) == 0);
}

TEST_CASE("inverse of a 3x3 matrix", "[math][matrix_functions]")
{
    using DMat3 = Mat3<double>;

    constexpr DMat3 scale = DMat3::from_rows({2, 0, 0}, {0, 4, 0}, {0, 0, 8});
    STATIC_REQUIRE(inverse(scale) == DMat3::from_rows({0.5, 0, 0}, {0, 0.25, 0}, {0, 0, 0.125}));

    constexpr DMat3 matrix = DMat3::from_rows({1, 2, 3}, {0, 1, 4}, {5, 6, 0});
    constexpr DMat3 known  = DMat3::from_rows({-24, 18, 5}, {20, -15, -4}, {-5, 4, 1});
    STATIC_REQUIRE(inverse(matrix) == known);

    // The product with the inverse is the identity
    constexpr DMat3 skewed = DMat3::from_rows({0.4, 0.35, 0.2}, {0.2, 0.7, 0.1}, {0.02, 0.1, 0.95});
    constexpr DMat3 identity = skewed * inverse(skewed);
    for (std::size_t row = 0; row < 3; ++row)
        for (std::size_t column = 0; column < 3; ++column)
            CHECK_THAT(identity(row, column), WithinAbs(row == column ? 1. : 0., 1e-12));
}

TEST_CASE("determinant of 2x2 and 4x4 matrices", "[math][matrix_functions]")
{

    STATIC_REQUIRE(determinant(Mat2<std::int32_t>::from_rows({3, 8}, {4, 6})) == -14);
    STATIC_REQUIRE(determinant(Mat2<double>{2}) == 4);

    STATIC_REQUIRE(determinant(Mat4<std::int32_t>{1}) == 1);
    STATIC_REQUIRE(determinant(Mat4<std::int32_t>::from_rows({2, 0, 0, 0}, {0, 3, 0, 0},
                                                             {0, 0, 4, 0}, {0, 0, 0, 5}))
                   == 120);
    STATIC_REQUIRE(determinant(Mat4<std::int32_t>::from_rows({1, 0, 2, -1}, {3, 0, 0, 5},
                                                             {2, 1, 4, -3}, {1, 0, 5, 0}))
                   == 30);

    // Swapping two rows flips the sign; equal rows make it 0
    STATIC_REQUIRE(determinant(Mat4<std::int32_t>::from_rows({3, 0, 0, 5}, {1, 0, 2, -1},
                                                             {2, 1, 4, -3}, {1, 0, 5, 0}))
                   == -30);
    STATIC_REQUIRE(determinant(Mat4<std::int32_t>::from_rows({1, 2, 3, 4}, {1, 2, 3, 4},
                                                             {5, 6, 7, 8}, {9, 1, 2, 3}))
                   == 0);
}

TEST_CASE("inverse of 2x2 and 4x4 matrices", "[math][matrix_functions]")
{
    using DMat2 = Mat2<double>;
    using DMat4 = Mat4<double>;

    STATIC_REQUIRE(inverse(DMat2::from_rows({4, 7}, {2, 6}))
                   == DMat2::from_rows({0.6, -0.7}, {-0.2, 0.4}));
    STATIC_REQUIRE(inverse(DMat4{1}) == DMat4{1});
    STATIC_REQUIRE(
        inverse(DMat4::from_rows({2, 0, 0, 0}, {0, 4, 0, 0}, {0, 0, 8, 0}, {0, 0, 0, 0.5}))
        == DMat4::from_rows({0.5, 0, 0, 0}, {0, 0.25, 0, 0}, {0, 0, 0.125, 0}, {0, 0, 0, 2}));

    // An integer matrix of determinant 1 has an integer inverse
    constexpr DMat4 matrix =
        DMat4::from_rows({1, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1});
    STATIC_REQUIRE(inverse(matrix)
                   == DMat4::from_rows({1, -1, 1, -1}, {0, 1, -1, 1}, {0, 0, 1, -1}, {0, 0, 0, 1}));

    // Every element takes part: the product with the inverse is the identity
    constexpr DMat4 dense =
        DMat4::from_rows({4, 1, 2, 3}, {2, 5, 1, 1}, {1, 2, 6, 2}, {3, 1, 1, 7});
    constexpr DMat4 identity = dense * inverse(dense);
    for (std::size_t row = 0; row < 4; ++row)
        for (std::size_t column = 0; column < 4; ++column)
            CHECK_THAT(identity(row, column), WithinAbs(row == column ? 1. : 0., 1e-12));
}

TEST_CASE("affine_inverse and inverse_transpose", "[math][matrix_functions]")
{
    using DMat3 = Mat3<double>;
    using DMat4 = Mat4<double>;

    // Scale by 2, then move by (3, 4, 5)
    constexpr DMat4 transform =
        DMat4::from_rows({2, 0, 0, 3}, {0, 2, 0, 4}, {0, 0, 2, 5}, {0, 0, 0, 1});
    STATIC_REQUIRE(
        affine_inverse(transform)
        == DMat4::from_rows({0.5, 0, 0, -1.5}, {0, 0.5, 0, -2}, {0, 0, 0.5, -2.5}, {0, 0, 0, 1}));
    STATIC_REQUIRE(affine_inverse(transform) == inverse(transform));

    // The 2D form, on 3x3 matrices
    constexpr DMat3 transform2d = DMat3::from_rows({0, -1, 7}, {1, 0, 8}, {0, 0, 1});
    STATIC_REQUIRE(affine_inverse(transform2d) == inverse(transform2d));

    constexpr DMat3 matrix = DMat3::from_rows({1, 2, 3}, {0, 1, 4}, {5, 6, 0});
    STATIC_REQUIRE(inverse_transpose(matrix) == transpose(inverse(matrix)));
}

TEST_CASE("outer_product and hadamard_product", "[math][matrix_functions]")
{

    STATIC_REQUIRE(outer_product(Vec3<std::int32_t>{1, 2, 3}, Vec2<std::int32_t>{4, 5})
                   == Matrix<std::int32_t, 3, 2>::from_rows({4, 5}, {8, 10}, {12, 15}));

    constexpr auto a = Matrix<std::int32_t, 2, 3>::from_rows({1, 2, 3}, {4, 5, 6});
    constexpr auto b = Matrix<std::int32_t, 2, 3>::from_rows({2, 2, 2}, {0, 1, -1});
    STATIC_REQUIRE(hadamard_product(a, b)
                   == Matrix<std::int32_t, 2, 3>::from_rows({2, 4, 6}, {0, 5, -6}));
}

TEST_CASE("row and column read and replace", "[math][matrix_functions]")
{

    constexpr auto matrix = Matrix<std::int32_t, 2, 3>::from_rows({1, 2, 3}, {4, 5, 6});
    STATIC_REQUIRE(row(matrix, 1) == Vec3<std::int32_t>{4, 5, 6});
    STATIC_REQUIRE(column(matrix, 2) == Vec2<std::int32_t>{3, 6});
    STATIC_REQUIRE(row(matrix, 0, Vec3<std::int32_t>{7, 8, 9})
                   == Matrix<std::int32_t, 2, 3>::from_rows({7, 8, 9}, {4, 5, 6}));
    STATIC_REQUIRE(column(matrix, 1, Vec2<std::int32_t>{0, 0})
                   == Matrix<std::int32_t, 2, 3>::from_rows({1, 0, 3}, {4, 0, 6}));
}

TEST_CASE("equal and not_equal compare matrices column by column", "[math][matrix_functions]")
{
    using Bools = Vec3<bool>;

    constexpr auto a = Matrix<float, 2, 3>::from_rows({1, 2, 3}, {4, 5, 6});
    constexpr auto b = Matrix<float, 2, 3>::from_rows({1, 2.5F, 3}, {4, 5, 7});
    STATIC_REQUIRE(equal(a, b) == Bools{true, false, false});
    STATIC_REQUIRE(not_equal(a, b) == Bools{false, true, true});

    // A tolerance for every column, or one per column
    STATIC_REQUIRE(equal(a, b, 0.5F) == Bools{true, true, false});
    STATIC_REQUIRE(equal(a, b, Vec3<float>{0, 0, 1}) == Bools{true, false, true});
    STATIC_REQUIRE(not_equal(a, b, 0.5F) == Bools{false, false, true});

    // A number of ULPs, likewise
    constexpr auto c = Matrix<float, 2, 3>::from_rows({1, 2, next_float(3.F, 2)}, {4, 5, 6});
    STATIC_REQUIRE(equal(a, c, 1) == Bools{true, true, false});
    STATIC_REQUIRE(equal(a, c, Vec3<std::int32_t>{0, 0, 2}) == Bools{true, true, true});
    STATIC_REQUIRE(not_equal(a, c, 1) == Bools{false, false, true});
}

TEST_CASE("adjugates and cross product matrices", "[math][matrix_functions]")
{
    // The adjugate times the matrix is the determinant times the identity
    constexpr auto m2 = Mat2<float>::from_rows({1, 2}, {3, 4});
    STATIC_REQUIRE(adjugate(m2) * m2 == Mat2<float>{determinant(m2)});
    constexpr auto m3 = Mat3<float>::from_rows({2, 0, 1}, {1, 3, 2}, {1, 1, 1});
    STATIC_REQUIRE(adjugate(m3) * m3 == Mat3<float>{determinant(m3)});
    constexpr auto m4 =
        Mat4<float>::from_rows({1, 0, 2, 0}, {0, 1, 0, 3}, {2, 0, 1, 0}, {0, 1, 0, 2});
    STATIC_REQUIRE(adjugate(m4) * m4 == Mat4<float>{determinant(m4)});

    // Defined for singular and integer matrices too
    constexpr auto singular = Mat3<std::int32_t>::from_rows({1, 2, 3}, {2, 4, 6}, {0, 1, 1});
    STATIC_REQUIRE(adjugate(singular) * singular == Mat3<std::int32_t>{});

    constexpr Vec3<float> a{1, 2, 3};
    constexpr Vec3<float> b{-2, 0.5F, 4};
    STATIC_REQUIRE(matrix_cross(a) * b == cross(a, b));
    STATIC_REQUIRE(matrix_cross<4>(a) * Vec4<float>{b, 1} == Vec4<float>{cross(a, b), 0});
}
} // namespace aest::math::tests
