/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Common.test.cpp
 * @brief Unit tests for `aest.math:common`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
namespace
{
/**
 * @brief Whether floor() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasFloor = requires(const G& x) { floor(x); };

/**
 * @brief Whether abs() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasAbs = requires(const G& x) { abs(x); };

/**
 * @brief Whether min() accepts arguments of types @p G and @p Y.
 * @tparam G The first argument type
 * @tparam Y The second argument type
 */
template <typename G, typename Y>
concept HasMin = requires(const G& x, const Y& y) { min(x, y); };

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
    STATIC_REQUIRE(HasFloor<Swizzle<Vec3<double>, 0, 1>>);
    STATIC_REQUIRE(HasAbs<Vec3<std::uint32_t>>);
    STATIC_REQUIRE(!HasAbs<bool>);
    STATIC_REQUIRE(!HasAbs<Mat2<float>>);

    // A vector result is always a Vector, also for a view
    STATIC_REQUIRE(
        std::is_same_v<decltype(floor(std::declval<Swizzle<Vec3<double>, 0, 1>>())), Vec2<double>>);
    STATIC_REQUIRE(std::is_same_v<decltype(isnan(Vec2<float>{})), Vec2<bool>>);
    STATIC_REQUIRE(std::is_same_v<decltype(sign(1.F)), float>);
    STATIC_REQUIRE(std::is_same_v<decltype(float_bits_to_int(Vec4<float>{})), Vec4<std::int32_t>>);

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
    STATIC_REQUIRE(abs(Vec3{-1.F, 0.F, 2.F}) == Vec3{1.F, 0.F, 2.F});
    STATIC_REQUIRE(abs(Vec3<std::int32_t>{-3, 4, -5}) == Vec3<std::int32_t>{3, 4, 5});
    STATIC_REQUIRE(abs(Vec2<std::uint32_t>{3, 4}) == Vec2<std::uint32_t>{3, 4});
    STATIC_REQUIRE(abs(Vec2<std::int8_t>{-7, 7}) == Vec2<std::int8_t>{7, 7});
    STATIC_REQUIRE(std::is_same_v<decltype(abs(Vec2<std::int8_t>{})), Vec2<std::int8_t>>);

    STATIC_REQUIRE(sign(Vec3{-4.F, 0.F, 9.F}) == Vec3{-1.F, 0.F, 1.F});
    STATIC_REQUIRE(sign(-3.0) == -1.0);
    STATIC_REQUIRE(sign(Vec3<std::int32_t>{-8, 0, 2}) == Vec3<std::int32_t>{-1, 0, 1});
    STATIC_REQUIRE(sign(Vec2<std::uint32_t>{0, 5}) == Vec2<std::uint32_t>{0, 1});
    STATIC_REQUIRE(sign(NAN_F) == 0);

    // Found by argument-dependent lookup on vectors
    STATIC_REQUIRE(abs(Vec2{-1.F, 1.F}) == Vec2{1.F, 1.F});
}

TEST_CASE("rounding functions round as GLSL does", "[math][common]")
{
    const Vec4 values{-1.5F, -0.25F, 0.5F, 2.5F};
    CHECK(floor(values) == Vec4{-2.F, -1.F, 0.F, 2.F});
    CHECK(ceil(values) == Vec4{-1.F, -0.F, 1.F, 3.F});
    CHECK(trunc(values) == Vec4{-1.F, -0.F, 0.F, 2.F});
    CHECK(round(values) == Vec4{-2.F, -0.F, 1.F, 3.F});
    CHECK(round_even(values) == Vec4{-2.F, -0.F, 0.F, 2.F});
    CHECK(round_even(3.5) == 4.0);
    CHECK(round_even(-4.5F) == -4.F);
    CHECK(round_even(1.75F) == 2.F);
    CHECK(fract(values) == Vec4{0.5F, 0.75F, 0.5F, 0.5F});

    // mod takes the sign of the divisor, unlike std::fmod
    CHECK(mod(-1.F, 3.F) == 2.F);
    CHECK(mod(Vec2{5.F, -5.F}, 3.F) == Vec2{2.F, 1.F});
    CHECK(mod(Vec2{5.F, 5.F}, Vec2{3.F, -3.F}) == Vec2{2.F, -1.F});

    Vec2<float> whole;
    CHECK(modf(Vec2{2.5F, -1.25F}, whole) == Vec2{0.5F, -0.25F});
    CHECK(whole == Vec2{2.F, -1.F});
}

TEST_CASE("min, max and clamp take a vector or a scalar bound", "[math][common]")
{
    STATIC_REQUIRE(max(Vec3{1.F, 5.F, 3.F}, Vec3{4.F, 2.F, 6.F}) == Vec3{4.F, 5.F, 6.F});
    STATIC_REQUIRE(min(Vec3{1.F, 5.F, 3.F}, 2) == Vec3{1.F, 2.F, 2.F});
    STATIC_REQUIRE(max(Vec3<std::int32_t>{-1, 5, 0}, 0) == Vec3<std::int32_t>{0, 5, 0});
    STATIC_REQUIRE(clamp(Vec3{-1.F, 0.5F, 2.F}, 0, 1) == Vec3{0.F, 0.5F, 1.F});
    STATIC_REQUIRE(clamp(Vec3{-1.F, 0.5F, 2.F}, Vec3{0.F, 0.75F, 0.F}, 1.F)
                   == Vec3{0.F, 0.75F, 1.F});
    STATIC_REQUIRE(clamp(Vec2<std::uint32_t>{1, 9}, 2U, 8U) == Vec2<std::uint32_t>{2, 8});

    // Views mix with vectors
    Vec4 vector{-2.F, 3.F, 0.5F, 9.F};
    CHECK(clamp(vector.yx(), 0, 1) == Vec2{1.F, 0.F});
    CHECK(max(vector.xw(), Vec2{3.F, 2.F}) == Vec2{3.F, 9.F});
}

TEST_CASE("lerp, mix, step and smoothstep interpolate", "[math][common]")
{
    STATIC_REQUIRE(lerp(Vec2{0.F, 10.F}, Vec2{10.F, 20.F}, 0.5F) == Vec2{5.F, 15.F});
    STATIC_REQUIRE(lerp(Vec2{0.F, 10.F}, Vec2{10.F, 20.F}, Vec2{0.F, 1.F}) == Vec2{0.F, 20.F});
    // As std::lerp: exact at 0 and 1, and past the ends it extrapolates
    STATIC_REQUIRE(lerp(Vec2{0.1F, -3.F}, Vec2{0.7F, 5.F}, 1.F) == Vec2{0.7F, 5.F});
    STATIC_REQUIRE(lerp(Vec2{0.1F, -3.F}, Vec2{0.7F, 5.F}, 0.F) == Vec2{0.1F, -3.F});
    STATIC_REQUIRE(lerp(Vec2{0.F, 10.F}, Vec2{10.F, 20.F}, 2.F) == Vec2{20.F, 30.F});

    // A bool selector picks components, for any element type
    STATIC_REQUIRE(
        mix(Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{7, 8, 9}, Vec3<bool>{true, false, true})
        == Vec3<std::int32_t>{7, 2, 9});
    STATIC_REQUIRE(mix(1.F, 2.F, true) == 2.F);

    STATIC_REQUIRE(step(0.5F, 0.25F) == 0.F);
    STATIC_REQUIRE(step(0.5F, Vec3{0.25F, 0.5F, 1.F}) == Vec3{0.F, 1.F, 1.F});
    STATIC_REQUIRE(step(Vec2{1.F, 2.F}, Vec2{1.5F, 1.5F}) == Vec2{1.F, 0.F});

    STATIC_REQUIRE(smoothstep(0.F, 1.F, 0.5F) == 0.5F);
    STATIC_REQUIRE(smoothstep(0.F, 1.F, Vec3{-1.F, 0.25F, 2.F})
                   == Vec3{0.F, 0.25F * 0.25F * 2.5F, 1.F});
    STATIC_REQUIRE(smoothstep(Vec2{0.F, 10.F}, Vec2{2.F, 20.F}, Vec2{1.F, 15.F})
                   == Vec2{0.5F, 0.5F});
    STATIC_REQUIRE(smoothstep(1.0, 0.0, 0.0) == 1.0);
}

TEST_CASE("isnan and isinf classify per component", "[math][common]")
{
    STATIC_REQUIRE(isinf(Vec2{-INFINITY_F, std::numeric_limits<float>::max()})
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(isnan(Vec3{NAN_F, 0.F, INFINITY_F}) == Vec3<bool>{true, false, false});
    STATIC_REQUIRE(isinf(Vec3{NAN_F, 0.F, INFINITY_F}) == Vec3<bool>{false, false, true});
    STATIC_REQUIRE(std::is_same_v<decltype(isnan(Vec3<double>{})), Vec3<bool>>);
}

TEST_CASE("bit casts round-trip the IEEE 754 encoding", "[math][common]")
{
    STATIC_REQUIRE(float_bits_to_uint(1.F) == 0x3F800000U);
    STATIC_REQUIRE(float_bits_to_int(-2.F) == static_cast<std::int32_t>(0xC0000000U));
    STATIC_REQUIRE(uint_bits_to_float(0x3F800000U) == 1.F);
    STATIC_REQUIRE(int_bits_to_float(std::int32_t{0x40000000}) == 2.F);
    STATIC_REQUIRE(int_bits_to_float(float_bits_to_int(Vec3{0.5F, -3.F, 7.F}))
                   == Vec3{0.5F, -3.F, 7.F});
    STATIC_REQUIRE(
        std::is_same_v<decltype(float_bits_to_uint(Vec2<float>{})), Vec2<std::uint32_t>>);
}

TEST_CASE("fma, frexp and ldexp decompose floating-point values", "[math][common]")
{
    CHECK(fma(Vec2{1.F, 2.F}, Vec2{3.F, 4.F}, Vec2{5.F, 6.F}) == Vec2{8.F, 14.F});

    Vec3<std::int32_t> exponent;
    const Vec3 significand = frexp(Vec3{8.F, 0.75F, -3.F}, exponent);
    CHECK(significand == Vec3{0.5F, 0.75F, -0.75F});
    CHECK(exponent == Vec3<std::int32_t>{4, 0, 2});
    CHECK(ldexp(significand, exponent) == Vec3{8.F, 0.75F, -3.F});
}

TEST_CASE("min and max take many values", "[math][common]")
{
    STATIC_REQUIRE(min(Vec3{1.F, 5.F, 3.F}, Vec3{4.F, 2.F, 6.F}, Vec3{7.F, 8.F, 0.F})
                   == Vec3{1.F, 2.F, 0.F});
    STATIC_REQUIRE(max(Vec3{1.F, 5.F, 3.F}, Vec3{4.F, 2.F, 6.F}, 4.F, Vec3{7.F, 0.F, 0.F})
                   == Vec3{7.F, 5.F, 6.F});
}
} // namespace aest::math::tests
