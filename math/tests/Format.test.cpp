/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Format.test.cpp
 * @brief Unit tests for `aest.math:format`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace math = aest::math;
using math::Quatf;
using math::Vec2f;
using math::Vec3f;
using math::Vec4f;

TEST_CASE("vectors format their components", "[math][format]")
{
    CHECK(std::format("{}", Vec3f{1, 2.5F, -3}) == "(1, 2.5, -3)");
    CHECK(std::format("{:.2f}", Vec2f{1, 2}) == "(1.00, 2.00)");
    CHECK(std::format("{:>4}", math::Vec3<std::int32_t>{1, 22, 333}) == "(   1,   22,  333)");
    CHECK(std::format("{:x}", math::Vec2<std::uint8_t>{255, 16}) == "(ff, 10)");
    CHECK(std::format("{}", math::Vec2<bool>{true, false}) == "(true, false)");
    CHECK(std::format("{}", math::Vec1d{0.5}) == "(0.5)");
    CHECK(std::format("[{}]", Vec4f{}) == "[(0, 0, 0, 0)]");
}

TEST_CASE("kinds and swizzles format as vectors", "[math][format]")
{
    const Vec3f v{1, 2, 3};
    CHECK(std::format("{}", math::point(v)) == "(1, 2, 3)");
    CHECK(std::format("{}", math::direction(v) | math::scale(2, 2, 2)) == "(2, 4, 6)");
    CHECK(std::format("{:.1f}", math::normal(Vec2f{0, 1})) == "(0.0, 1.0)");
    CHECK(std::format("{}", math::swizzle<2, 0>(v)) == "(3, 1)");
    CHECK(std::format("{}", v.swizzle<2, 1, 0>()) == "(3, 2, 1)");
}

TEST_CASE("matrices format column by column", "[math][format]")
{
    CHECK(std::format("{}", math::Mat2f::identity()) == "((1, 0), (0, 1))");
    // GLM's mat2x3: 2 columns of 3
    CHECK(std::format("{}", math::Mat2x3f{Vec3f{1, 2, 3}, Vec3f{4, 5, 6}})
          == "((1, 2, 3), (4, 5, 6))");
    CHECK(std::format("{:.1f}", math::Mat2f::from_rows({1, 2}, {3, 4}))
          == "((1.0, 3.0), (2.0, 4.0))");
    STATIC_REQUIRE(std::formattable<math::Mat4d, char>);
}

TEST_CASE("quaternions format w first", "[math][format]")
{
    CHECK(std::format("{}", Quatf::identity()) == "(1, 0, 0, 0)");
    CHECK(std::format("{:.1f}", Quatf{4, 1, 2, 3}) == "(4.0, 1.0, 2.0, 3.0)");
    CHECK(std::format("{}", math::DualQuatf{Quatf::identity(), Vec3f{2, 0, 0}})
          == "((1, 0, 0, 0), (0, 1, 0, 0))");
}

TEST_CASE("formatting writes to any output and checks formattable", "[math][format]")
{
    std::string text;
    std::format_to(std::back_inserter(text), "v = {:+}", Vec2f{1, -1});
    CHECK(text == "v = (+1, -1)");
    STATIC_REQUIRE(std::formattable<Vec3f, char>);
    STATIC_REQUIRE(std::formattable<Quatf, char>);
    STATIC_REQUIRE(std::formattable<math::Point<float, 3>, char>);
}
