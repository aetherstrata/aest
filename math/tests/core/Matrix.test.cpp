/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Matrix.test.cpp
 * @brief Unit tests for `aest.math:matrix`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
TEST_CASE("matrix aliases name columns first, as GLM", "[math][matrix]")
{
    STATIC_REQUIRE(std::is_same_v<Mat2<float>, Matrix<float, 2, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat3<float>, Matrix<float, 3, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat4<float>, Matrix<float, 4, 4>>);
    STATIC_REQUIRE(std::is_same_v<Mat2x2<float>, Matrix<float, 2, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat2x3<float>, Matrix<float, 3, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat2x4<float>, Matrix<float, 4, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat3x2<float>, Matrix<float, 2, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat3x3<float>, Matrix<float, 3, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat3x4<float>, Matrix<float, 4, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat4x2<float>, Matrix<float, 2, 4>>);
    STATIC_REQUIRE(std::is_same_v<Mat4x3<float>, Matrix<float, 3, 4>>);
    STATIC_REQUIRE(std::is_same_v<Mat4x4<float>, Matrix<float, 4, 4>>);

    STATIC_REQUIRE(std::is_same_v<Mat2<double>, Matrix<double, 2, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat3<double>, Matrix<double, 3, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat4<double>, Matrix<double, 4, 4>>);
    STATIC_REQUIRE(std::is_same_v<Mat2x2<double>, Matrix<double, 2, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat2x3<double>, Matrix<double, 3, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat2x4<double>, Matrix<double, 4, 2>>);
    STATIC_REQUIRE(std::is_same_v<Mat3x2<double>, Matrix<double, 2, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat3x3<double>, Matrix<double, 3, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat3x4<double>, Matrix<double, 4, 3>>);
    STATIC_REQUIRE(std::is_same_v<Mat4x2<double>, Matrix<double, 2, 4>>);
    STATIC_REQUIRE(std::is_same_v<Mat4x3<double>, Matrix<double, 3, 4>>);
    STATIC_REQUIRE(std::is_same_v<Mat4x4<double>, Matrix<double, 4, 4>>);
}

TEST_CASE("matrices are column-major and tightly packed", "[math][matrix]")
{
    STATIC_REQUIRE(sizeof(Mat4<float>) == 16 * sizeof(float));
    STATIC_REQUIRE(sizeof(Mat2x3<float>) == 6 * sizeof(float));
    STATIC_REQUIRE(std::is_trivially_copyable_v<Mat4<float>>);
    STATIC_REQUIRE(std::is_standard_layout_v<Mat3<double>>);

    // m[c] is a column; m(r, c) reads in mathematical order
    constexpr Mat2x3 matrix{Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{4, 5, 6}};
    STATIC_REQUIRE(matrix[1] == Vec3<std::int32_t>{4, 5, 6});
    STATIC_REQUIRE(matrix[1][0] == 4);
    STATIC_REQUIRE(matrix(0, 1) == 4);
    STATIC_REQUIRE(matrix(2, 0) == 3);

    // elements() reads them column by column, as GPU APIs take them
    Mat2x3 written = matrix;
    const std::span<const std::int32_t, 6> elements{std::as_const(written).elements(), 6};
    CHECK(std::ranges::equal(elements, std::array{1, 2, 3, 4, 5, 6}));
    written.elements()[4] = 9;
    CHECK(written(1, 1) == 9);
    STATIC_REQUIRE(std::is_same_v<decltype(matrix.elements()), const std::int32_t*>);
}

TEST_CASE("matrix constructors follow GLSL", "[math][matrix]")
{
    STATIC_REQUIRE(Mat2<float>{} == Mat2<float>{0, 0, 0, 0});
    STATIC_REQUIRE(Mat3{1.F} == Mat3<float>{1, 0, 0, 0, 1, 0, 0, 0, 1});
    STATIC_REQUIRE(Mat3x2{2.F} == Mat3x2<float>{2, 0, 0, 2, 0, 0});

    // Scalars are listed column after column
    constexpr Mat2x3<float> scalars{1, 2, 3, 4, 5, 6};
    STATIC_REQUIRE(scalars[0] == Vec3{1.F, 2.F, 3.F});
    STATIC_REQUIRE(scalars[1] == Vec3{4.F, 5.F, 6.F});

    // Columns, as vectors or braces
    STATIC_REQUIRE(Mat2<float>{{1, 2}, {3, 4}} == Mat2<float>{1, 2, 3, 4});
    STATIC_REQUIRE(Mat3<float>{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}
                   == Mat3<float>{1, 2, 3, 4, 5, 6, 7, 8, 9});
    STATIC_REQUIRE(Mat4<float>{Vec4{1.F}, Vec4{2.F}, Vec4{3.F}, Vec4{4.F}}[3] == Vec4{4.F});

    // Rows, in the order matrices are written on paper
    STATIC_REQUIRE(Mat2<float>::from_rows({1, 2}, {3, 4}) == Mat2<float>{1, 3, 2, 4});
    STATIC_REQUIRE(Mat2x3<float>::from_rows({1, 4}, {2, 5}, {3, 6}) == scalars);
    STATIC_REQUIRE(Mat4<float>::from_rows({1, 0, 0, 5}, {0, 1, 0, 6}, {0, 0, 1, 7}, {0, 0, 0, 1})[3]
                   == Vec4{5.F, 6.F, 7.F, 1.F});
}

TEST_CASE("identity() is the identity matrix of each type", "[math][matrix]")
{

    STATIC_REQUIRE(Mat4<double>::identity() == Mat4{1.0});
    STATIC_REQUIRE(std::is_same_v<decltype(Mat4<double>::identity()), Mat4<double>>);
    STATIC_REQUIRE(Mat4<double>::identity() * Vec4{1.0, 2.0, 3.0, 4.0} == Vec4{1.0, 2.0, 3.0, 4.0});
    STATIC_REQUIRE(Mat3<std::int32_t>::identity()
                   == Mat3<std::int32_t>::from_rows({1, 0, 0}, {0, 1, 0}, {0, 0, 1}));

    // Non-square: 1 on the main diagonal, as GLSL's mat2x3(1)
    STATIC_REQUIRE(Mat2x3<float>::identity() == Mat2x3<float>::from_rows({1, 0}, {0, 1}, {0, 0}));
}

TEST_CASE("matrix conversions fill from the identity", "[math][matrix]")
{
    constexpr Mat3<float> matrix{1, 2, 3, 4, 5, 6, 7, 8, 9};
    STATIC_REQUIRE(Mat4<float>{matrix}
                   == Mat4<float>{1, 2, 3, 0, 4, 5, 6, 0, 7, 8, 9, 0, 0, 0, 0, 1});
    STATIC_REQUIRE(Mat2<float>{matrix} == Mat2<float>{1, 2, 4, 5});
    STATIC_REQUIRE(Mat2x3<float>{matrix} == Mat2x3<float>{1, 2, 3, 4, 5, 6});
    STATIC_REQUIRE(Mat3<std::int32_t>{Mat3{1.5}} == Mat3<std::int32_t>{1});
    STATIC_REQUIRE(!std::is_convertible_v<Mat3<float>, Mat4<float>>);
}

TEST_CASE("matrix arithmetic is element-wise", "[math][matrix]")
{
    constexpr Mat2<float> a{1, 2, 3, 4};
    constexpr Mat2<float> b{4, 3, 2, 1};
    STATIC_REQUIRE(a + b == Mat2<float>{5, 5, 5, 5});
    STATIC_REQUIRE(a - b == Mat2<float>{-3, -1, 1, 3});
    STATIC_REQUIRE(-a == Mat2<float>{-1, -2, -3, -4});
    STATIC_REQUIRE(+a == a);
    STATIC_REQUIRE(a + 1 == Mat2<float>{2, 3, 4, 5});
    STATIC_REQUIRE(a - 1 == Mat2<float>{0, 1, 2, 3});
    STATIC_REQUIRE(a * 2 == Mat2<float>{2, 4, 6, 8});
    STATIC_REQUIRE(a / 2 == Mat2<float>{0.5F, 1, 1.5F, 2});
    STATIC_REQUIRE(1 + a == Mat2<float>{2, 3, 4, 5});
    STATIC_REQUIRE(5 - a == Mat2<float>{4, 3, 2, 1});
    STATIC_REQUIRE(2 * a == Mat2<float>{2, 4, 6, 8});
    STATIC_REQUIRE(12 / a == Mat2<float>{12, 6, 4, 3});

    Mat2<float> matrix = a;
    matrix += b;
    CHECK(matrix == Mat2<float>{5, 5, 5, 5});
    matrix -= a;
    CHECK(matrix == b);
    matrix += 1;
    CHECK(matrix == Mat2<float>{5, 4, 3, 2});
    matrix -= 2;
    CHECK(matrix == Mat2<float>{3, 2, 1, 0});
    matrix *= 2;
    CHECK(matrix == Mat2<float>{6, 4, 2, 0});
    matrix /= 2;
    CHECK(matrix == Mat2<float>{3, 2, 1, 0});
}

TEST_CASE("matrix products use column vectors", "[math][matrix]")
{
    // Translation by (5, 6, 7) in homogeneous coordinates
    constexpr Mat4 translation =
        Mat4<float>::from_rows({1, 0, 0, 5}, {0, 1, 0, 6}, {0, 0, 1, 7}, {0, 0, 0, 1});
    STATIC_REQUIRE(translation * Vec4{1.F, 2.F, 3.F, 1.F} == Vec4{6.F, 8.F, 10.F, 1.F});
    STATIC_REQUIRE(translation * Vec4{1.F, 2.F, 3.F, 0.F} == Vec4{1.F, 2.F, 3.F, 0.F});

    constexpr Mat2x3 wide = Mat2x3<std::int32_t>::from_rows({1, 4}, {2, 5}, {3, 6});
    STATIC_REQUIRE(wide * Vec2<std::int32_t>{1, 1} == Vec3<std::int32_t>{5, 7, 9});

    // A row vector times a matrix is the transpose applied
    STATIC_REQUIRE(Vec3<std::int32_t>{1, 1, 1} * wide == Vec2<std::int32_t>{6, 15});

    constexpr auto lhs = Matrix<std::int32_t, 2, 3>::from_rows({1, 2, 3}, {4, 5, 6});
    constexpr auto rhs = Matrix<std::int32_t, 3, 2>::from_rows({7, 8}, {9, 10}, {11, 12});
    STATIC_REQUIRE(lhs * rhs == Mat2<std::int32_t>::from_rows({58, 64}, {139, 154}));

    // The product applies the right-hand matrix first
    constexpr Mat2 swap  = Mat2<std::int32_t>::from_rows({0, 1}, {1, 0});
    constexpr Mat2 twice = Mat2<std::int32_t>{2};
    constexpr Vec2 point{1, 3};
    STATIC_REQUIRE((swap * twice) * point == swap * (twice * point));

    Mat2 matrix = swap;
    matrix *= twice;
    CHECK(matrix == swap * twice);
}

TEST_CASE("matrices copy their elements from spans, column-major", "[math][matrix]")
{
    constexpr std::array<float, 6> elements{1, 2, 3, 4, 5, 6};
    constexpr Mat2x3<float> wide{elements};
    STATIC_REQUIRE(wide == Mat2x3<float>{1, 2, 3, 4, 5, 6});
    STATIC_REQUIRE(wide(2, 0) == 3);
    STATIC_REQUIRE(wide[1] == Vec3{4.F, 5.F, 6.F});

    // The bytes of a matrix read back as the same matrix
    const Mat4<float> matrix{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    const auto stored = std::bit_cast<std::array<float, 16>>(matrix);
    CHECK(Mat4<float>{stored} == matrix);

    STATIC_REQUIRE(!std::is_constructible_v<Mat3<float>, std::array<float, 8>>);
    STATIC_REQUIRE(!std::is_constructible_v<Mat3<float>, std::span<const float>>);
}

TEST_CASE("matrices are contiguous ranges of their columns", "[math][matrix]")
{
    STATIC_REQUIRE(std::ranges::contiguous_range<Mat3<float>>);
    STATIC_REQUIRE(std::ranges::contiguous_range<const Mat2x3<float>>);
    STATIC_REQUIRE(std::same_as<std::ranges::range_value_t<Mat2x3<float>>, Vec3<float>>);
    STATIC_REQUIRE(std::ranges::size(Mat2x3<float>{}) == 2);

    constexpr auto trace_by_columns = [](const Mat3<float>& m)
    {
        float sum          = 0;
        std::size_t column = 0;
        for (const Vec3<float>& c : m)
            sum += c[column++];
        return sum;
    };
    STATIC_REQUIRE(trace_by_columns(Mat3(2.F)) == 6);

    Mat2 m(1.F);
    for (Vec2<float>& column : m)
        column *= 3;
    CHECK(m == Mat2(3.F));
    CHECK(std::span<const Vec2<float>, 2>{m.begin(), 2}[1] == Vec2{0.F, 3.F});
}

TEST_CASE("map applies a function to each matrix element", "[math][matrix]")
{
    constexpr auto twice = [](const float element)
    {
        return element * 2;
    };
    constexpr Mat2x3<float> m{1, 2, 3, 4, 5, 6};
    STATIC_REQUIRE(map(m, twice) == Mat2x3<float>{2, 4, 6, 8, 10, 12});
    STATIC_REQUIRE(m.map(twice) == Mat2x3<float>{2, 4, 6, 8, 10, 12});

    // The element type of the result is what the function returns
    constexpr auto positive = [](const float element)
    {
        return element > 0;
    };
    STATIC_REQUIRE(std::is_same_v<decltype(m.map(positive)), Matrix<bool, 3, 2>>);
    STATIC_REQUIRE(Mat2<float>{-1, 1, 0, 2}.map(positive)
                   == Matrix<bool, 2, 2>{false, true, false, true});

    // A mutable function object keeps its state across the elements, column-major
    std::int32_t calls = 0;
    const auto counted = Mat2<std::int32_t>{}.map([&calls](std::int32_t)
    {
        return ++calls;
    });
    CHECK(counted == Mat2<std::int32_t>{1, 2, 3, 4});

    STATIC_REQUIRE(noexcept(m.map([](float element) noexcept
    {
        return element;
    })));
    STATIC_REQUIRE_FALSE(noexcept(m.map([](float element)
    {
        return element;
    })));
}
} // namespace aest::math::tests
