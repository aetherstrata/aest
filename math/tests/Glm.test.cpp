/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Glm.test.cpp
 * @brief Parity tests of `aest.math` against GLM, the reference implementation.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <glm/ext/matrix_relational.hpp>
#include <glm/ext/scalar_relational.hpp>
#include <glm/ext/scalar_ulp.hpp>
#include <glm/ext/vector_relational.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/epsilon.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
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

namespace
{
/**
 * @brief Checks an aest vector against a GLM one, component by component.
 * @param[in] value The aest vector
 * @param[in] reference The GLM vector
 * @param[in] tolerance The largest relative difference allowed, absolute
 *            near 0
 */
void check_near(const math::Vec4f& value, const glm::vec4& reference, const float tolerance)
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
math::Vec4f draw(std::mt19937& generator, const float low, const float high, glm::vec4& reference)
{
    std::uniform_real_distribution<float> distribution(low, high);
    math::Vec4f value;
    for (std::size_t index = 0; index < 4; ++index)
    {
        value[index]                                 = distribution(generator);
        reference[static_cast<glm::length_t>(index)] = value[index];
    }
    return value;
}
} // namespace

TEST_CASE("common functions match GLM", "[math][glm]")
{
    std::mt19937 generator(2024);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        glm::vec4 a;
        const math::Vec4f vx = draw(generator, -8, 8, x);
        const math::Vec4f vy = draw(generator, 0.5F, 4, y);
        const math::Vec4f va = draw(generator, 0, 1, a);

        check_near(math::abs(vx), glm::abs(x), 0);
        check_near(math::sign(vx), glm::sign(x), 0);
        check_near(math::floor(vx), glm::floor(x), 0);
        check_near(math::trunc(vx), glm::trunc(x), 0);
        check_near(math::round(vx), glm::round(x), 0);
        check_near(math::round_even(vx * 2), glm::roundEven(x * 2.F), 0);
        check_near(math::ceil(vx), glm::ceil(x), 0);
        check_near(math::fract(vx), glm::fract(x), 1e-6F);
        check_near(math::mod(vx, vy), glm::mod(x, y), 1e-5F);
        check_near(math::mod(vx, 1.5F), glm::mod(x, 1.5F), 1e-5F);
        check_near(math::min(vx, vy), glm::min(x, y), 0);
        check_near(math::max(vx, 1.F), glm::max(x, 1.F), 0);
        check_near(math::clamp(vx, -1.F, 2.F), glm::clamp(x, -1.F, 2.F), 0);
        check_near(math::mix(vx, vy, va), glm::mix(x, y, a), 1e-6F);
        check_near(math::mix(vx, vy, 0.25F), glm::mix(x, y, 0.25F), 1e-6F);
        check_near(math::step(vy, vx), glm::step(y, x), 0);
        check_near(math::smoothstep(-2.F, 2.F, vx), glm::smoothstep(-2.F, 2.F, x), 1e-6F);
        check_near(math::fma(vx, vy, va), glm::fma(x, y, a), 1e-6F);

        math::Vec4f whole;
        glm::vec4 referenceWhole;
        check_near(math::modf(vx, whole), glm::modf(x, referenceWhole), 0);
        check_near(whole, referenceWhole, 0);

        math::Vec4<std::int32_t> exponent;
        glm::ivec4 referenceExponent;
        check_near(math::frexp(vx, exponent), glm::frexp(x, referenceExponent), 0);
        check_near(math::ldexp(vy, exponent), glm::ldexp(y, referenceExponent), 0);
        for (std::size_t index = 0; index < 4; ++index)
        {
            const auto glmIndex = static_cast<glm::length_t>(index);
            CHECK(exponent[index] == referenceExponent[glmIndex]);
            CHECK(math::float_bits_to_int(vx)[index] == glm::floatBitsToInt(x)[glmIndex]);
            CHECK(math::float_bits_to_uint(vx)[index] == glm::floatBitsToUint(x)[glmIndex]);
        }
    }
}

TEST_CASE("exponential functions match GLM", "[math][glm]")
{
    std::mt19937 generator(77);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        const math::Vec4f vx = draw(generator, 0.01F, 10, x);
        const math::Vec4f vy = draw(generator, -3, 3, y);

        check_near(math::pow(vx, vy), glm::pow(x, y), 1e-6F);
        check_near(math::exp(vy), glm::exp(y), 1e-6F);
        check_near(math::log(vx), glm::log(x), 1e-6F);
        check_near(math::exp2(vy), glm::exp2(y), 1e-6F);
        check_near(math::log2(vx), glm::log2(x), 1e-6F);
        check_near(math::sqrt(vx), glm::sqrt(x), 1e-6F);
        check_near(math::inverse_sqrt(vx), glm::inversesqrt(x), 1e-6F);
    }
}

TEST_CASE("trigonometric functions match GLM", "[math][glm]")
{
    std::mt19937 generator(31415);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 angle;
        glm::vec4 unit;
        glm::vec4 large;
        const math::Vec4f vangle = draw(generator, -6, 6, angle);
        const math::Vec4f vunit  = draw(generator, -0.99F, 0.99F, unit);
        const math::Vec4f vlarge = draw(generator, 1, 8, large);

        check_near(math::radians(vangle * 30), glm::radians(angle * 30.F), 1e-6F);
        check_near(math::degrees(vangle), glm::degrees(angle), 1e-6F);
        check_near(math::sin(vangle), glm::sin(angle), 1e-6F);
        check_near(math::cos(vangle), glm::cos(angle), 1e-6F);
        check_near(math::tan(vangle), glm::tan(angle), 1e-6F);
        check_near(math::asin(vunit), glm::asin(unit), 1e-6F);
        check_near(math::acos(vunit), glm::acos(unit), 1e-6F);
        check_near(math::atan(vangle), glm::atan(angle), 1e-6F);
        check_near(math::atan(vangle, vunit), glm::atan(angle, unit), 1e-6F);
        check_near(math::sinh(vangle), glm::sinh(angle), 1e-6F);
        check_near(math::cosh(vangle), glm::cosh(angle), 1e-6F);
        check_near(math::tanh(vangle), glm::tanh(angle), 1e-6F);
        check_near(math::asinh(vangle), glm::asinh(angle), 1e-6F);
        check_near(math::acosh(vlarge), glm::acosh(large), 1e-6F);
        check_near(math::atanh(vunit), glm::atanh(unit), 1e-6F);
    }
}

TEST_CASE("constants match GLM", "[math][glm]")
{
    const auto same = [](const double value, const double reference) {
        // GLM rounds its literals through double; allow one step of float
        return value == reference
            || (value - reference < 0 ? reference - value : value - reference)
                   <= 2 * std::numeric_limits<double>::epsilon()
                          * (reference < 0 ? -reference : reference);
    };
    CHECK(same(math::PI<double>, glm::pi<double>()));
    CHECK(same(math::TWO_PI<double>, glm::two_pi<double>()));
    CHECK(same(math::ROOT_PI<double>, glm::root_pi<double>()));
    CHECK(same(math::HALF_PI<double>, glm::half_pi<double>()));
    CHECK(same(math::THREE_OVER_TWO_PI<double>, glm::three_over_two_pi<double>()));
    CHECK(same(math::QUARTER_PI<double>, glm::quarter_pi<double>()));
    CHECK(same(math::ONE_OVER_PI<double>, glm::one_over_pi<double>()));
    CHECK(same(math::ONE_OVER_TWO_PI<double>, glm::one_over_two_pi<double>()));
    CHECK(same(math::TWO_OVER_PI<double>, glm::two_over_pi<double>()));
    CHECK(same(math::FOUR_OVER_PI<double>, glm::four_over_pi<double>()));
    CHECK(same(math::TWO_OVER_ROOT_PI<double>, glm::two_over_root_pi<double>()));
    CHECK(same(math::ONE_OVER_ROOT_TWO<double>, glm::one_over_root_two<double>()));
    CHECK(same(math::ROOT_HALF_PI<double>, glm::root_half_pi<double>()));
    CHECK(same(math::ROOT_TWO_PI<double>, glm::root_two_pi<double>()));
    CHECK(same(math::ROOT_LN_FOUR<double>, glm::root_ln_four<double>()));
    CHECK(same(math::E<double>, glm::e<double>()));
    CHECK(same(math::EULER<double>, glm::euler<double>()));
    CHECK(same(math::ROOT_TWO<double>, glm::root_two<double>()));
    CHECK(same(math::ROOT_THREE<double>, glm::root_three<double>()));
    CHECK(same(math::ROOT_FIVE<double>, glm::root_five<double>()));
    CHECK(same(math::LN_TWO<double>, glm::ln_two<double>()));
    CHECK(same(math::LN_TEN<double>, glm::ln_ten<double>()));
    CHECK(same(math::LN_LN_TWO<double>, glm::ln_ln_two<double>()));
    CHECK(same(math::THIRD<double>, glm::third<double>()));
    CHECK(same(math::TWO_THIRDS<double>, glm::two_thirds<double>()));
    CHECK(same(math::GOLDEN_RATIO<double>, glm::golden_ratio<double>()));
    CHECK(same(math::COS_ONE_OVER_TWO<double>, glm::cos_one_over_two<double>()));
    CHECK(math::EPSILON<float> == glm::epsilon<float>());
}

namespace
{
/**
 * @brief Checks an aest bool vector against a GLM one, component by component.
 * @param[in] value The aest vector
 * @param[in] reference The GLM vector
 */
void check_same(const math::Vec4<bool>& value, const glm::bvec4& reference)
{
    for (std::size_t index = 0; index < 4; ++index)
        CHECK(value[index] == reference[static_cast<glm::length_t>(index)]);
}
} // namespace

TEST_CASE("geometric functions match GLM", "[math][glm]")
{
    std::mt19937 generator(1618);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        const math::Vec4f vx = draw(generator, -4, 4, x);
        const math::Vec4f vy = draw(generator, -4, 4, y);

        CHECK_THAT(math::dot(vx, vy), WithinRel(glm::dot(x, y), 1e-6F) || WithinAbs(0, 1e-5F));
        CHECK_THAT(math::length(vx), WithinRel(glm::length(x), 1e-6F));
        CHECK_THAT(math::distance(vx, vy), WithinRel(glm::distance(x, y), 1e-6F));
        check_near(math::normalize(vx), glm::normalize(x), 1e-6F);

        const math::Vec3f vx3{vx};
        const math::Vec3f vy3{vy};
        const glm::vec3 x3{x};
        const glm::vec3 y3{y};
        check_near(math::Vec4f{math::cross(vx3, vy3), 0}, glm::vec4{glm::cross(x3, y3), 0}, 0);

        const math::Vec4f normal  = math::normalize(vy);
        const glm::vec4 glmNormal = glm::normalize(y);
        const math::Vec4f unit    = math::normalize(vx);
        const glm::vec4 glmUnit   = glm::normalize(x);
        check_near(math::face_forward(vx, vy, normal), glm::faceforward(x, y, glmNormal), 0);
        check_near(math::reflect(vx, normal), glm::reflect(x, glmNormal), 1e-5F);
        check_near(math::refract(unit, normal, 0.75F), glm::refract(glmUnit, glmNormal, 0.75F),
                   1e-5F);
        check_near(math::refract(unit, normal, 1.5F), glm::refract(glmUnit, glmNormal, 1.5F),
                   1e-5F);
    }
}

TEST_CASE("relational and epsilon functions match GLM", "[math][glm]")
{
    std::mt19937 generator(2718);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        const math::Vec4f vx = draw(generator, -2, 2, x);
        const math::Vec4f vy = draw(generator, -2, 2, y);

        check_same(math::less_than(vx, vy), glm::lessThan(x, y));
        check_same(math::less_than_equal(vx, vy), glm::lessThanEqual(x, y));
        check_same(math::greater_than(vx, vy), glm::greaterThan(x, y));
        check_same(math::greater_than_equal(vx, vy), glm::greaterThanEqual(x, y));
        check_same(math::equal(vx, vx), glm::equal(x, x));
        check_same(math::not_equal(vx, vy), glm::notEqual(x, y));
        check_same(math::equal(vx, vy, 1.F), glm::equal(x, y, 1.F));
        check_same(math::not_equal(vx, vy, 1.F), glm::notEqual(x, y, 1.F));
        check_same(math::epsilon_equal(vx, vy, 1.F), glm::epsilonEqual(x, y, 1.F));
        check_same(math::epsilon_not_equal(vx, vy, 1.F), glm::epsilonNotEqual(x, y, 1.F));
        CHECK(math::any(math::less_than(vx, vy)) == glm::any(glm::lessThan(x, y)));
        CHECK(math::all(math::less_than(vx, vy)) == glm::all(glm::lessThan(x, y)));
        check_same(math::logical_not(math::less_than(vx, vy)), glm::not_(glm::lessThan(x, y)));

        // ULPs agree away from zero and the largest numbers, where aest differs on purpose
        for (std::size_t index = 0; index < 4; ++index)
        {
            const float value = vx[index];
            const float other = value * (1 + 1e-6F);
            CHECK(math::next_float(value) == glm::nextFloat(value));
            CHECK(math::next_float(value, 7) == glm::nextFloat(value, 7));
            // GLM's prevFloat steps toward the smallest positive normal, so
            // it only goes down from numbers above it
            if (value > std::numeric_limits<float>::min())
            {
                CHECK(math::prev_float(value) == glm::prevFloat(value));
                CHECK(math::prev_float(value, 7) == glm::prevFloat(value, 7));
            }
            CHECK(std::cmp_equal(math::float_distance(value, other),
                                 glm::floatDistance(value, other)));
            CHECK(math::equal(value, other, 8) == glm::equal(value, other, 8));
        }
    }
}

namespace
{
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
} // namespace

TEST_CASE("2x2 and 4x4 determinant and inverse match GLM", "[math][glm]")
{
    std::mt19937 generator(4242);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        math::Mat2<> matrix2;
        glm::mat2 reference2;
        fill(generator, matrix2, reference2);
        math::Mat4<> matrix4;
        glm::mat4 reference4;
        fill(generator, matrix4, reference4);

        const float determinant2 = glm::determinant(reference2);
        if (determinant2 < -0.1F || determinant2 > 0.1F)
        {
            CHECK_THAT(math::determinant(matrix2), WithinRel(determinant2, 1e-5F));
            check_near(math::inverse(matrix2), glm::inverse(reference2), 1e-4F);
        }
        const float determinant4 = glm::determinant(reference4);
        if (determinant4 < -0.5F || determinant4 > 0.5F)
        {
            CHECK_THAT(math::determinant(matrix4), WithinRel(determinant4, 1e-4F));
            check_near(math::inverse(matrix4), glm::inverse(reference4), 1e-3F);
            check_near(math::inverse_transpose(matrix4), glm::inverseTranspose(reference4), 1e-3F);
        }
    }
}

TEST_CASE("affine inverse, outer product and matrix access match GLM", "[math][glm]")
{
    std::mt19937 generator(5151);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        math::Mat3<> linear;
        glm::mat3 linearReference;
        fill(generator, linear, linearReference);
        if (std::abs(glm::determinant(linearReference)) < 0.1F)
            continue;

        // An affine transform: a linear part and a translation
        glm::vec4 translation;
        const math::Vec4f vtranslation = draw(generator, -5, 5, translation);
        math::Mat4<> transform{linear};
        transform[3] = math::Vec4f{math::Vec3f{vtranslation}, 1};
        glm::mat4 transformReference{linearReference};
        transformReference[3] = glm::vec4{glm::vec3{translation}, 1};
        check_near(math::affine_inverse(transform), glm::affineInverse(transformReference), 1e-3F);

        glm::vec4 x;
        const math::Vec4f vx = draw(generator, -2, 2, x);
        check_near(math::outer_product(vx, math::Vec3f{vtranslation}),
                   glm::outerProduct(x, glm::vec3{translation}), 0);
        check_near(math::matrix_comp_mult(transform, transform),
                   glm::matrixCompMult(transformReference, transformReference), 0);
        check_near(math::row(transform, 1), glm::row(transformReference, 1), 0);
        check_near(math::column(transform, 3), glm::column(transformReference, 3), 0);
        check_near(math::row(transform, 2, vx), glm::row(transformReference, 2, x), 0);
        check_near(math::column(transform, 0, vx), glm::column(transformReference, 0, x), 0);

        const math::Mat4<> shifted = transform + 1e-4F;
        const glm::mat4 shiftedGlm = transformReference + 1e-4F;
        check_same(math::equal(transform, shifted), glm::equal(transformReference, shiftedGlm));
        check_same(math::equal(transform, shifted, 1e-3F),
                   glm::equal(transformReference, shiftedGlm, 1e-3F));
        check_same(math::not_equal(transform, shifted, 1e-5F),
                   glm::notEqual(transformReference, shiftedGlm, 1e-5F));
    }
}
