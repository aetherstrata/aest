/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Shape.test.cpp
 * @brief Unit tests for the shape concepts of `aest.math:shape`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
TEST_CASE("matrices are matrix-like and vectors are not", "[math][shape]")
{
    STATIC_REQUIRE(MatrixLike<Mat3<float>>);
    STATIC_REQUIRE(MatrixLike<const Matrix<std::int32_t, 2, 4>&>);
    STATIC_REQUIRE(!MatrixLike<Vec3<float>>);
    STATIC_REQUIRE(!MatrixLike<float>);
    STATIC_REQUIRE(!VectorLike<Mat3<float>>);
}

TEST_CASE("SameSize compares rank and extents, SameShape the element type too", "[math][shape]")
{
    Vec3 vector{1.F, 2.F, 3.F};
    STATIC_REQUIRE(SameSize<float, bool>);
    STATIC_REQUIRE(SameSize<Vec3<float>, Vec3<bool>>);
    STATIC_REQUIRE(SameSize<decltype(vector.zyx()), Vec3<std::int32_t>>);
    STATIC_REQUIRE(SameSize<Mat2x3<float>, Matrix<bool, 3, 2>>);
    STATIC_REQUIRE(!SameSize<Vec3<float>, Vec4<float>>);
    STATIC_REQUIRE(!SameSize<Matrix<float, 2, 3>, Matrix<float, 3, 2>>);
    STATIC_REQUIRE(!SameSize<Vec2<float>, Mat2<float>>);
    STATIC_REQUIRE(!SameSize<float, Vector<float, 1>>);

    STATIC_REQUIRE(SameShape<Vec3<float>, decltype(vector.zyx())>);
    STATIC_REQUIRE(SameShape<Mat3<float>, const Mat3<float>&>);
    STATIC_REQUIRE(!SameShape<Vec3<float>, Vec3<double>>);
    STATIC_REQUIRE(!SameShape<Mat3<float>, Mat3<double>>);
    STATIC_REQUIRE(!SameShape<float, float>);
}

TEST_CASE("VectorOfSize accepts vector-like types of the listed sizes", "[math][shape]")
{
    Vec4 vector{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(VectorOfSize<Vec3<float>, 3>);
    STATIC_REQUIRE(VectorOfSize<Vec2<std::int32_t>, 2, 3>);
    STATIC_REQUIRE(VectorOfSize<decltype(vector.xyz()), 3>);
    STATIC_REQUIRE(VectorOfSize<Point<float, 3>, 2, 3>);
    STATIC_REQUIRE(!VectorOfSize<Vec4<float>, 2, 3>);
    STATIC_REQUIRE(!VectorOfSize<Mat3<float>, 3>);
    STATIC_REQUIRE(!VectorOfSize<float, 1>);
}

TEST_CASE("PlainValue accepts scalars and vectors, not views", "[math][shape]")
{
    Vec4 vector{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(PlainValue<float>);
    STATIC_REQUIRE(PlainValue<std::int32_t>);
    STATIC_REQUIRE(PlainValue<Vec3<double>>);
    STATIC_REQUIRE(PlainValue<Vec2<std::uint8_t>>);
    STATIC_REQUIRE(!PlainValue<decltype(vector.xz())>);
    STATIC_REQUIRE(!PlainValue<bool>);
    STATIC_REQUIRE(!PlainValue<Vec2<bool>>);
    STATIC_REQUIRE(!PlainValue<Mat3<float>>);
    STATIC_REQUIRE(!PlainValue<const float>);

    STATIC_REQUIRE(PlainFloat<double>);
    STATIC_REQUIRE(PlainFloat<Vec3<float>>);
    STATIC_REQUIRE(!PlainFloat<std::int32_t>);
    STATIC_REQUIRE(!PlainFloat<Vec3<std::int32_t>>);
    STATIC_REQUIRE(!PlainFloat<decltype(vector.xz())>);
}
} // namespace aest::math::tests
