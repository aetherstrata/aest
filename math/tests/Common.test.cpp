/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Common.test.cpp
 * @brief Unit tests for `aest.math:common`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace math = aest::math;
using math::Vec2;
using math::Vec3;
using math::Vec4;

namespace
{
/**
 * @brief Whether math::floor() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasFloor = requires(const G& x) { math::floor(x); };

/**
 * @brief Whether math::abs() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasAbs = requires(const G& x) { math::abs(x); };

/**
 * @brief Whether math::min() accepts arguments of types @p G and @p Y.
 * @tparam G The first argument type
 * @tparam Y The second argument type
 */
template <typename G, typename Y>
concept HasMin = requires(const G& x, const Y& y) { math::min(x, y); };

constexpr float NAN_F      = std::numeric_limits<float>::quiet_NaN(); ///< A NaN.
constexpr float INFINITY_F = std::numeric_limits<float>::infinity();  ///< Positive infinity.
} // namespace

TEST_CASE("the functions std has take vectors only", "[math][common]")
{
    // std::floor, std::abs and std::min serve scalars
    STATIC_REQUIRE(!HasFloor<float>);
    STATIC_REQUIRE(!HasAbs<std::int32_t>);
    STATIC_REQUIRE(!HasMin<float, float>);
    STATIC_REQUIRE(HasFloor<Vec3<double>>);
    STATIC_REQUIRE(HasFloor<math::Swizzle<Vec3<double>, 0, 1>>);
    STATIC_REQUIRE(HasAbs<Vec3<std::uint32_t>>);
    STATIC_REQUIRE(!HasAbs<bool>);
    STATIC_REQUIRE(!HasAbs<math::Mat2<float>>);

    // A vector result is always a Vector, also for a view
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::floor(std::declval<math::Swizzle<Vec3<double>, 0, 1>>())),
                       math::Vec2<double>>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::isnan(Vec2<float>{})), Vec2<bool>>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::sign(1.F)), float>);
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::float_bits_to_int(Vec4<float>{})), Vec4<std::int32_t>>);

    // A scalar applies to every component of a vector, not the other way around
    STATIC_REQUIRE(HasMin<Vec3<float>, std::int32_t>);
    STATIC_REQUIRE(!HasMin<Vec3<float>, bool>);
    STATIC_REQUIRE(!HasMin<float, double>);
    STATIC_REQUIRE(HasFloor<Vec3<float>>);
    STATIC_REQUIRE(!HasFloor<std::int32_t>);
    STATIC_REQUIRE(!HasFloor<Vec3<std::int32_t>>);
    STATIC_REQUIRE(HasAbs<Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasAbs<Vec3<bool>>);
    STATIC_REQUIRE(HasMin<Vec3<float>, float>);
    STATIC_REQUIRE(!HasMin<float, Vec3<float>>);
    STATIC_REQUIRE(!HasMin<Vec3<float>, Vec2<float>>);
}

TEST_CASE("abs and sign work on every arithmetic type", "[math][common]")
{
    STATIC_REQUIRE(math::abs(Vec3<float>{-1, 0, 2}) == Vec3<float>{1, 0, 2});
    STATIC_REQUIRE(math::abs(Vec3<std::int32_t>{-3, 4, -5}) == Vec3<std::int32_t>{3, 4, 5});
    STATIC_REQUIRE(math::abs(Vec2<std::uint32_t>{3, 4}) == Vec2<std::uint32_t>{3, 4});
    STATIC_REQUIRE(math::abs(Vec2<std::int8_t>{-7, 7}) == Vec2<std::int8_t>{7, 7});
    STATIC_REQUIRE(std::is_same_v<decltype(math::abs(Vec2<std::int8_t>{})), Vec2<std::int8_t>>);

    STATIC_REQUIRE(math::sign(Vec3<float>{-4, 0, 9}) == Vec3<float>{-1, 0, 1});
    STATIC_REQUIRE(math::sign(-3.0) == -1.0);
    STATIC_REQUIRE(math::sign(Vec3<std::int32_t>{-8, 0, 2}) == Vec3<std::int32_t>{-1, 0, 1});
    STATIC_REQUIRE(math::sign(Vec2<std::uint32_t>{0, 5}) == Vec2<std::uint32_t>{0, 1});
    STATIC_REQUIRE(math::sign(NAN_F) == 0);

    // Found by argument-dependent lookup on vectors
    STATIC_REQUIRE(abs(Vec2<float>{-1, 1}) == Vec2<float>{1, 1});
}

TEST_CASE("rounding functions round as GLSL does", "[math][common]")
{
    const Vec4<float> values{-1.5F, -0.25F, 0.5F, 2.5F};
    CHECK(floor(values) == Vec4<float>{-2, -1, 0, 2});
    CHECK(ceil(values) == Vec4<float>{-1, -0.F, 1, 3});
    CHECK(trunc(values) == Vec4<float>{-1, -0.F, 0, 2});
    CHECK(round(values) == Vec4<float>{-2, -0.F, 1, 3});
    CHECK(round_even(values) == Vec4<float>{-2, -0.F, 0, 2});
    CHECK(math::round_even(3.5) == 4.0);
    CHECK(math::round_even(-4.5F) == -4.F);
    CHECK(math::round_even(1.75F) == 2.F);
    CHECK(fract(values) == Vec4<float>{0.5F, 0.75F, 0.5F, 0.5F});

    // mod takes the sign of the divisor, unlike std::fmod
    CHECK(math::mod(-1.F, 3.F) == 2.F);
    CHECK(mod(Vec2<float>{5, -5}, 3.F) == Vec2<float>{2, 1});
    CHECK(mod(Vec2<float>{5, 5}, Vec2<float>{3, -3}) == Vec2<float>{2, -1});

    Vec2<float> whole;
    CHECK(modf(Vec2<float>{2.5F, -1.25F}, whole) == Vec2<float>{0.5F, -0.25F});
    CHECK(whole == Vec2<float>{2, -1});
}

TEST_CASE("min, max and clamp take a vector or a scalar bound", "[math][common]")
{
    STATIC_REQUIRE(math::max(Vec3<float>{1, 5, 3}, Vec3<float>{4, 2, 6}) == Vec3<float>{4, 5, 6});
    STATIC_REQUIRE(math::min(Vec3<float>{1, 5, 3}, 2) == Vec3<float>{1, 2, 2});
    STATIC_REQUIRE(math::max(Vec3<std::int32_t>{-1, 5, 0}, 0) == Vec3<std::int32_t>{0, 5, 0});
    STATIC_REQUIRE(math::clamp(Vec3<float>{-1, 0.5F, 2}, 0, 1) == Vec3<float>{0, 0.5F, 1});
    STATIC_REQUIRE(math::clamp(Vec3<float>{-1, 0.5F, 2}, Vec3<float>{0, 0.75F, 0}, 1.F)
                   == Vec3<float>{0, 0.75F, 1});
    STATIC_REQUIRE(math::clamp(Vec2<std::uint32_t>{1, 9}, 2U, 8U) == Vec2<std::uint32_t>{2, 8});

    // Views mix with vectors
    Vec4<float> vector{-2, 3, 0.5F, 9};
    CHECK(clamp(vector.swizzle<1, 0>(), 0, 1) == Vec2<float>{1, 0});
    CHECK(math::max(vector.swizzle<0, 3>(), Vec2<float>{3, 2}) == Vec2<float>{3, 9});
}

TEST_CASE("lerp, mix, step and smoothstep interpolate", "[math][common]")
{
    STATIC_REQUIRE(math::lerp(Vec2<float>{0, 10}, Vec2<float>{10, 20}, 0.5F) == Vec2<float>{5, 15});
    STATIC_REQUIRE(math::lerp(Vec2<float>{0, 10}, Vec2<float>{10, 20}, Vec2<float>{0, 1})
                   == Vec2<float>{0, 20});
    // As std::lerp: exact at 0 and 1, and past the ends it extrapolates
    STATIC_REQUIRE(math::lerp(Vec2<float>{0.1F, -3}, Vec2<float>{0.7F, 5}, 1.F)
                   == Vec2<float>{0.7F, 5});
    STATIC_REQUIRE(math::lerp(Vec2<float>{0.1F, -3}, Vec2<float>{0.7F, 5}, 0.F)
                   == Vec2<float>{0.1F, -3});
    STATIC_REQUIRE(math::lerp(Vec2<float>{0, 10}, Vec2<float>{10, 20}, 2.F) == Vec2<float>{20, 30});

    // A bool selector picks components, for any element type
    STATIC_REQUIRE(math::mix(Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{7, 8, 9},
                             Vec3<bool>{true, false, true})
                   == Vec3<std::int32_t>{7, 2, 9});
    STATIC_REQUIRE(math::mix(1.F, 2.F, true) == 2.F);

    STATIC_REQUIRE(math::step(0.5F, 0.25F) == 0.F);
    STATIC_REQUIRE(math::step(0.5F, Vec3<float>{0.25F, 0.5F, 1}) == Vec3<float>{0, 1, 1});
    STATIC_REQUIRE(math::step(Vec2<float>{1, 2}, Vec2<float>{1.5F, 1.5F}) == Vec2<float>{1, 0});

    STATIC_REQUIRE(math::smoothstep(0.F, 1.F, 0.5F) == 0.5F);
    STATIC_REQUIRE(math::smoothstep(0.F, 1.F, Vec3<float>{-1, 0.25F, 2})
                   == Vec3<float>{0, 0.25F * 0.25F * 2.5F, 1});
    STATIC_REQUIRE(math::smoothstep(Vec2<float>{0, 10}, Vec2<float>{2, 20}, Vec2<float>{1, 15})
                   == Vec2<float>{0.5F, 0.5F});
    STATIC_REQUIRE(math::smoothstep(1.0, 0.0, 0.0) == 1.0);
}

TEST_CASE("isnan and isinf classify per component", "[math][common]")
{
    STATIC_REQUIRE(math::isinf(Vec2<float>{-INFINITY_F, std::numeric_limits<float>::max()})
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(math::isnan(Vec3<float>{NAN_F, 0, INFINITY_F})
                   == Vec3<bool>{true, false, false});
    STATIC_REQUIRE(math::isinf(Vec3<float>{NAN_F, 0, INFINITY_F})
                   == Vec3<bool>{false, false, true});
    STATIC_REQUIRE(std::is_same_v<decltype(math::isnan(Vec3<double>{})), Vec3<bool>>);
}

TEST_CASE("bit casts round-trip the IEEE 754 encoding", "[math][common]")
{
    STATIC_REQUIRE(math::float_bits_to_uint(1.F) == 0x3F800000U);
    STATIC_REQUIRE(math::float_bits_to_int(-2.F) == static_cast<std::int32_t>(0xC0000000U));
    STATIC_REQUIRE(math::uint_bits_to_float(0x3F800000U) == 1.F);
    STATIC_REQUIRE(math::int_bits_to_float(std::int32_t{0x40000000}) == 2.F);
    STATIC_REQUIRE(math::int_bits_to_float(math::float_bits_to_int(Vec3<float>{0.5F, -3, 7}))
                   == Vec3<float>{0.5F, -3, 7});
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::float_bits_to_uint(Vec2<float>{})), Vec2<std::uint32_t>>);
}

TEST_CASE("fma, frexp and ldexp decompose floating-point values", "[math][common]")
{
    CHECK(fma(Vec2<float>{1, 2}, Vec2<float>{3, 4}, Vec2<float>{5, 6}) == Vec2<float>{8, 14});

    Vec3<std::int32_t> exponent;
    const Vec3<float> significand = frexp(Vec3<float>{8, 0.75F, -3}, exponent);
    CHECK(significand == Vec3<float>{0.5F, 0.75F, -0.75F});
    CHECK(exponent == Vec3<std::int32_t>{4, 0, 2});
    CHECK(ldexp(significand, exponent) == Vec3<float>{8, 0.75F, -3});
}
