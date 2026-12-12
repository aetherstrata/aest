/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Glm.hpp
 * @brief Helpers the GLM parity tests of several areas share: random
 *        inputs drawn for aest and GLM alike, and the checks between them.
 */
#pragma once

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

// GLM is the reference, so it builds without floating-point contraction:
// fusing a * b + c into one FMA rounds differently, and at a lattice boundary
// flips the gradient GLM's noise picks. aest, imported below, keeps the flags
// of the build, FMA included. Every GLM header is included here first, so all
// of GLM's functions take these options, whichever test file instantiates them.
#if defined(__clang__)
#pragma float_control(push)
#pragma clang fp contract(off)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC optimize("fp-contract=off")
#endif

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_projection.hpp>
#include <glm/ext/matrix_relational.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/scalar_integer.hpp>
#include <glm/ext/scalar_relational.hpp>
#include <glm/ext/scalar_ulp.hpp>
#include <glm/ext/vector_integer.hpp>
#include <glm/ext/vector_relational.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/bitfield.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/epsilon.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/noise.hpp>
#include <glm/gtc/packing.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/reciprocal.hpp>
#include <glm/gtc/round.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/closest_point.hpp>
#include <glm/gtx/component_wise.hpp>
#include <glm/gtx/dual_quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/extended_min_max.hpp>
#include <glm/gtx/exterior_product.hpp>
#include <glm/gtx/intersect.hpp>
#include <glm/gtx/matrix_cross_product.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/matrix_interpolation.hpp>
#include <glm/gtx/matrix_operation.hpp>
#include <glm/gtx/matrix_transform_2d.hpp>
#include <glm/gtx/norm.hpp>
#include <glm/gtx/normal.hpp>
#include <glm/gtx/orthonormalize.hpp>
#include <glm/gtx/perpendicular.hpp>
#include <glm/gtx/polar_coordinates.hpp>
#include <glm/gtx/projection.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtx/spline.hpp>
#include <glm/gtx/transform2.hpp>
#include <glm/gtx/vector_angle.hpp>

#if defined(__clang__)
#pragma float_control(pop)
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

/**
 * @brief Fills an aest matrix and a GLM one with the same random elements.
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in,out] generator The random generator
 * @param[out] matrix The aest matrix
 * @param[out] reference The GLM matrix
 */
template <std::size_t Rows, std::size_t Columns>
void fill(std::mt19937& generator,
          Matrix<float, Rows, Columns>& matrix,
          glm::mat<glm::length_t{Columns}, glm::length_t{Rows}, float>& reference)
{
    std::uniform_real_distribution distribution(-2.F, 2.F);
    for (std::size_t column = 0; column < Columns; ++column)
    {
        for (std::size_t row = 0; row < Rows; ++row)
        {
            const float value   = distribution(generator);
            matrix(row, column) = value;
            reference[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)] = value;
        }
    }
}

/**
 * @brief Checks that an aest object holds the same bytes as a GLM one.
 * @tparam Aest The aest type
 * @tparam Glm The GLM type
 * @param[in] value The aest object
 * @param[in] reference The GLM object
 * @return Whether both have the same size and bytes.
 */
template <typename Aest, typename Glm>
bool same_bytes(const Aest& value, const Glm& reference)
{
    return sizeof(Aest) == sizeof(Glm)
        && std::memcmp(&value, glm::value_ptr(reference), sizeof(Aest)) == 0;
}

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

/**
 * @brief Checks an aest vector against a GLM one, component by component.
 * @param[in] value The aest vector
 * @param[in] reference The GLM vector
 * @param[in] tolerance The largest relative difference allowed, absolute
 *            near 0
 */
inline void check_near(const Vec4<float>& value, const glm::vec4& reference, const float tolerance)
{
    for (std::size_t index = 0; index < 4; ++index)
    {
        const float expected = reference[static_cast<glm::length_t>(index)];
        CHECK_THAT(value[index], WithinRel(expected, tolerance) || WithinAbs(expected, tolerance));
    }
}

/**
 * @brief Draws a vector of 4 uniform random components for aest and GLM.
 * @param[in,out] generator The random generator
 * @param[in] low The smallest component
 * @param[in] high The largest component
 * @param[out] reference The same vector for GLM
 * @return The vector for aest.
 */
inline Vec4<float> draw(std::mt19937& generator,
                        const float low,
                        const float high,
                        glm::vec4& reference)
{
    std::uniform_real_distribution distribution(low, high);
    Vec4<float> value;
    for (std::size_t index = 0; index < 4; ++index)
    {
        value[index]                                 = distribution(generator);
        reference[static_cast<glm::length_t>(index)] = value[index];
    }
    return value;
}

/**
 * @brief Checks an aest matrix against a GLM one, element by element.
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 * @param[in] matrix The aest matrix
 * @param[in] reference The GLM matrix
 * @param[in] tolerance The largest relative difference allowed, absolute
 *            near 0
 */
template <std::size_t Rows, std::size_t Columns>
void check_near(const Matrix<float, Rows, Columns>& matrix,
                const glm::mat<glm::length_t{Columns}, glm::length_t{Rows}, float>& reference,
                const float tolerance)
{
    for (std::size_t column = 0; column < Columns; ++column)
    {
        for (std::size_t row = 0; row < Rows; ++row)
        {
            const float expected =
                reference[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)];
            CHECK_THAT(matrix(row, column),
                       WithinRel(expected, tolerance) || WithinAbs(expected, tolerance));
        }
    }
}

/**
 * @brief Checks an aest quaternion against a GLM one, coefficient by coefficient.
 * @param[in] value The aest quaternion
 * @param[in] reference The GLM quaternion
 * @param[in] tolerance The largest relative difference allowed, absolute near 0
 */
inline void check_near(const Quat<float>& value, const glm::quat& reference, const float tolerance)
{
    check_near(Vec4{value.x(), value.y(), value.z(), value.w()},
               glm::vec4{reference.x, reference.y, reference.z, reference.w}, tolerance);
}
} // namespace aest::math::tests
