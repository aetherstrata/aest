/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Glm.test.cpp
 * @brief Parity tests of `aest.math` against GLM, the reference implementation.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <random>

import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinRel;

namespace
{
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
} // namespace

TEST_CASE("matrices have the memory layout of GLM", "[math][glm]")
{
    const math::Mat4<> matrix{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    const glm::mat4 reference{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    CHECK(same_bytes(matrix, reference));
    CHECK(matrix(1, 2) == reference[2][1]);

    const math::Mat2x3<> wide{1, 2, 3, 4, 5, 6};
    const glm::mat2x3 wideReference{1, 2, 3, 4, 5, 6};
    CHECK(same_bytes(wide, wideReference));

    CHECK(same_bytes(math::Vec3<>{1, 2, 3}, glm::vec3{1, 2, 3}));
    CHECK(same_bytes(math::Vec4<>{math::Vec2<>{1, 2}, 3, 4}, glm::vec4{glm::vec2{1, 2}, 3, 4}));
    CHECK(same_bytes(math::Mat4<>{2}, glm::mat4{2}));
    CHECK(same_bytes(math::Mat4<>{math::Mat3<>{3}}, glm::mat4{glm::mat3{3}}));
}

TEST_CASE("matrix products match GLM", "[math][glm]")
{
    std::mt19937 generator(12345);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        math::Mat4<> a;
        math::Mat4<> b;
        glm::mat4 referenceA;
        glm::mat4 referenceB;
        fill(generator, a, referenceA);
        fill(generator, b, referenceB);

        const math::Mat4<> product       = a * b;
        const glm::mat4 referenceProduct = referenceA * referenceB;
        const math::Vec4<> vector{0.5F, -1, 2, 1};
        const math::Vec4<> transformed          = a * vector;
        const glm::vec4 referenceTransformed    = referenceA * glm::vec4{0.5F, -1, 2, 1};
        const math::Vec4<> rowTransformed       = vector * a;
        const glm::vec4 referenceRowTransformed = glm::vec4{0.5F, -1, 2, 1} * referenceA;
        for (std::size_t column = 0; column < 4; ++column)
        {
            const auto glmColumn = static_cast<glm::length_t>(column);
            for (std::size_t row = 0; row < 4; ++row)
                CHECK_THAT(
                    product(row, column),
                    WithinRel(referenceProduct[glmColumn][static_cast<glm::length_t>(row)], 1e-5F));
            CHECK_THAT(transformed[column], WithinRel(referenceTransformed[glmColumn], 1e-5F));
            CHECK_THAT(rowTransformed[column],
                       WithinRel(referenceRowTransformed[glmColumn], 1e-5F));
        }
    }
}

TEST_CASE("non-square products and transpose match GLM", "[math][glm]")
{
    std::mt19937 generator(678);
    math::Mat2x3<> a; // 2 columns, 3 rows
    math::Mat3x2<> b; // 3 columns, 2 rows
    glm::mat2x3 referenceA;
    glm::mat3x2 referenceB;
    fill(generator, a, referenceA);
    fill(generator, b, referenceB);

    CHECK(same_bytes(math::transpose(a), glm::transpose(referenceA)));

    const math::Mat3<> product       = a * b;
    const glm::mat3 referenceProduct = referenceA * referenceB;
    for (std::size_t column = 0; column < 3; ++column)
        for (std::size_t row = 0; row < 3; ++row)
            CHECK_THAT(product(row, column),
                       WithinRel(referenceProduct[static_cast<glm::length_t>(column)]
                                                 [static_cast<glm::length_t>(row)],
                                 1e-5F));
}

TEST_CASE("3x3 determinant and inverse match GLM", "[math][glm]")
{
    std::mt19937 generator(9);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        math::Mat3<> matrix;
        glm::mat3 reference;
        fill(generator, matrix, reference);
        const float referenceDeterminant = glm::determinant(reference);
        if (referenceDeterminant > -0.1F && referenceDeterminant < 0.1F)
            continue; // too close to singular for a relative comparison

        CHECK_THAT(math::determinant(matrix), WithinRel(referenceDeterminant, 1e-4F));
        const math::Mat3<> inverted       = math::inverse(matrix);
        const glm::mat3 referenceInverted = glm::inverse(reference);
        for (std::size_t column = 0; column < 3; ++column)
            for (std::size_t row = 0; row < 3; ++row)
                CHECK_THAT(inverted(row, column),
                           WithinRel(referenceInverted[static_cast<glm::length_t>(column)]
                                                      [static_cast<glm::length_t>(row)],
                                     1e-3F));
    }
}
