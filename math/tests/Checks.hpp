/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Checks.hpp
 * @brief Checks and constants the math tests of several areas share.
 */
#pragma once

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

constexpr float INFINITY_F = std::numeric_limits<float>::infinity();   ///< Positive infinity
constexpr float MAX_F      = std::numeric_limits<float>::max();        ///< Largest finite float
constexpr float DENORM_F   = std::numeric_limits<float>::denorm_min(); ///< Smallest positive float
constexpr float NAN_F      = std::numeric_limits<float>::quiet_NaN();  ///< A NaN

/**
 * @brief Checks that two vector-like values are close, component by component.
 * @tparam A The type of @p value
 * @tparam B The type of @p expected, of the same size
 * @param[in] value The value to check
 * @param[in] expected The expected value
 * @param[in] tolerance The largest absolute difference allowed per component
 */
template <VectorLike A, VectorLike B>
void check_near(const A& value, const B& expected, const double tolerance = 1e-6)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, tolerance));
}

/**
 * @brief Checks that two matrices are close, element by element.
 * @tparam A The type of @p value
 * @tparam B The type of @p expected, of the same size
 * @param[in] value The matrix to check
 * @param[in] expected The expected matrix
 * @param[in] tolerance The largest absolute difference allowed per element
 */
template <MatrixLike A, MatrixLike B>
void check_near(const A& value, const B& expected, const double tolerance = 1e-6)
{
    for (const auto [column, expectedColumn] : std::views::zip(value, expected))
        check_near(column, expectedColumn, tolerance);
}

/**
 * @brief Checks that two quaternions are the same rotation: equal, or
 *        opposite, since `q` and `-q` rotate alike.
 * @param[in] value The quaternion to check
 * @param[in] expected The expected quaternion
 * @param[in] tolerance The largest difference of `|dot(value, expected)|`
 *            from 1 allowed
 */
inline void check_same_rotation(const Quat<float>& value,
                                const Quat<float>& expected,
                                const double tolerance = 1e-6)
{
    CHECK_THAT(std::abs(dot(value, expected)), WithinAbs(1, tolerance));
}

/**
 * @brief Whether a value of type @p V can be piped into a stage of type @p S.
 * @tparam V The value type
 * @tparam S The stage type
 */
template <typename V, typename S>
concept Pipes = requires(const V& value, const S& stage) { value | stage; };

/**
 * @brief The most two float evaluations of a sum of products can differ by,
 *        each summing in any order, with or without fused multiply-add.
 * @details Each evaluation of the n products lies within
 *          `γn · Σ|leftᵢ · rightᵢ|` of the exact sum, `γn = n·u / (1 - n·u)`
 *          with u the unit roundoff of float, so two of them differ by at most
 *          twice that.
 * @tparam Left A range of floats
 * @tparam Right A range of floats, as long as @p left
 * @param[in] left The left factors
 * @param[in] right The right factors
 * @return `2 · γn · Σ|leftᵢ · rightᵢ|`.
 */
template <std::ranges::input_range Left, std::ranges::input_range Right>
double products_tolerance(const Left& left, const Right& right)
{
    double magnitude  = 0;
    std::size_t terms = 0;
    for (const auto [factor, other] : std::views::zip(left, right))
    {
        magnitude += std::abs(double{factor} * double{other});
        ++terms;
    }
    const double roundoff = std::numeric_limits<float>::epsilon() / 2.0;
    const double bound    = static_cast<double>(terms) * roundoff;
    return 2.0 * bound / (1.0 - bound) * magnitude;
}
} // namespace aest::math::tests
