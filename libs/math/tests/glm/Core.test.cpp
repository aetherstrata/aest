/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Core.test.cpp
 * @brief Tests that the matrix layout and products, and the constants match
 *        GLM.
 */

#include "Glm.hpp"

namespace aest::math::tests
{
TEST_CASE("matrices have the memory layout of GLM", "[math][glm]")
{
    const math::Mat4<float> matrix{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    const glm::mat4 reference{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    CHECK(same_bytes(matrix, reference));
    CHECK(matrix(1, 2) == reference[2][1]);

    const math::Mat2x3<float> wide{1, 2, 3, 4, 5, 6};
    const glm::mat2x3 wideReference{1, 2, 3, 4, 5, 6};
    CHECK(same_bytes(wide, wideReference));

    CHECK(same_bytes(math::Vec3{1.F, 2.F, 3.F}, glm::vec3{1, 2, 3}));
    CHECK(same_bytes(math::Vec4{math::Vec2{1.F, 2.F}, 3.F, 4.F}, glm::vec4{glm::vec2{1, 2}, 3, 4}));
    CHECK(same_bytes(math::Mat4{2.F}, glm::mat4{2}));
    CHECK(same_bytes(math::Mat4<float>{math::Mat3{3.F}}, glm::mat4{glm::mat3{3}}));
}

TEST_CASE("matrix products match GLM", "[math][glm]")
{
    std::mt19937 generator(12345);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        math::Mat4<float> a;
        math::Mat4<float> b;
        glm::mat4 referenceA;
        glm::mat4 referenceB;
        fill(generator, a, referenceA);
        fill(generator, b, referenceB);

        const math::Mat4 product         = a * b;
        const glm::mat4 referenceProduct = referenceA * referenceB;
        const math::Vec4 vector{0.5F, -1.F, 2.F, 1.F};
        const math::Vec4<float> transformed     = a * vector;
        const glm::vec4 referenceTransformed    = referenceA * glm::vec4{0.5F, -1, 2, 1};
        const math::Vec4<float> rowTransformed  = vector * a;
        const glm::vec4 referenceRowTransformed = glm::vec4{0.5F, -1, 2, 1} * referenceA;
        const auto rowOf = [](const math::Mat4<float>& matrix, const std::size_t row)
        {
            return std::array{matrix(row, 0), matrix(row, 1), matrix(row, 2), matrix(row, 3)};
        };
        const auto columnOf = [](const math::Mat4<float>& matrix, const std::size_t column)
        {
            return std::array{matrix(0, column), matrix(1, column), matrix(2, column),
                              matrix(3, column)};
        };
        for (std::size_t column = 0; column < 4; ++column)
        {
            const auto glmColumn = static_cast<glm::length_t>(column);
            for (std::size_t row = 0; row < 4; ++row)
            {
                CHECK_THAT(product(row, column),
                           WithinAbs(referenceProduct[glmColumn][static_cast<glm::length_t>(row)],
                                     products_tolerance(rowOf(a, row), columnOf(b, column))));
            }
            CHECK_THAT(transformed[column],
                       WithinAbs(referenceTransformed[glmColumn],
                                 products_tolerance(rowOf(a, column), vector)));
            CHECK_THAT(rowTransformed[column],
                       WithinAbs(referenceRowTransformed[glmColumn],
                                 products_tolerance(vector, columnOf(a, column))));
        }
    }
}

TEST_CASE("non-square products and transpose match GLM", "[math][glm]")
{
    std::mt19937 generator(678);
    math::Mat2x3<float> a; // 2 columns, 3 rows
    math::Mat3x2<float> b; // 3 columns, 2 rows
    glm::mat2x3 referenceA;
    glm::mat3x2 referenceB;
    fill(generator, a, referenceA);
    fill(generator, b, referenceB);

    CHECK(same_bytes(math::transpose(a), glm::transpose(referenceA)));

    const math::Mat3 product         = a * b;
    const glm::mat3 referenceProduct = referenceA * referenceB;
    for (std::size_t column = 0; column < 3; ++column)
        for (std::size_t row = 0; row < 3; ++row)
        {
            CHECK_THAT(product(row, column),
                       WithinRel(referenceProduct[static_cast<glm::length_t>(column)]
                                                 [static_cast<glm::length_t>(row)],
                                 1e-5F));
        }
}

TEST_CASE("constants match GLM", "[math][glm]")
{
    const auto same = [](const double value, const double reference)
    {
        // GLM rounds its literals through double; allow one step of float
        return value == reference
            || ((value - reference < 0 ? reference - value : value - reference)
                <= 2 * (reference < 0 ? -reference : reference)
                       * std::numeric_limits<double>::epsilon());
    };
    CHECK(same(math::PI<double>, glm::pi<double>()));
    CHECK(same(math::TWO_PI<double>, glm::two_pi<double>()));
    CHECK(same(math::HALF_PI<double>, glm::half_pi<double>()));
    CHECK(same(math::QUARTER_PI<double>, glm::quarter_pi<double>()));
    CHECK(same(math::INV_PI<double>, glm::one_over_pi<double>()));
    CHECK(same(math::INV_ROOT_TWO<double>, glm::one_over_root_two<double>()));
    CHECK(same(math::E<double>, glm::e<double>()));
    CHECK(same(math::EULER<double>, glm::euler<double>()));
    CHECK(same(math::ROOT_TWO<double>, glm::root_two<double>()));
    CHECK(same(math::ROOT_THREE<double>, glm::root_three<double>()));
    CHECK(same(math::LN_TWO<double>, glm::ln_two<double>()));
    CHECK(same(math::LN_TEN<double>, glm::ln_ten<double>()));
    CHECK(same(math::GOLDEN_RATIO<double>, glm::golden_ratio<double>()));
    CHECK(math::EPSILON<float> == glm::epsilon<float>());
}
} // namespace aest::math::tests
