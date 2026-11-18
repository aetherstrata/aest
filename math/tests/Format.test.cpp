/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Format.test.cpp
 * @brief Unit tests for `aest.math:format`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
TEST_CASE("vectors format their components", "[math][format]")
{
    CHECK(std::format("{}", Vec3<float>{1, 2.5F, -3}) == "(1, 2.5, -3)");
    CHECK(std::format("{:.2f}", Vec2<float>{1, 2}) == "(1.00, 2.00)");
    CHECK(std::format("{:>4}", Vec3<std::int32_t>{1, 22, 333}) == "(   1,   22,  333)");
    CHECK(std::format("{:x}", Vec2<std::uint8_t>{255, 16}) == "(ff, 10)");
    CHECK(std::format("{}", Vec2<bool>{true, false}) == "(true, false)");
    CHECK(std::format("{}", Vector<double, 1>{0.5}) == "(0.5)");
    CHECK(std::format("[{}]", Vec4<float>{}) == "[(0, 0, 0, 0)]");
}

TEST_CASE("kinds and swizzles format as vectors", "[math][format]")
{
    const Vec3<float> v{1, 2, 3};
    CHECK(std::format("{}", point(v)) == "(1, 2, 3)");
    CHECK(std::format("{}", direction(v) | scale(2, 2, 2)) == "(2, 4, 6)");
    CHECK(std::format("{:.1f}", normal(Vec2<float>{0, 1})) == "(0.0, 1.0)");
    CHECK(std::format("{}", swizzle<2, 0>(v)) == "(3, 1)");
    CHECK(std::format("{}", v.swizzle<2, 1, 0>()) == "(3, 2, 1)");
}

TEST_CASE("matrices format column by column", "[math][format]")
{
    CHECK(std::format("{}", Mat2<float>::identity()) == "((1, 0), (0, 1))");
    // GLM's mat2x3: 2 columns of 3
    CHECK(std::format("{}", Mat2x3<float>{Vec3<float>{1, 2, 3}, Vec3<float>{4, 5, 6}})
          == "((1, 2, 3), (4, 5, 6))");
    CHECK(std::format("{:.1f}", Mat2<float>::from_rows({1, 2}, {3, 4}))
          == "((1.0, 3.0), (2.0, 4.0))");
    STATIC_REQUIRE(std::formattable<Mat4<double>, char>);
}

TEST_CASE("quaternions format w first", "[math][format]")
{
    CHECK(std::format("{}", Quat<float>::identity()) == "(1, 0, 0, 0)");
    CHECK(std::format("{:.1f}", Quat<float>{4, 1, 2, 3}) == "(4.0, 1.0, 2.0, 3.0)");
    CHECK(std::format("{}", DualQuat<float>{Quat<float>::identity(), Vec3<float>{2, 0, 0}})
          == "((1, 0, 0, 0), (0, 1, 0, 0))");
}

TEST_CASE("formatting writes to any output and checks formattable", "[math][format]")
{
    std::string text;
    std::format_to(std::back_inserter(text), "v = {:+}", Vec2<float>{1, -1});
    CHECK(text == "v = (+1, -1)");
    STATIC_REQUIRE(std::formattable<Vec3<float>, char>);
    STATIC_REQUIRE(std::formattable<Quat<float>, char>);
    STATIC_REQUIRE(std::formattable<Point<float, 3>, char>);
}
} // namespace aest::math::tests
