/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Common.test.cpp
 * @brief Unit tests for `aest.math:common`.
 */

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

import aest.math;

namespace math = aest::math;
using math::Vec2;
using math::Vec2f;
using math::Vec3;
using math::Vec3d;
using math::Vec3f;
using math::Vec4;
using math::Vec4f;

namespace
{
/** @brief A read-only vector type of another library, described through VectorTraits. */
struct Double2
{
    double values[2]; ///< The components.
};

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

/** @brief Describes Double2 to aest.math. */
template <>
struct aest::math::VectorTraits<Double2>
{
    using ValueType                   = double; ///< The element type.
    static constexpr std::size_t SIZE = 2;      ///< The number of components.

    /**
     * @brief Reads a component.
     * @param[in] vector The vector
     * @param[in] index The index of the component
     * @return The component.
     */
    static constexpr double read(const Double2& vector, const std::size_t index)
    {
        return vector.values[index];
    }
};

TEST_CASE("the functions take scalars and vectors alike", "[math][common]")
{
    STATIC_REQUIRE(HasFloor<float>);
    STATIC_REQUIRE(HasFloor<Vec3d>);
    STATIC_REQUIRE(HasFloor<Double2>);
    STATIC_REQUIRE(HasAbs<Vec3<std::uint32_t>>);
    STATIC_REQUIRE(!HasAbs<bool>);
    STATIC_REQUIRE(!HasAbs<math::Mat2<>>);

    // A vector result is always a Vector, whatever the vector-like argument
    STATIC_REQUIRE(std::is_same_v<decltype(math::floor(Double2{})), math::Vec2d>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::isnan(1.F)), bool>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::float_bits_to_int(Vec4f{})), Vec4<std::int32_t>>);

    // A scalar applies to every component of a vector, not the other way around
    STATIC_REQUIRE(HasMin<Vec3f, std::int32_t>);
    STATIC_REQUIRE(!HasMin<Vec3f, bool>);
    STATIC_REQUIRE(!HasMin<float, double>);
    STATIC_REQUIRE(HasFloor<Vec3f>);
    STATIC_REQUIRE(!HasFloor<std::int32_t>);
    STATIC_REQUIRE(!HasFloor<Vec3<std::int32_t>>);
    STATIC_REQUIRE(HasAbs<Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasAbs<Vec3<bool>>);
    STATIC_REQUIRE(HasMin<Vec3f, float>);
    STATIC_REQUIRE(!HasMin<float, Vec3f>);
    STATIC_REQUIRE(!HasMin<Vec3f, Vec2f>);
}

TEST_CASE("abs and sign work on every arithmetic type", "[math][common]")
{
    STATIC_REQUIRE(math::abs(-2.5F) == 2.5F);
    STATIC_REQUIRE(math::abs(Vec3f{-1, 0, 2}) == Vec3f{1, 0, 2});
    STATIC_REQUIRE(math::abs(Vec3<std::int32_t>{-3, 4, -5}) == Vec3<std::int32_t>{3, 4, 5});
    STATIC_REQUIRE(math::abs(Vec2<std::uint32_t>{3, 4}) == Vec2<std::uint32_t>{3, 4});
    STATIC_REQUIRE(math::abs(std::int8_t{-7}) == std::int8_t{7});
    STATIC_REQUIRE(std::is_same_v<decltype(math::abs(std::int8_t{-7})), std::int8_t>);

    STATIC_REQUIRE(math::sign(Vec3f{-4, 0, 9}) == Vec3f{-1, 0, 1});
    STATIC_REQUIRE(math::sign(-3.0) == -1.0);
    STATIC_REQUIRE(math::sign(Vec3<std::int32_t>{-8, 0, 2}) == Vec3<std::int32_t>{-1, 0, 1});
    STATIC_REQUIRE(math::sign(Vec2<std::uint32_t>{0, 5}) == Vec2<std::uint32_t>{0, 1});
    STATIC_REQUIRE(math::sign(NAN_F) == 0);

    // Found by argument-dependent lookup on vectors, foreign types included
    STATIC_REQUIRE(abs(Vec2f{-1, 1}) == Vec2f{1, 1});
    STATIC_REQUIRE(math::abs(Double2{{-1.5, 2}}) == math::Vec2d{1.5, 2});
}

TEST_CASE("rounding functions round as GLSL does", "[math][common]")
{
    const Vec4f values{-1.5F, -0.25F, 0.5F, 2.5F};
    CHECK(floor(values) == Vec4f{-2, -1, 0, 2});
    CHECK(ceil(values) == Vec4f{-1, -0.F, 1, 3});
    CHECK(trunc(values) == Vec4f{-1, -0.F, 0, 2});
    CHECK(round(values) == Vec4f{-2, -0.F, 1, 3});
    CHECK(round_even(values) == Vec4f{-2, -0.F, 0, 2});
    CHECK(math::round_even(3.5) == 4.0);
    CHECK(math::round_even(-4.5F) == -4.F);
    CHECK(math::round_even(1.75F) == 2.F);
    CHECK(fract(values) == Vec4f{0.5F, 0.75F, 0.5F, 0.5F});
    CHECK(math::floor(-0.5) == -1.0);

    // mod takes the sign of the divisor, unlike std::fmod
    CHECK(math::mod(-1.F, 3.F) == 2.F);
    CHECK(mod(Vec2f{5, -5}, 3.F) == Vec2f{2, 1});
    CHECK(mod(Vec2f{5, 5}, Vec2f{3, -3}) == Vec2f{2, -1});

    Vec2f whole;
    CHECK(modf(Vec2f{2.5F, -1.25F}, whole) == Vec2f{0.5F, -0.25F});
    CHECK(whole == Vec2f{2, -1});
    double wholeScalar = 0;
    CHECK(math::modf(3.75, wholeScalar) == 0.75);
    CHECK(wholeScalar == 3.0);
}

TEST_CASE("min, max and clamp take scalars or vectors", "[math][common]")
{
    STATIC_REQUIRE(math::min(1.F, 2.F) == 1.F);
    STATIC_REQUIRE(math::max(Vec3f{1, 5, 3}, Vec3f{4, 2, 6}) == Vec3f{4, 5, 6});
    STATIC_REQUIRE(math::min(Vec3f{1, 5, 3}, 2) == Vec3f{1, 2, 2});
    STATIC_REQUIRE(math::max(Vec3<std::int32_t>{-1, 5, 0}, 0) == Vec3<std::int32_t>{0, 5, 0});
    STATIC_REQUIRE(math::clamp(1.5, 0.0, 1.0) == 1.0);
    STATIC_REQUIRE(math::clamp(Vec3f{-1, 0.5F, 2}, 0, 1) == Vec3f{0, 0.5F, 1});
    STATIC_REQUIRE(math::clamp(Vec3f{-1, 0.5F, 2}, Vec3f{0, 0.75F, 0}, 1.F) == Vec3f{0, 0.75F, 1});
    STATIC_REQUIRE(math::clamp(Vec2<std::uint32_t>{1, 9}, 2U, 8U) == Vec2<std::uint32_t>{2, 8});

    // Views and foreign types mix with vectors
    Vec4f vector{-2, 3, 0.5F, 9};
    CHECK(clamp(vector.swizzle<1, 0>(), 0, 1) == Vec2f{1, 0});
    CHECK(math::max(Double2{{1, 4}}, math::Vec2d{3, 2}) == math::Vec2d{3, 4});
}

TEST_CASE("mix, step and smoothstep interpolate", "[math][common]")
{
    STATIC_REQUIRE(math::mix(0.F, 10.F, 0.25F) == 2.5F);
    STATIC_REQUIRE(math::mix(Vec2f{0, 10}, Vec2f{10, 20}, 0.5F) == Vec2f{5, 15});
    STATIC_REQUIRE(math::mix(Vec2f{0, 10}, Vec2f{10, 20}, Vec2f{0, 1}) == Vec2f{0, 20});

    // A bool selector picks components, for any element type
    STATIC_REQUIRE(math::mix(Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{7, 8, 9},
                             Vec3<bool>{true, false, true})
                   == Vec3<std::int32_t>{7, 2, 9});
    STATIC_REQUIRE(math::mix(1.F, 2.F, true) == 2.F);

    STATIC_REQUIRE(math::step(0.5F, 0.25F) == 0.F);
    STATIC_REQUIRE(math::step(0.5F, Vec3f{0.25F, 0.5F, 1}) == Vec3f{0, 1, 1});
    STATIC_REQUIRE(math::step(Vec2f{1, 2}, Vec2f{1.5F, 1.5F}) == Vec2f{1, 0});

    STATIC_REQUIRE(math::smoothstep(0.F, 1.F, 0.5F) == 0.5F);
    STATIC_REQUIRE(math::smoothstep(0.F, 1.F, Vec3f{-1, 0.25F, 2})
                   == Vec3f{0, 0.25F * 0.25F * 2.5F, 1});
    STATIC_REQUIRE(math::smoothstep(Vec2f{0, 10}, Vec2f{2, 20}, Vec2f{1, 15}) == Vec2f{0.5F, 0.5F});
    STATIC_REQUIRE(math::smoothstep(1.0, 0.0, 0.0) == 1.0);
}

TEST_CASE("isnan and isinf classify per component", "[math][common]")
{
    STATIC_REQUIRE(math::isnan(NAN_F));
    STATIC_REQUIRE(!math::isnan(INFINITY_F));
    STATIC_REQUIRE(math::isinf(-INFINITY_F));
    STATIC_REQUIRE(!math::isinf(std::numeric_limits<float>::max()));
    STATIC_REQUIRE(math::isnan(Vec3f{NAN_F, 0, INFINITY_F}) == Vec3<bool>{true, false, false});
    STATIC_REQUIRE(math::isinf(Vec3f{NAN_F, 0, INFINITY_F}) == Vec3<bool>{false, false, true});
    STATIC_REQUIRE(std::is_same_v<decltype(math::isnan(Vec3d{})), Vec3<bool>>);
}

TEST_CASE("bit casts round-trip the IEEE 754 encoding", "[math][common]")
{
    STATIC_REQUIRE(math::float_bits_to_uint(1.F) == 0x3F800000U);
    STATIC_REQUIRE(math::float_bits_to_int(-2.F) == static_cast<std::int32_t>(0xC0000000U));
    STATIC_REQUIRE(math::uint_bits_to_float(0x3F800000U) == 1.F);
    STATIC_REQUIRE(math::int_bits_to_float(std::int32_t{0x40000000}) == 2.F);
    STATIC_REQUIRE(math::int_bits_to_float(math::float_bits_to_int(Vec3f{0.5F, -3, 7}))
                   == Vec3f{0.5F, -3, 7});
    STATIC_REQUIRE(
        std::is_same_v<decltype(math::float_bits_to_uint(Vec2f{})), Vec2<std::uint32_t>>);
}

TEST_CASE("fma, frexp and ldexp decompose floating-point values", "[math][common]")
{
    CHECK(math::fma(2.F, 3.F, 1.F) == 7.F);
    CHECK(fma(Vec2f{1, 2}, Vec2f{3, 4}, Vec2f{5, 6}) == Vec2f{8, 14});

    Vec3<std::int32_t> exponent;
    const Vec3f significand = frexp(Vec3f{8, 0.75F, -3}, exponent);
    CHECK(significand == Vec3f{0.5F, 0.75F, -0.75F});
    CHECK(exponent == Vec3<std::int32_t>{4, 0, 2});
    CHECK(ldexp(significand, exponent) == Vec3f{8, 0.75F, -3});

    std::int32_t scalarExponent = 0;
    CHECK(math::frexp(12.0, scalarExponent) == 0.75);
    CHECK(scalarExponent == 4);
    CHECK(math::ldexp(0.75, 4) == 12.0);
}
