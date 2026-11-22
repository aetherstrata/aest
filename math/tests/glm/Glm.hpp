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
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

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
          math::Matrix<float, Rows, Columns>& matrix,
          glm::mat<static_cast<glm::length_t>(Columns), static_cast<glm::length_t>(Rows), float>&
              reference)
{
    std::uniform_real_distribution<float> distribution(-2.F, 2.F);
    for (std::size_t column = 0; column < Columns; ++column)
        for (std::size_t row = 0; row < Rows; ++row)
        {
            const float value   = distribution(generator);
            matrix(row, column) = value;
            reference[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)] = value;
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
 * @brief Checks an aest vector against a GLM one, component by component.
 * @param[in] value The aest vector
 * @param[in] reference The GLM vector
 * @param[in] tolerance The largest relative difference allowed, absolute
 *            near 0
 */
inline void check_near(const math::Vec4<float>& value,
                       const glm::vec4& reference,
                       const float tolerance)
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
inline math::Vec4<float> draw(std::mt19937& generator,
                              const float low,
                              const float high,
                              glm::vec4& reference)
{
    std::uniform_real_distribution<float> distribution(low, high);
    math::Vec4<float> value;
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
void check_near(
    const math::Matrix<float, Rows, Columns>& matrix,
    const glm::mat<static_cast<glm::length_t>(Columns), static_cast<glm::length_t>(Rows), float>&
        reference,
    const float tolerance)
{
    for (std::size_t column = 0; column < Columns; ++column)
        for (std::size_t row = 0; row < Rows; ++row)
        {
            const float expected =
                reference[static_cast<glm::length_t>(column)][static_cast<glm::length_t>(row)];
            CHECK_THAT(matrix(row, column),
                       WithinRel(expected, tolerance) || WithinAbs(expected, tolerance));
        }
}

/**
 * @brief Checks an aest quaternion against a GLM one, coefficient by coefficient.
 * @param[in] value The aest quaternion
 * @param[in] reference The GLM quaternion
 * @param[in] tolerance The largest relative difference allowed, absolute near 0
 */
inline void check_near(const math::Quat<float>& value,
                       const glm::quat& reference,
                       const float tolerance)
{
    check_near(math::Vec4<float>{value.x(), value.y(), value.z(), value.w()},
               glm::vec4{reference.x, reference.y, reference.z, reference.w}, tolerance);
}
} // namespace aest::math::tests
