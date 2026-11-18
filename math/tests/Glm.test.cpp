/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Glm.test.cpp
 * @brief Parity tests of `aest.math` against GLM, the reference implementation.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_projection.hpp>
#include <glm/ext/matrix_relational.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/scalar_integer.hpp>
#include <glm/ext/scalar_relational.hpp>
#include <glm/ext/scalar_ulp.hpp>
#include <glm/ext/vector_integer.hpp>
#include <glm/ext/vector_relational.hpp>
// GLM's 2D transforms are in the experimental GTX extensions
#define GLM_ENABLE_EXPERIMENTAL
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

import std;
import aest.math;

namespace aest::math::tests
{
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
    const math::Mat4<float> matrix{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    const glm::mat4 reference{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    CHECK(same_bytes(matrix, reference));
    CHECK(matrix(1, 2) == reference[2][1]);

    const math::Mat2x3<float> wide{1, 2, 3, 4, 5, 6};
    const glm::mat2x3 wideReference{1, 2, 3, 4, 5, 6};
    CHECK(same_bytes(wide, wideReference));

    CHECK(same_bytes(math::Vec3<float>{1, 2, 3}, glm::vec3{1, 2, 3}));
    CHECK(same_bytes(math::Vec4<float>{math::Vec2<float>{1, 2}, 3, 4},
                     glm::vec4{glm::vec2{1, 2}, 3, 4}));
    CHECK(same_bytes(math::Mat4<float>{2}, glm::mat4{2}));
    CHECK(same_bytes(math::Mat4<float>{math::Mat3<float>{3}}, glm::mat4{glm::mat3{3}}));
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

        const math::Mat4<float> product  = a * b;
        const glm::mat4 referenceProduct = referenceA * referenceB;
        const math::Vec4<float> vector{0.5F, -1, 2, 1};
        const math::Vec4<float> transformed     = a * vector;
        const glm::vec4 referenceTransformed    = referenceA * glm::vec4{0.5F, -1, 2, 1};
        const math::Vec4<float> rowTransformed  = vector * a;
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
    math::Mat2x3<float> a; // 2 columns, 3 rows
    math::Mat3x2<float> b; // 3 columns, 2 rows
    glm::mat2x3 referenceA;
    glm::mat3x2 referenceB;
    fill(generator, a, referenceA);
    fill(generator, b, referenceB);

    CHECK(same_bytes(math::transpose(a), glm::transpose(referenceA)));

    const math::Mat3<float> product  = a * b;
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
        math::Mat3<float> matrix;
        glm::mat3 reference;
        fill(generator, matrix, reference);
        const float referenceDeterminant = glm::determinant(reference);
        if (referenceDeterminant > -0.1F && referenceDeterminant < 0.1F)
            continue; // too close to singular for a relative comparison

        CHECK_THAT(math::determinant(matrix), WithinRel(referenceDeterminant, 1e-4F));
        const math::Mat3<float> inverted  = math::inverse(matrix);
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
void check_near(const math::Vec4<float>& value, const glm::vec4& reference, const float tolerance)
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
math::Vec4<float> draw(std::mt19937& generator,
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
} // namespace

TEST_CASE("common functions match GLM", "[math][glm]")
{
    std::mt19937 generator(2024);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        glm::vec4 a;
        const math::Vec4<float> vx = draw(generator, -8, 8, x);
        const math::Vec4<float> vy = draw(generator, 0.5F, 4, y);
        const math::Vec4<float> va = draw(generator, 0, 1, a);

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
        check_near(math::lerp(vx, vy, va), glm::mix(x, y, a), 1e-6F);
        check_near(math::lerp(vx, vy, 0.25F), glm::mix(x, y, 0.25F), 1e-6F);
        check_near(math::step(vy, vx), glm::step(y, x), 0);
        check_near(math::smoothstep(-2.F, 2.F, vx), glm::smoothstep(-2.F, 2.F, x), 1e-6F);
        check_near(math::fma(vx, vy, va), glm::fma(x, y, a), 1e-6F);

        math::Vec4<float> whole;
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
        const math::Vec4<float> vx = draw(generator, 0.01F, 10, x);
        const math::Vec4<float> vy = draw(generator, -3, 3, y);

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
        const math::Vec4<float> vangle = draw(generator, -6, 6, angle);
        const math::Vec4<float> vunit  = draw(generator, -0.99F, 0.99F, unit);
        const math::Vec4<float> vlarge = draw(generator, 1, 8, large);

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
    const auto same = [](const double value, const double reference)
    {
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
        const math::Vec4<float> vx = draw(generator, -4, 4, x);
        const math::Vec4<float> vy = draw(generator, -4, 4, y);

        CHECK_THAT(math::dot(vx, vy), WithinRel(glm::dot(x, y), 1e-6F) || WithinAbs(0, 1e-5F));
        CHECK_THAT(math::length(vx), WithinRel(glm::length(x), 1e-6F));
        CHECK_THAT(math::distance(vx, vy), WithinRel(glm::distance(x, y), 1e-6F));
        check_near(math::normalize(vx), glm::normalize(x), 1e-6F);

        const math::Vec3<float> vx3{vx};
        const math::Vec3<float> vy3{vy};
        const glm::vec3 x3{x};
        const glm::vec3 y3{y};
        check_near(math::Vec4<float>{math::cross(vx3, vy3), 0}, glm::vec4{glm::cross(x3, y3), 0},
                   0);

        const math::Vec4<float> normal = math::normalize(vy);
        const glm::vec4 glmNormal      = glm::normalize(y);
        const math::Vec4<float> unit   = math::normalize(vx);
        const glm::vec4 glmUnit        = glm::normalize(x);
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
        const math::Vec4<float> vx = draw(generator, -2, 2, x);
        const math::Vec4<float> vy = draw(generator, -2, 2, y);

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
        for (const float value : vx)
        {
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
        math::Mat2<float> matrix2;
        glm::mat2 reference2;
        fill(generator, matrix2, reference2);
        math::Mat4<float> matrix4;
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
        math::Mat3<float> linear;
        glm::mat3 linearReference;
        fill(generator, linear, linearReference);
        if (std::abs(glm::determinant(linearReference)) < 0.1F)
            continue;

        // An affine transform: a linear part and a translation
        glm::vec4 translation;
        const math::Vec4<float> vtranslation = draw(generator, -5, 5, translation);
        math::Mat4<float> transform{linear};
        transform[3] = math::Vec4<float>{math::Vec3<float>{vtranslation}, 1};
        glm::mat4 transformReference{linearReference};
        transformReference[3] = glm::vec4{glm::vec3{translation}, 1};
        check_near(math::affine_inverse(transform), glm::affineInverse(transformReference), 1e-3F);

        glm::vec4 x;
        const math::Vec4<float> vx = draw(generator, -2, 2, x);
        check_near(math::outer_product(vx, math::Vec3<float>{vtranslation}),
                   glm::outerProduct(x, glm::vec3{translation}), 0);
        check_near(math::matrix_comp_mult(transform, transform),
                   glm::matrixCompMult(transformReference, transformReference), 0);
        check_near(math::row(transform, 1), glm::row(transformReference, 1), 0);
        check_near(math::column(transform, 3), glm::column(transformReference, 3), 0);
        check_near(math::row(transform, 2, vx), glm::row(transformReference, 2, x), 0);
        check_near(math::column(transform, 0, vx), glm::column(transformReference, 0, x), 0);

        const math::Mat4<float> shifted = transform + 1e-4F;
        const glm::mat4 shiftedGlm      = transformReference + 1e-4F;
        check_same(math::equal(transform, shifted), glm::equal(transformReference, shiftedGlm));
        check_same(math::equal(transform, shifted, 1e-3F),
                   glm::equal(transformReference, shiftedGlm, 1e-3F));
        check_same(math::not_equal(transform, shifted, 1e-5F),
                   glm::notEqual(transformReference, shiftedGlm, 1e-5F));
    }
}

TEST_CASE("transform chains match GLM", "[math][glm]")
{
    std::mt19937 generator(8080);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 a;
        glm::vec4 b;
        glm::vec4 c;
        const math::Vec4<float> va = draw(generator, -3, 3, a);
        const math::Vec4<float> vb = draw(generator, -3, 3, b);
        const math::Vec4<float> vc = draw(generator, 0.5F, 2, c);
        const math::Vec3<float> va3{va};
        const math::Vec3<float> vc3{vc};
        const glm::vec3 a3{a};
        const glm::vec3 c3{c};
        const math::Vec2<float> va2{va};
        const math::Vec2<float> vc2{vc};
        const glm::vec2 a2{a};
        const glm::vec2 c2{c};

        // The pipe applies T, then R, then S: the matrix S R T, which GLM nests
        // with the step applied first innermost
        const auto chain =
            math::translate(va3) | math::rotate(vb.x(), math::Vec3<float>{vb}) | math::scale(vc3);
        const glm::mat4 reference =
            glm::translate(glm::rotate(glm::scale(glm::mat4{1}, c3), b.x, glm::vec3{b}), a3);
        check_near(chain.matrix(), reference, 1e-5F);

        const auto chain2d = math::translate(va2) | math::rotate(vb.y()) | math::scale(vc2);
        const glm::mat3 reference2d =
            glm::translate(glm::rotate(glm::scale(glm::mat3{1}, c2), b.y), a2);
        check_near(chain2d.matrix(), reference2d, 1e-5F);

        // GLM's shear keeps its point only when the coordinates are equal
        const auto sheared =
            math::shear(math::Vec3<float>{vb.w()}, math::Vec2<float>{va.x(), va.y()},
                        math::Vec2<float>{va.z(), vb.x()}, math::Vec2<float>{vb.y(), vb.z()});
        const glm::mat4 shearReference =
            glm::shear(glm::mat4{1}, glm::vec3{b.w}, glm::vec2{a.x, a.y}, glm::vec2{a.z, b.x},
                       glm::vec2{b.y, b.z});
        check_near(sheared.matrix(), shearReference, 1e-4F);

        // Normals move by GLM's inverse transpose
        const glm::mat3 normalReference = glm::inverseTranspose(glm::mat3{reference});
        check_near(math::Mat4<float>{chain.normal_matrix()}, glm::mat4{normalReference}, 1e-4F);

        const math::Vec3<float> center = va3 + math::Vec3<float>{vb} * 2;
        const glm::vec3 glmCenter      = a3 + glm::vec3{b} * 2.F;
        check_near(math::look_at(va3, center, math::Vec3<float>{0, 1, 0}),
                   glm::lookAtRH(a3, glmCenter, glm::vec3{0, 1, 0}), 1e-5F);
        check_near(math::look_at<math::LeftHanded>(va3, center, math::Vec3<float>{0, 1, 0}),
                   glm::lookAtLH(a3, glmCenter, glm::vec3{0, 1, 0}), 1e-5F);
    }
}

TEST_CASE("projections match GLM in every convention", "[math][glm]")
{
    const float fov = math::radians(55.F);
    const float n   = 0.25F;
    const float f   = 80;
    const float l   = -1.5F;
    const float r   = 2;
    const float bot = -1;
    const float t   = 1.25F;
    const float tol = 1e-6F;

    check_near(math::ortho<math::RightHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::orthoRH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::ortho<math::RightHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::orthoRH_NO(l, r, bot, t, n, f), tol);
    check_near(math::ortho<math::LeftHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::orthoLH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::ortho<math::LeftHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::orthoLH_NO(l, r, bot, t, n, f), tol);
    check_near(math::ortho(l, r, bot, t), glm::ortho(l, r, bot, t), tol);

    check_near(math::frustum<math::RightHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::frustumRH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::frustum<math::RightHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::frustumRH_NO(l, r, bot, t, n, f), tol);
    check_near(math::frustum<math::LeftHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::frustumLH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::frustum<math::LeftHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::frustumLH_NO(l, r, bot, t, n, f), tol);

    check_near(math::perspective<math::RightHanded, math::ZeroToOne>(fov, 1.5F, n, f),
               glm::perspectiveRH_ZO(fov, 1.5F, n, f), tol);
    check_near(math::perspective<math::RightHanded, math::NegativeOneToOne>(fov, 1.5F, n, f),
               glm::perspectiveRH_NO(fov, 1.5F, n, f), tol);
    check_near(math::perspective<math::LeftHanded, math::ZeroToOne>(fov, 1.5F, n, f),
               glm::perspectiveLH_ZO(fov, 1.5F, n, f), tol);
    check_near(math::perspective<math::LeftHanded, math::NegativeOneToOne>(fov, 1.5F, n, f),
               glm::perspectiveLH_NO(fov, 1.5F, n, f), tol);

    check_near(math::perspective_fov<math::RightHanded, math::ZeroToOne>(fov, 640.F, 480, n, f),
               glm::perspectiveFovRH_ZO(fov, 640.F, 480.F, n, f), tol);
    check_near(
        math::perspective_fov<math::RightHanded, math::NegativeOneToOne>(fov, 640.F, 480, n, f),
        glm::perspectiveFovRH_NO(fov, 640.F, 480.F, n, f), tol);
    check_near(math::perspective_fov<math::LeftHanded, math::ZeroToOne>(fov, 640.F, 480, n, f),
               glm::perspectiveFovLH_ZO(fov, 640.F, 480.F, n, f), tol);
    check_near(
        math::perspective_fov<math::LeftHanded, math::NegativeOneToOne>(fov, 640.F, 480, n, f),
        glm::perspectiveFovLH_NO(fov, 640.F, 480.F, n, f), tol);

    check_near(math::infinite_perspective<math::RightHanded, math::ZeroToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveRH_ZO(fov, 1.5F, n), tol);
    check_near(math::infinite_perspective<math::RightHanded, math::NegativeOneToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveRH_NO(fov, 1.5F, n), tol);
    check_near(math::infinite_perspective<math::LeftHanded, math::ZeroToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveLH_ZO(fov, 1.5F, n), tol);
    check_near(math::infinite_perspective<math::LeftHanded, math::NegativeOneToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveLH_NO(fov, 1.5F, n), tol);
    check_near(math::tweaked_infinite_perspective(fov, 1.5F, n),
               glm::tweakedInfinitePerspective(fov, 1.5F, n), tol);
    check_near(math::tweaked_infinite_perspective(fov, 1.5F, n, 1e-3F),
               glm::tweakedInfinitePerspective(fov, 1.5F, n, 1e-3F), tol);

    // Reversed Z is GLM's 0-to-1 depth with the planes swapped
    check_near(math::perspective<math::RightHanded, math::ReversedZ>(fov, 1.5F, n, f),
               glm::perspectiveRH_ZO(fov, 1.5F, f, n), tol);
    check_near(math::ortho<math::LeftHanded, math::ReversedZ>(l, r, bot, t, n, f),
               glm::orthoLH_ZO(l, r, bot, t, f, n), tol);
}

TEST_CASE("project, unProject and pickMatrix match GLM", "[math][glm]")
{
    const math::Mat4<float> model =
        math::look_at(math::Vec3<float>{1, 2, 5}, math::Vec3<float>{}, math::Vec3<float>{0, 1, 0});
    const glm::mat4 glmModel = glm::lookAt(glm::vec3{1, 2, 5}, glm::vec3{}, glm::vec3{0, 1, 0});
    const math::Mat4<float> zo =
        math::perspective<math::RightHanded, math::ZeroToOne>(1.F, 1.5F, 0.5F, 50);
    const glm::mat4 glmZo = glm::perspectiveRH_ZO(1.F, 1.5F, 0.5F, 50.F);
    const math::Mat4<float> no =
        math::perspective<math::RightHanded, math::NegativeOneToOne>(1.F, 1.5F, 0.5F, 50);
    const glm::mat4 glmNo = glm::perspectiveRH_NO(1.F, 1.5F, 0.5F, 50.F);
    const math::Vec4<std::int32_t> viewport{10, 20, 640, 480};
    const glm::ivec4 glmViewport{10, 20, 640, 480};

    const auto check3 = [](const math::Vec3<float>& value, const glm::vec3& reference)
    {
        check_near(math::Vec4<float>{value, 0}, glm::vec4{reference, 0}, 1e-4F);
    };
    const math::Vec3<float> point{0.5F, -0.25F, 1};
    const glm::vec3 glmPoint{0.5F, -0.25F, 1};
    check3(math::project<math::ZeroToOne>(point, model, zo, viewport),
           glm::projectZO(glmPoint, glmModel, glmZo, glmViewport));
    check3(math::project<math::NegativeOneToOne>(point, model, no, viewport),
           glm::projectNO(glmPoint, glmModel, glmNo, glmViewport));

    const math::Vec3<float> window{300, 200, 0.75F};
    const glm::vec3 glmWindow{300, 200, 0.75F};
    check3(math::un_project<math::ZeroToOne>(window, model, zo, viewport),
           glm::unProjectZO(glmWindow, glmModel, glmZo, glmViewport));
    check3(math::un_project<math::NegativeOneToOne>(window, model, no, viewport),
           glm::unProjectNO(glmWindow, glmModel, glmNo, glmViewport));

    check_near(math::pick_matrix(math::Vec2<float>{200, 100}, math::Vec2<float>{20, 10}, viewport),
               glm::pickMatrix(glm::vec2{200, 100}, glm::vec2{20, 10}, glmViewport), 1e-5F);
}

namespace
{
/**
 * @brief Draws a random unit quaternion for aest and GLM.
 * @param[in,out] generator The random generator
 * @param[out] reference The same quaternion for GLM
 * @return The quaternion for aest.
 */
math::Quat<float> draw_rotation(std::mt19937& generator, glm::quat& reference)
{
    std::uniform_real_distribution<float> distribution(-1, 1);
    const glm::vec4 raw{distribution(generator), distribution(generator), distribution(generator),
                        distribution(generator)};
    const glm::vec4 unit = glm::normalize(raw);
    reference            = glm::quat::wxyz(unit.w, unit.x, unit.y, unit.z);
    return math::Quat<float>{unit.w, unit.x, unit.y, unit.z};
}

/**
 * @brief Checks an aest quaternion against a GLM one, coefficient by coefficient.
 * @param[in] value The aest quaternion
 * @param[in] reference The GLM quaternion
 * @param[in] tolerance The largest relative difference allowed, absolute near 0
 */
void check_near(const math::Quat<float>& value, const glm::quat& reference, const float tolerance)
{
    check_near(math::Vec4<float>{value.x(), value.y(), value.z(), value.w()},
               glm::vec4{reference.x, reference.y, reference.z, reference.w}, tolerance);
}
} // namespace

TEST_CASE("quaternions match GLM", "[math][glm]")
{
    const math::Quat<float> q{4, 1, 2, 3};
    const glm::quat reference = glm::quat::wxyz(4, 1, 2, 3);
    CHECK(same_bytes(q, reference));

    std::mt19937 generator(1234);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::quat ga;
        glm::quat gb;
        const math::Quat<float> a = draw_rotation(generator, ga);
        const math::Quat<float> b = draw_rotation(generator, gb);
        glm::vec4 v;
        const math::Vec4<float> vv = draw(generator, -3, 3, v);
        const math::Vec3<float> v3{vv};
        const glm::vec3 g3{v};

        check_near(a * b, ga * gb, 1e-5F);
        check_near(math::Vec4<float>{a * v3, 0}, glm::vec4{ga * g3, 0}, 1e-5F);
        check_near(math::Vec4<float>{math::point(v3) | a, 0}, glm::vec4{ga * g3, 0}, 1e-5F);
        check_near(math::Mat4<float>{a.basis()}, glm::mat4{glm::mat3_cast(ga)}, 1e-5F);
        check_near(a.matrix(), glm::mat4_cast(ga), 1e-5F);
        check_near(math::Quat<float>::from_matrix(a.basis()), glm::quat_cast(glm::mat3_cast(ga)),
                   1e-5F);
        check_near(math::inverse(a), glm::inverse(ga), 1e-5F);
        check_near(math::conjugate(a), glm::conjugate(ga), 0);
        check_near(math::normalize(a * 3.F), glm::normalize(ga * 3.F), 1e-6F);
        CHECK_THAT(math::dot(a, b), WithinRel(glm::dot(ga, gb), 1e-5F) || WithinAbs(0, 1e-6F));
        CHECK_THAT(math::length(a * 2.F), WithinRel(glm::length(ga * 2.F), 1e-6F));
        CHECK_THAT(math::angle(a), WithinRel(glm::angle(ga), 1e-4F) || WithinAbs(0, 1e-4F));
        check_near(math::Vec4<float>{math::axis(a), 0}, glm::vec4{glm::axis(ga), 0}, 1e-4F);

        const float t = (vv.w() + 3) / 6;
        check_near(math::slerp(a, b, t), glm::slerp(ga, gb, t), 1e-4F);
        check_near(math::slerp(a, b, t, 2), glm::slerp(ga, gb, t, 2), 1e-4F);

        // GLM's angleAxis wants a unit axis; aest normalizes it
        const glm::vec3 unitAxis = glm::normalize(g3);
        check_near(math::angle_axis(vv.w(), v3), glm::angleAxis(v.w, unitAxis), 1e-5F);

        const math::Vec3<float> euler{vv.x() * 0.4F, vv.y() * 0.4F, vv.z() * 0.4F};
        const glm::vec3 glmEuler{v.x * 0.4F, v.y * 0.4F, v.z * 0.4F};
        // GLM's quat(vec3) and eulerAngles turn about x, then y, then z
        using math::letters::X;
        using math::letters::Y;
        using math::letters::Z;
        check_near(math::Quat<float>::from_euler<X, Y, Z>(euler.x(), euler.y(), euler.z()),
                   glm::quat{glmEuler}, 1e-5F);
        check_near(math::Vec4<float>{math::euler_angles<X, Y, Z>(a), 0},
                   glm::vec4{glm::eulerAngles(ga), 0}, 1e-4F);

        const math::Vec3<float> look = math::normalize(v3);
        check_near(math::look_rotation(look, math::Vec3<float>{0, 1, 0}),
                   glm::quatLookAtRH(unitAxis, glm::vec3{0, 1, 0}), 1e-4F);
        check_near(math::look_rotation<math::LeftHanded>(look, math::Vec3<float>{0, 1, 0}),
                   glm::quatLookAtLH(unitAxis, glm::vec3{0, 1, 0}), 1e-4F);
    }
}

namespace
{
/**
 * @brief Checks an aest vector against a GLM one, component for component,
 *        exactly.
 * @tparam T The element type of @p value
 * @tparam U The element type of @p reference
 * @param[in] value The aest vector
 * @param[in] reference The GLM vector
 */
template <typename T, typename U>
void check_same(const math::Vec4<T>& value, const glm::vec<4, U>& reference)
{
    for (std::size_t index = 0; index < 4; ++index)
        CHECK(value[index] == reference[static_cast<glm::length_t>(index)]);
}

/**
 * @brief Draws a vector of 4 uniform random integers for aest and GLM.
 * @tparam T The element type
 * @param[in,out] generator The random generator
 * @param[in] low The smallest component
 * @param[in] high The largest component
 * @param[out] reference The same vector for GLM
 * @return The vector for aest.
 */
template <typename T>
math::Vec4<T> draw_integers(std::mt19937& generator,
                            const T low,
                            const T high,
                            glm::vec<4, T>& reference)
{
    std::uniform_int_distribution<std::int64_t> distribution(low, high);
    math::Vec4<T> value;
    for (std::size_t index = 0; index < 4; ++index)
    {
        value[index]                                 = static_cast<T>(distribution(generator));
        reference[static_cast<glm::length_t>(index)] = value[index];
    }
    return value;
}
} // namespace

TEST_CASE("integer functions match GLM", "[math][glm]")
{
    constexpr std::uint32_t MAX = std::numeric_limits<std::uint32_t>::max();
    std::mt19937 generator(4242);
    std::uniform_int_distribution<std::int32_t> offsets(0, 31);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::uvec4 x;
        glm::uvec4 y;
        glm::ivec4 i;
        glm::ivec4 j;
        const math::Vec4<std::uint32_t> vx = draw_integers(generator, 0U, MAX, x);
        const math::Vec4<std::uint32_t> vy = draw_integers(generator, 0U, MAX, y);
        const math::Vec4<std::int32_t> vi  = draw_integers(generator, -(1 << 30), 1 << 30, i);
        const math::Vec4<std::int32_t> vj  = draw_integers(generator, -(1 << 30), 1 << 30, j);
        const std::int32_t offset          = offsets(generator);
        const std::int32_t bits =
            std::uniform_int_distribution<std::int32_t>(0, 32 - offset)(generator);

        math::Vec4<std::uint32_t> carry;
        glm::uvec4 referenceCarry;
        check_same(math::uadd_carry(vx, vy, carry), glm::uaddCarry(x, y, referenceCarry));
        check_same(carry, referenceCarry);
        check_same(math::usub_borrow(vx, vy, carry), glm::usubBorrow(x, y, referenceCarry));
        check_same(carry, referenceCarry);

        math::Vec4<std::uint32_t> msb;
        math::Vec4<std::uint32_t> lsb;
        glm::uvec4 referenceMsb;
        glm::uvec4 referenceLsb;
        math::umul_extended(vx, vy, msb, lsb);
        glm::umulExtended(x, y, referenceMsb, referenceLsb);
        check_same(msb, referenceMsb);
        check_same(lsb, referenceLsb);

        math::Vec4<std::int32_t> signedMsb;
        math::Vec4<std::int32_t> signedLsb;
        glm::ivec4 referenceSignedMsb;
        glm::ivec4 referenceSignedLsb;
        math::imul_extended(vi, vj, signedMsb, signedLsb);
        glm::imulExtended(i, j, referenceSignedMsb, referenceSignedLsb);
        check_same(signedMsb, referenceSignedMsb);
        check_same(signedLsb, referenceSignedLsb);

        // GLM does not sign-extend signed fields, so only unsigned ones compare
        check_same(math::bitfield_extract(vx, offset, bits), glm::bitfieldExtract(x, offset, bits));
        check_same(math::bitfield_insert(vx, vy, offset, bits),
                   glm::bitfieldInsert(x, y, offset, bits));
        // GLM sign-extends while reversing signed values
        check_same(math::bitfield_reverse(vx), glm::bitfieldReverse(x));
        check_same(math::popcount(vx), glm::bitCount(x));
        check_same(math::find_lsb(vx), glm::findLSB(x));
        check_same(math::find_lsb(vi), glm::findLSB(i));
        // GLM's findMSB of a negative value differs from GLSL's
        check_same(math::find_msb(vx), glm::findMSB(x));
        check_same(math::find_msb(math::abs(vi)), glm::findMSB(glm::abs(i)));
    }
}

TEST_CASE("bitfield functions match GLM", "[math][glm]")
{
    constexpr std::uint32_t MAX = std::numeric_limits<std::uint32_t>::max();
    std::mt19937 generator(9001);
    std::uniform_int_distribution<std::int32_t> offsets(0, 31);
    std::uniform_int_distribution<std::uint32_t> words(0, MAX);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::uvec4 x;
        glm::uvec4 counts;
        const math::Vec4<std::uint32_t> vx      = draw_integers(generator, 0U, MAX, x);
        const math::Vec4<std::uint32_t> vcounts = draw_integers(generator, 0U, 32U, counts);
        const std::int32_t first                = offsets(generator);
        const std::int32_t count =
            std::uniform_int_distribution<std::int32_t>(0, 32 - first)(generator);
        // GLM shifts by the width for a rotation of 0
        const std::int32_t shift = std::uniform_int_distribution<std::int32_t>(1, 31)(generator);

        check_same(math::mask(vcounts), glm::mask(counts));
        // GLM's rotations go the other way than their names, and than std::rotl
        check_same(math::rotl(vx, shift), glm::bitfieldRotateRight(x, shift));
        check_same(math::rotr(vx, shift), glm::bitfieldRotateLeft(x, shift));
        check_same(math::bitfield_fill_one(vx, first, count),
                   glm::bitfieldFillOne(x, first, count));
        check_same(math::bitfield_fill_zero(vx, first, count),
                   glm::bitfieldFillZero(x, first, count));

        const std::uint32_t a = words(generator);
        const std::uint32_t b = words(generator);
        const std::uint32_t c = words(generator);
        const std::uint32_t d = words(generator);
        const auto byte       = [](const std::uint32_t word)
        {
            return static_cast<std::uint8_t>(word);
        };
        const auto half = [](const std::uint32_t word)
        {
            return static_cast<std::uint16_t>(word);
        };
        CHECK(math::bitfield_interleave(math::Vec2<std::uint8_t>{byte(a), byte(b)})
              == glm::bitfieldInterleave(byte(a), byte(b)));
        CHECK(math::bitfield_interleave(math::Vec2<std::uint16_t>{half(a), half(b)})
              == glm::bitfieldInterleave(half(a), half(b)));
        CHECK(math::bitfield_interleave(math::Vec2<std::uint32_t>{a, b})
              == glm::bitfieldInterleave(a, b));
        CHECK(math::bitfield_interleave(math::Vec3<std::uint8_t>{byte(a), byte(b), byte(c)})
              == glm::bitfieldInterleave(byte(a), byte(b), byte(c)));
        CHECK(math::bitfield_interleave(math::Vec3<std::uint16_t>{half(a), half(b), half(c)})
              == glm::bitfieldInterleave(half(a), half(b), half(c)));
        // GLM keeps a 22nd bit of the first component in bit 63
        const auto low21 = [](const std::uint32_t word)
        {
            return word & 0x1F'FFFFU;
        };
        CHECK(math::bitfield_interleave(math::Vec3<std::uint32_t>{a, b, c})
              == glm::bitfieldInterleave(low21(a), low21(b), low21(c)));
        CHECK(
            math::bitfield_interleave(math::Vec4<std::uint8_t>{byte(a), byte(b), byte(c), byte(d)})
            == glm::bitfieldInterleave(byte(a), byte(b), byte(c), byte(d)));
        CHECK(
            math::bitfield_interleave(math::Vec4<std::uint16_t>{half(a), half(b), half(c), half(d)})
            == glm::bitfieldInterleave(half(a), half(b), half(c), half(d)));

        const glm::u16vec2 split = glm::bitfieldDeinterleave(a);
        CHECK(math::bitfield_deinterleave(a) == math::Vec2<std::uint16_t>{split.x, split.y});
    }
}

TEST_CASE("rounding functions match GLM", "[math][glm]")
{
    std::mt19937 generator(271828);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        // GLM differs on 0 and on negative floors: see glm.md
        glm::uvec4 x;
        glm::ivec4 i;
        glm::ivec4 m;
        glm::vec4 f;
        glm::vec4 g;
        const math::Vec4<std::uint32_t> vx = draw_integers(generator, 1U, 1U << 30U, x);
        const math::Vec4<std::int32_t> vi  = draw_integers(generator, -(1 << 20), 1 << 20, i);
        const math::Vec4<std::int32_t> vm  = draw_integers(generator, 1, 1000, m);
        const math::Vec4<float> vf         = draw(generator, -100, 100, f);
        const math::Vec4<float> vg         = draw(generator, 0.5F, 10, g);

        check_same(math::has_single_bit(vx), glm::isPowerOfTwo(x));
        check_same(math::has_single_bit(vx & ~(vx - 1U)), glm::isPowerOfTwo(x & ~(x - 1U)));
        check_same(math::bit_ceil(vx), glm::ceilPowerOfTwo(x));
        check_same(math::bit_floor(vx), glm::floorPowerOfTwo(x));
        check_same(math::round_power_of_two(vx), glm::roundPowerOfTwo(x));

        check_same(math::is_multiple(vi, vm), glm::isMultiple(i, m));
        check_same(math::is_multiple(vi * vm, vm), glm::isMultiple(i * m, m));
        check_same(math::ceil_multiple(vi, vm), glm::ceilMultiple(i, m));
        check_same(math::floor_multiple(vi, vm), glm::floorMultiple(i, m));
        // Off the exact multiples, where GLM's floating-point forms are right
        check_near(math::ceil_multiple(vf, vg), glm::ceilMultiple(f, g), 1e-5F);
        check_near(math::floor_multiple(vf, vg), glm::floorMultiple(f, g), 1e-5F);
    }
}

TEST_CASE("reciprocal functions match GLM", "[math][glm]")
{
    std::mt19937 generator(1618);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 angle;
        glm::vec4 large;
        glm::vec4 unit;
        const math::Vec4<float> vangle = draw(generator, 0.1F, 1.4F, angle);
        const math::Vec4<float> vlarge = draw(generator, 1.1F, 8, large);
        const math::Vec4<float> vunit  = draw(generator, 0.1F, 0.9F, unit);

        check_near(math::sec(vangle), glm::sec(angle), 1e-5F);
        check_near(math::csc(vangle), glm::csc(angle), 1e-5F);
        check_near(math::cot(vangle), glm::cot(angle), 1e-5F);
        check_near(math::asec(vlarge), glm::asec(large), 1e-5F);
        check_near(math::acsc(vlarge), glm::acsc(large), 1e-5F);
        check_near(math::acot(vlarge), glm::acot(large), 1e-5F);
        check_near(math::sech(vangle), glm::sech(angle), 1e-5F);
        check_near(math::csch(vangle), glm::csch(angle), 1e-5F);
        check_near(math::coth(vangle), glm::coth(angle), 1e-5F);
        check_near(math::asech(vunit), glm::asech(unit), 1e-5F);
        check_near(math::acsch(vangle), glm::acsch(angle), 1e-5F);
        check_near(math::acoth(vlarge), glm::acoth(large), 1e-5F);
    }
}

namespace
{
/**
 * @brief Checks that aest packs a value at least as close as GLM: GLM's
 *        half and 11-bit floats sometimes round the wrong way.
 * @param[in] value The value packed
 * @param[in] decoded The value aest's packing decodes to
 * @param[in] reference The value GLM's packing decodes to
 */
void check_closer(const float value, const float decoded, const float reference)
{
    if (std::isinf(decoded) || std::isinf(reference))
        CHECK(decoded == reference);
    else
        CHECK(std::abs(decoded - value) <= std::abs(reference - value));
}

/**
 * @brief Checks that two floats are equal, or both NaN.
 * @param[in] value The aest float
 * @param[in] reference The GLM float
 */
void check_same_or_nan(const float value, const float reference)
{
    if (std::isnan(reference))
        CHECK(std::isnan(value));
    else
        CHECK(value == reference);
}
} // namespace

TEST_CASE("packing matches GLM", "[math][glm]")
{
    std::mt19937 generator(65504);
    for (std::int32_t trial = 0; trial < 1000; ++trial)
    {
        glm::vec4 u;
        glm::vec4 n;
        glm::vec4 h;
        glm::vec4 p;
        const math::Vec4<float> vu = draw(generator, -0.2F, 1.2F, u);
        const math::Vec4<float> vn = draw(generator, -1.2F, 1.2F, n);
        const math::Vec4<float> vh = draw(generator, -70000, 70000, h);
        const math::Vec4<float> vp = draw(generator, 0, 1000, p);
        const glm::vec2 u2{u.x, u.y};
        const glm::vec2 n2{n.x, n.y};
        const glm::vec3 u3{u};
        const glm::vec3 p3{p};
        const math::Vec2<float> vu2{vu.x(), vu.y()};
        const math::Vec2<float> vn2{vn.x(), vn.y()};
        const math::Vec3<float> vu3{vu.x(), vu.y(), vu.z()};
        const math::Vec3<float> vp3{vp.x(), vp.y(), vp.z()};

        check_same(math::pack_unorm<std::uint8_t>(vu), glm::packUnorm<std::uint8_t>(u));
        check_same(math::pack_unorm<std::uint16_t>(vu), glm::packUnorm<std::uint16_t>(u));
        check_same(math::pack_snorm<std::int8_t>(vn), glm::packSnorm<std::int8_t>(n));
        check_same(math::pack_snorm<std::int16_t>(vn), glm::packSnorm<std::int16_t>(n));
        const math::Vec4<float> halves       = math::unpack_half(math::pack_half(vh));
        const glm::vec4 referenceHalves      = glm::unpackHalf(glm::packHalf(h));
        const math::Vec4<float> smallHalves  = math::unpack_half(math::pack_half(vu));
        const glm::vec4 referenceSmallHalves = glm::unpackHalf(glm::packHalf(u));
        for (std::size_t index = 0; index < 4; ++index)
        {
            const auto glmIndex = static_cast<glm::length_t>(index);
            check_closer(vh[index], halves[index], referenceHalves[glmIndex]);
            check_closer(vu[index], smallHalves[index], referenceSmallHalves[glmIndex]);
        }

        const glm::u8vec4 bytes = glm::packUnorm<std::uint8_t>(u);
        const math::Vec4<std::uint8_t> vbytes{bytes.x, bytes.y, bytes.z, bytes.w};
        check_near(math::unpack_unorm(vbytes), glm::unpackUnorm<float>(bytes), 1e-6F);
        const glm::i8vec4 signedBytes = glm::packSnorm<std::int8_t>(n);
        const math::Vec4<std::int8_t> vsignedBytes{signedBytes.x, signedBytes.y, signedBytes.z,
                                                   signedBytes.w};
        check_near(math::unpack_snorm(vsignedBytes), glm::unpackSnorm<float>(signedBytes), 1e-6F);

        CHECK(math::pack_unorm4x8(vu) == glm::packUnorm4x8(u));
        CHECK(math::pack_snorm4x8(vn) == glm::packSnorm4x8(n));
        CHECK(math::pack_unorm2x16(vu2) == glm::packUnorm2x16(u2));
        CHECK(math::pack_snorm2x16(vn2) == glm::packSnorm2x16(n2));
        CHECK(math::unpack_half2x16(math::pack_half2x16(math::Vec2<float>{vh.x(), vh.y()}))
              == math::unpack_half(math::pack_half(math::Vec2<float>{vh.x(), vh.y()})));
        const std::uint32_t word = glm::packUnorm4x8(u);
        check_near(math::unpack_unorm4x8(word), glm::unpackUnorm4x8(word), 1e-6F);
        check_near(math::unpack_snorm4x8(word), glm::unpackSnorm4x8(word), 1e-6F);
        const math::Vec2<float> half2  = math::unpack_half2x16(word);
        const glm::vec2 referenceHalf2 = glm::unpackHalf2x16(word);
        check_same_or_nan(half2.x(), referenceHalf2.x);
        check_same_or_nan(half2.y(), referenceHalf2.y);

        CHECK(math::pack_unorm2x4(vu2) == glm::packUnorm2x4(u2));
        CHECK(math::pack_unorm4x4(vu) == glm::packUnorm4x4(u));
        CHECK(math::pack_unorm1x5_1x6_1x5(vu3) == glm::packUnorm1x5_1x6_1x5(u3));
        CHECK(math::pack_unorm3x5_1x1(vu) == glm::packUnorm3x5_1x1(u));
        CHECK(math::pack_unorm2x3_1x2(vu3) == glm::packUnorm2x3_1x2(u3));
        CHECK(math::pack_unorm3x10_1x2(vu) == glm::packUnorm3x10_1x2(u));
        CHECK(math::pack_snorm3x10_1x2(vn) == glm::packSnorm3x10_1x2(n));
        check_near(math::unpack_unorm3x10_1x2(word), glm::unpackUnorm3x10_1x2(word), 1e-6F);
        check_near(math::unpack_snorm3x10_1x2(word), glm::unpackSnorm3x10_1x2(word), 1e-6F);
        const math::Vec4<std::uint32_t> fields = math::unpack_u3x10_1x2(word);
        const glm::uvec4 referenceFields       = glm::unpackU3x10_1x2(word);
        check_same(fields, referenceFields);
        CHECK(math::pack_u3x10_1x2(fields) == glm::packU3x10_1x2(referenceFields));
        const math::Vec4<std::int32_t> signedFields = math::unpack_i3x10_1x2(word);
        const glm::ivec4 referenceSignedFields      = glm::unpackI3x10_1x2(word);
        check_same(signedFields, referenceSignedFields);
        CHECK(math::pack_i3x10_1x2(signedFields) == glm::packI3x10_1x2(referenceSignedFields));

        CHECK(math::pack_f3x9_e1x5(vp3) == glm::packF3x9_E1x5(p3));
        // GLM truncates the mantissas; aest rounds them to nearest even
        const math::Vec3<float> floats  = math::unpack_f2x11_1x10(math::pack_f2x11_1x10(vp3));
        const glm::vec3 referenceFloats = glm::unpackF2x11_1x10(glm::packF2x11_1x10(p3));
        for (std::size_t index = 0; index < 3; ++index)
            check_closer(vp3[index], floats[index],
                         referenceFloats[static_cast<glm::length_t>(index)]);
        const std::uint32_t packedFloats      = glm::packF2x11_1x10(p3);
        const math::Vec3<float> decodedFloats = math::unpack_f2x11_1x10(packedFloats);
        const glm::vec3 glmDecoded            = glm::unpackF2x11_1x10(packedFloats);
        CHECK(std::memcmp(&decodedFloats, &glmDecoded, sizeof decodedFloats) == 0);
        const math::Vec3<float> shared  = math::unpack_f3x9_e1x5(glm::packF3x9_E1x5(p3));
        const glm::vec3 referenceShared = glm::unpackF3x9_E1x5(glm::packF3x9_E1x5(p3));
        CHECK(std::memcmp(&shared, &referenceShared, sizeof shared) == 0);
    }
}

TEST_CASE("noise matches GLM", "[math][glm]")
{
    std::mt19937 generator(289);
    for (std::int32_t trial = 0; trial < 1000; ++trial)
    {
        glm::vec4 p;
        glm::vec4 period;
        const math::Vec4<float> vp      = draw(generator, -50, 50, p);
        const math::Vec4<float> vperiod = math::floor(draw(generator, 1, 16, period));
        period                          = glm::floor(period);
        const glm::vec2 p2{p};
        const glm::vec3 p3{p};
        const glm::vec2 period2{period};
        const glm::vec3 period3{period};
        const math::Vec2<float> vp2{vp.x(), vp.y()};
        const math::Vec3<float> vp3{vp.x(), vp.y(), vp.z()};
        const math::Vec2<float> vperiod2{vperiod.x(), vperiod.y()};
        const math::Vec3<float> vperiod3{vperiod.x(), vperiod.y(), vperiod.z()};

        CHECK(math::perlin(vp2) == glm::perlin(p2));
        CHECK(math::perlin(vp3) == glm::perlin(p3));
        CHECK(math::perlin(vp) == glm::perlin(p));
        CHECK(math::perlin(vp2, vperiod2) == glm::perlin(p2, period2));
        CHECK(math::perlin(vp3, vperiod3) == glm::perlin(p3, period3));
        CHECK(math::perlin(vp, vperiod) == glm::perlin(p, period));
        CHECK(math::simplex(vp2) == glm::simplex(p2));
        CHECK(math::simplex(vp3) == glm::simplex(p3));
        CHECK(math::simplex(vp) == glm::simplex(p));
    }
}

namespace
{
/**
 * @brief Checks one GLM order of Euler angles, named by its matrix product
 *        `A * B * C`, against aest's order `<C, B, A>`, which applies `C`
 *        first and so lists it first.
 * @tparam A The first axis of GLM's name
 * @tparam B The second axis of GLM's name
 * @tparam C The third axis of GLM's name
 * @param[in] build GLM's `eulerAngleABC`
 * @param[in] extract GLM's `extractEulerAngleABC`
 */
template <std::size_t A, std::size_t B, std::size_t C>
void check_euler(glm::mat4 (*build)(const float&, const float&, const float&),
                 void (*extract)(const glm::mat4&, float&, float&, float&))
{
    std::mt19937 generator(static_cast<std::uint32_t>(A * 9 + B * 3 + C));
    std::uniform_real_distribution<float> distribution(-3, 3);
    for (std::int32_t trial = 0; trial < 50; ++trial)
    {
        const float t1            = distribution(generator);
        const float t2            = distribution(generator);
        const float t3            = distribution(generator);
        const glm::mat4 reference = build(t1, t2, t3);
        check_near(math::rotate<C, B, A>(t3, t2, t1).matrix(), reference, 1e-5F);
        check_near(math::Quat<float>::from_euler<C, B, A>(t3, t2, t1).matrix(), reference, 1e-5F);

        float e1 = 0;
        float e2 = 0;
        float e3 = 0;
        extract(reference, e1, e2, e3);
        const math::Vec3<float> found =
            math::euler_angles<C, B, A>(math::rotate<C, B, A>(t3, t2, t1).matrix());
        check_near(math::Vec4<float>{found, 0}, glm::vec4{e3, e2, e1, 0}, 1e-3F);
    }
}
} // namespace

TEST_CASE("Euler angles match GLM in every order", "[math][glm]")
{
    using math::letters::X;
    using math::letters::Y;
    using math::letters::Z;
    check_near(math::rotate<X>(0.7F).matrix(), glm::eulerAngleX(0.7F), 1e-6F);
    check_near(math::rotate<Y>(0.7F).matrix(), glm::eulerAngleY(0.7F), 1e-6F);
    check_near(math::rotate<Z>(0.7F).matrix(), glm::eulerAngleZ(0.7F), 1e-6F);
    check_near(math::rotate<Y, X>(0.7F, -1.2F).matrix(), glm::eulerAngleXY(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<X, Y>(0.7F, -1.2F).matrix(), glm::eulerAngleYX(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Z, X>(0.7F, -1.2F).matrix(), glm::eulerAngleXZ(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<X, Z>(0.7F, -1.2F).matrix(), glm::eulerAngleZX(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Z, Y>(0.7F, -1.2F).matrix(), glm::eulerAngleYZ(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Y, Z>(0.7F, -1.2F).matrix(), glm::eulerAngleZY(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Z, X, Y>(0.3F, 0.7F, -1.2F).matrix(),
               glm::yawPitchRoll(-1.2F, 0.7F, 0.3F), 1e-6F);

    check_euler<X, Y, Z>(glm::eulerAngleXYZ<float>, glm::extractEulerAngleXYZ<float>);
    check_euler<X, Z, Y>(glm::eulerAngleXZY<float>, glm::extractEulerAngleXZY<float>);
    check_euler<Y, X, Z>(glm::eulerAngleYXZ<float>, glm::extractEulerAngleYXZ<float>);
    check_euler<Y, Z, X>(glm::eulerAngleYZX<float>, glm::extractEulerAngleYZX<float>);
    check_euler<Z, X, Y>(glm::eulerAngleZXY<float>, glm::extractEulerAngleZXY<float>);
    check_euler<Z, Y, X>(glm::eulerAngleZYX<float>, glm::extractEulerAngleZYX<float>);
    check_euler<X, Y, X>(glm::eulerAngleXYX<float>, glm::extractEulerAngleXYX<float>);
    check_euler<X, Z, X>(glm::eulerAngleXZX<float>, glm::extractEulerAngleXZX<float>);
    check_euler<Y, X, Y>(glm::eulerAngleYXY<float>, glm::extractEulerAngleYXY<float>);
    check_euler<Y, Z, Y>(glm::eulerAngleYZY<float>, glm::extractEulerAngleYZY<float>);
    check_euler<Z, X, Z>(glm::eulerAngleZXZ<float>, glm::extractEulerAngleZXZ<float>);
    check_euler<Z, Y, Z>(glm::eulerAngleZYZ<float>, glm::extractEulerAngleZYZ<float>);
}

TEST_CASE("intersections and closest points match GLM", "[math][glm]")
{
    std::mt19937 generator(4321);
    std::int32_t triangleHits = 0;
    for (std::int32_t trial = 0; trial < 200; ++trial)
    {
        glm::vec4 o;
        glm::vec4 d;
        glm::vec4 a;
        glm::vec4 b;
        glm::vec4 c;
        const math::Vec3<float> origin{draw(generator, -3, 3, o)};
        const math::Vec3<float> direction =
            math::normalize(math::Vec3<float>{draw(generator, -1, 1, d)});
        const math::Vec3<float> va{draw(generator, -2, 2, a)};
        const math::Vec3<float> vb{draw(generator, -2, 2, b)};
        const math::Vec3<float> vc{draw(generator, -2, 2, c)};
        const glm::vec3 go{o};
        const glm::vec3 gd = glm::normalize(glm::vec3{d});
        const glm::vec3 ga{a};
        const glm::vec3 gb{b};
        const glm::vec3 gc{c};
        const math::Ray<float> ray{origin, direction};
        const math::Line<float> line{origin, direction};

        // Ray and triangle: GLM also reports hits behind the origin
        glm::vec2 barycentric{0};
        float distance = 0;
        const bool glmHit =
            glm::intersectRayTriangle(go, gd, ga, gb, gc, barycentric, distance) && distance >= 0;
        const auto hit = math::intersect(ray, math::Triangle<float>{va, vb, vc});
        CHECK(hit.has_value() == glmHit);
        if (hit && glmHit)
        {
            ++triangleHits;
            CHECK_THAT(hit->distance, WithinRel(distance, 1e-4F) || WithinAbs(distance, 1e-5F));
            check_near(math::Vec4<float>{hit->barycentric, 0, 0}, glm::vec4{barycentric, 0, 0},
                       1e-4F);
        }

        // Line and triangle: GLM packs (t, u, v)
        glm::vec3 position{0};
        const bool glmLine = glm::intersectLineTriangle(go, gd, ga, gb, gc, position);
        const auto lineHit = math::intersect(line, math::Triangle<float>{va, vb, vc});
        CHECK(lineHit.has_value() == glmLine);
        if (lineHit && glmLine)
            check_near(math::Vec4<float>{lineHit->distance, lineHit->barycentric, 0},
                       glm::vec4{position, 0}, 1e-3F);

        // Ray and plane: GLM excludes a hit at the origin, which random
        // points never give
        float planeDistance = 0;
        const bool glmPlane = glm::intersectRayPlane(go, gd, ga, glm::normalize(gb), planeDistance);
        const auto planeHit =
            math::intersect(ray, math::Plane<float>::through(va, math::normalize(vb)));
        CHECK(planeHit.has_value() == glmPlane);
        if (planeHit && glmPlane)
            CHECK_THAT(*planeHit,
                       WithinRel(planeDistance, 1e-4F) || WithinAbs(planeDistance, 1e-4F));

        // Ray and sphere: GLM takes the squared radius
        const float radius   = std::abs(c.w) + 0.5F;
        float sphereDistance = 0;
        const bool glmSphere = glm::intersectRaySphere(go, gd, ga, radius * radius, sphereDistance);
        const auto sphereHit = math::intersect(ray, math::Sphere<float>{va, radius});
        CHECK(sphereHit.has_value() == glmSphere);
        if (sphereHit && glmSphere)
            CHECK_THAT(*sphereHit,
                       WithinRel(sphereDistance, 1e-4F) || WithinAbs(sphereDistance, 1e-4F));

        // Line and sphere: GLM gives the points
        glm::vec3 enter{0};
        glm::vec3 enterNormal{0};
        glm::vec3 leave{0};
        glm::vec3 leaveNormal{0};
        const bool glmCrossing = glm::intersectLineSphere(go, go + gd, ga, radius, enter,
                                                          enterNormal, leave, leaveNormal);
        const auto crossing    = math::intersect(line, math::Sphere<float>{va, radius});
        CHECK(crossing.has_value() == glmCrossing);
        if (crossing && glmCrossing)
        {
            // GLM orders them by the origin's side, aest by t
            const math::Vec3<float> first  = line.at(crossing->entry);
            const math::Vec3<float> second = line.at(crossing->exit);
            const bool sameOrder =
                math::distance(first, math::Vec3<float>{enter.x, enter.y, enter.z})
                < math::distance(second, math::Vec3<float>{enter.x, enter.y, enter.z});
            check_near(math::Vec4<float>{sameOrder ? first : second, 0}, glm::vec4{enter, 0},
                       1e-3F);
            check_near(math::Vec4<float>{sameOrder ? second : first, 0}, glm::vec4{leave, 0},
                       1e-3F);
        }

        check_near(math::Vec4<float>{math::closest_point(math::Segment<float>{va, vb}, origin), 0},
                   glm::vec4{glm::closestPointOnLine(go, ga, gb), 0}, 1e-4F);
        check_near(
            math::Vec4<float>{math::closest_point(math::Segment<float, 2>{math::Vec2<float>{va},
                                                                          math::Vec2<float>{vb}},
                                                  math::Vec2<float>{origin}),
                              0, 0},
            glm::vec4{glm::closestPointOnLine(glm::vec2{go}, glm::vec2{ga}, glm::vec2{gb}), 0, 0},
            1e-4F);
        check_near(math::Vec4<float>{math::triangle_normal(math::Triangle<float>{va, vb, vc}), 0},
                   glm::vec4{glm::triangleNormal(ga, gb, gc), 0}, 1e-4F);
    }
    CHECK(triangleHits > 5);
}

TEST_CASE("angles, rotations and projections match GLM", "[math][glm]")
{
    std::mt19937 generator(5678);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        glm::vec4 r;
        const math::Vec3<float> vx = math::normalize(math::Vec3<float>{draw(generator, -1, 1, x)});
        const math::Vec3<float> vy = math::normalize(math::Vec3<float>{draw(generator, -1, 1, y)});
        const math::Vec3<float> vr{draw(generator, -1, 1, r)};
        const glm::vec3 gx = glm::normalize(glm::vec3{x});
        const glm::vec3 gy = glm::normalize(glm::vec3{y});
        const glm::vec3 gr{r};
        const float t = (r.w + 1) / 2;

        CHECK_THAT(math::angle(vx, vy), WithinAbs(glm::angle(gx, gy), 1e-3F));
        CHECK_THAT(math::oriented_angle(vx, vy, vr),
                   WithinAbs(glm::orientedAngle(gx, gy, gr), 1e-3F));
        const math::Vec2<float> vx2 = math::normalize(math::Vec2<float>{vx});
        const math::Vec2<float> vy2 = math::normalize(math::Vec2<float>{vy});
        CHECK_THAT(math::oriented_angle(vx2, vy2),
                   WithinAbs(glm::orientedAngle(glm::normalize(glm::vec2{gx}),
                                                glm::normalize(glm::vec2{gy})),
                             1e-3F));

        const math::Quat<float> turn = math::rotation(vx, vy);
        const glm::quat glmTurn      = glm::rotation(gx, gy);
        CHECK_THAT(std::abs(math::dot(
                       turn, math::Quat<float>{glmTurn.w, glmTurn.x, glmTurn.y, glmTurn.z})),
                   WithinAbs(1, 1e-4F));

        check_near(math::Vec4<float>{math::slerp(vx, vy, t), 0},
                   glm::vec4{glm::slerp(gx, gy, t), 0}, 1e-4F);
        check_near(math::Vec4<float>{math::proj(vr, vx), 0}, glm::vec4{glm::proj(gr, gx), 0},
                   1e-4F);
        check_near(math::Vec4<float>{math::perp(vr, vx), 0}, glm::vec4{glm::perp(gr, gx), 0},
                   1e-4F);
        check_near(math::Vec4<float>{math::orthonormalize(vr, vx), 0},
                   glm::vec4{glm::orthonormalize(gr, gx), 0}, 1e-3F);

        glm::mat3 glmSkewed;
        math::Mat3<float> skewed;
        fill(generator, skewed, glmSkewed);
        check_near(math::orthonormalize(skewed), glm::orthonormalize(glmSkewed), 1e-3F);

        // Rotations by angles under pi, where the axis is unambiguous
        const float angle                = (t + 0.05F) * 2.8F;
        const glm::mat4 glmRotation      = glm::rotate(glm::mat4{1}, angle, gx);
        const math::Mat4<float> rotation = math::rotate(angle, vx).matrix();
        glm::vec3 glmAxis{0};
        float glmAngle = 0;
        glm::axisAngle(glmRotation, glmAxis, glmAngle);
        const math::AxisAngle<float> found = math::axis_angle(rotation);
        CHECK_THAT(found.angle, WithinAbs(glmAngle, 1e-3F));
        check_near(math::Vec4<float>{found.axis, 0}, glm::vec4{glmAxis, 0}, 1e-3F);

        const glm::mat4 glmFrom =
            glm::translate(glm::mat4{1}, gr) * glm::mat4_cast(glm::rotation(gx, gy));
        const glm::mat4 glmTo =
            glm::translate(glm::mat4{1}, gx) * glm::rotate(glm::mat4{1}, angle, gy);
        const math::Mat4<float> from = (math::rotation(vx, vy) | math::translate(vr)).matrix();
        const math::Mat4<float> to   = (math::rotate(angle, vy) | math::translate(vx)).matrix();
        check_near(math::interpolate(from, to, t), glm::interpolate(glmFrom, glmTo, t), 1e-3F);
    }
}

TEST_CASE("decompose and recompose match GLM", "[math][glm]")
{
    std::mt19937 generator(8765);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::mat4 reference;
        math::Mat4<float> matrix;
        fill(generator, matrix, reference);

        // Half of them affine, the others with a perspective row
        if (trial % 2 == 0)
        {
            matrix    = math::row(matrix, 3, math::Vec4<float>{0, 0, 0, 1});
            reference = glm::row(reference, 3, glm::vec4{0, 0, 0, 1});
        }

        glm::vec3 scale{0};
        glm::quat orientation{1, 0, 0, 0};
        glm::vec3 translation{0};
        glm::vec3 skew{0};
        glm::vec4 perspective{0};
        const bool glmParts =
            glm::decompose(reference, scale, orientation, translation, skew, perspective);
        const auto parts = math::decompose(matrix);
        REQUIRE(parts.has_value() == glmParts);
        if (!parts)
            continue;
        check_near(math::Vec4<float>{parts->translation, 0}, glm::vec4{translation, 0}, 1e-3F);
        check_near(math::Vec4<float>{parts->scale, 0}, glm::vec4{scale, 0}, 1e-3F);
        check_near(math::Vec4<float>{parts->skew, 0}, glm::vec4{skew, 0}, 1e-3F);
        check_near(parts->perspective, perspective, 1e-3F);
        CHECK_THAT(
            std::abs(math::dot(parts->rotation, math::Quat<float>{orientation.w, orientation.x,
                                                                  orientation.y, orientation.z})),
            WithinAbs(1, 1e-3F));

        // GLM's recompose puts its own parts back as aest does
        check_near(parts->matrix(),
                   glm::recompose(scale, orientation, translation, skew, perspective), 1e-3F);
        check_near(parts->matrix(), reference * (1 / reference[3][3]), 1e-3F);
    }
}

TEST_CASE("dual quaternions match GLM", "[math][glm]")
{
    std::mt19937 generator(4321);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::quat ga;
        glm::quat gb;
        const math::Quat<float> qa = draw_rotation(generator, ga);
        const math::Quat<float> qb = draw_rotation(generator, gb);
        glm::vec4 v;
        const math::Vec4<float> vv = draw(generator, -3, 3, v);
        glm::vec4 u;
        const math::Vec4<float> uu = draw(generator, -3, 3, u);
        const math::Vec3<float> ta{vv};
        const math::Vec3<float> tb{uu};

        const math::DualQuat<float> a{qa, ta};
        const math::DualQuat<float> b{qb, tb};
        const glm::dualquat da{ga, glm::vec3{v}};
        const glm::dualquat db{gb, glm::vec3{u}};
        const auto check_dual = [](const math::DualQuat<float>& value,
                                   const glm::dualquat& reference, const float tolerance)
        {
            check_near(value.real, reference.real, tolerance);
            check_near(value.dual, reference.dual, tolerance);
        };

        check_dual(a, da, 1e-5F);
        check_dual(a * b, da * db, 1e-5F);
        check_dual(math::inverse(a), glm::inverse(da), 1e-5F);
        check_dual(math::normalize(a * 3.F), glm::normalize(da * 3.F), 1e-5F);
        check_dual(math::DualQuat<float>{a.columns()}, glm::dualquat_cast(glm::mat2x4_cast(da)),
                   1e-5F);
        check_near(a.columns(), glm::mat2x4_cast(da), 1e-5F);
        check_near(math::Vec4<float>{a * tb, 0}, glm::vec4{da * glm::vec3{u}, 0}, 1e-4F);
        check_near(math::Vec4<float>{math::point(tb) | a, 0}, glm::vec4{da * glm::vec3{u}, 0},
                   1e-4F);
        check_near(a.matrix(), glm::mat4{glm::transpose(glm::mat3x4_cast(da))}, 1e-4F);
        // Either sign is the same transform: compare what they do
        const glm::dualquat fromMatrix = glm::dualquat_cast(glm::mat3x4_cast(da));
        check_near(
            math::Vec4<float>{math::point(tb) | math::DualQuat<float>::from_matrix(a.matrix()), 0},
            glm::vec4{fromMatrix * glm::vec3{u}, 0}, 1e-4F);

        // GLM's lerp is the unnormalized blend of nlerp
        const float t = (vv.w() + 3) / 6;
        check_dual(math::nlerp(a, b, t), glm::normalize(glm::lerp(da, db, t)), 1e-4F);
    }
}

TEST_CASE("splines match GLM", "[math][glm]")
{
    std::mt19937 generator(2468);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 g0;
        glm::vec4 g1;
        glm::vec4 g2;
        glm::vec4 g3;
        const math::Vec4<float> p0 = draw(generator, -3, 3, g0);
        const math::Vec4<float> p1 = draw(generator, -3, 3, g1);
        const math::Vec4<float> p2 = draw(generator, -3, 3, g2);
        const math::Vec4<float> p3 = draw(generator, -3, 3, g3);
        const float t              = (p0.x() + 3) / 6;

        check_near(math::catmull_rom(p0, p1, p2, p3, t), glm::catmullRom(g0, g1, g2, g3, t), 1e-5F);
        check_near(math::hermite(p0, p1, p2, p3, t), glm::hermite(g0, g1, g2, g3, t), 1e-5F);
        check_near(math::cubic(p0, p1, p2, p3, t), glm::cubic(g0, g1, g2, g3, t), 1e-5F);
    }
}

TEST_CASE("component-wise functions, norms and extras match GLM", "[math][glm]")
{
    std::mt19937 generator(1357);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        glm::vec4 z;
        glm::vec4 w;
        const math::Vec4<float> vx = draw(generator, -3, 3, x);
        const math::Vec4<float> vy = draw(generator, -3, 3, y);
        const math::Vec4<float> vz = draw(generator, -3, 3, z);
        const math::Vec4<float> vw = draw(generator, -3, 3, w);
        const math::Vec3<float> v3{vx};
        const glm::vec3 g3{x};

        CHECK_THAT(math::sum(vx), WithinRel(glm::compAdd(x), 1e-5F) || WithinAbs(0, 1e-5F));
        CHECK_THAT(math::product(vx), WithinRel(glm::compMul(x), 1e-5F));
        CHECK(std::ranges::min(vx) == glm::compMin(x));
        CHECK(std::ranges::max(vx) == glm::compMax(x));
        check_near(math::min(vx, vy, vz), glm::min(x, y, z), 0);
        check_near(math::max(vx, vy, vz, vw), glm::max(x, y, z, w), 0);

        CHECK_THAT(math::l1_norm(v3), WithinRel(glm::l1Norm(g3), 1e-6F));
        CHECK_THAT(math::l2_norm(v3), WithinRel(glm::l2Norm(g3), 1e-6F));
        CHECK_THAT(math::lx_norm<2>(v3), WithinRel(glm::lxNorm(g3, 2), 1e-5F));
        CHECK_THAT(math::lx_norm<3>(v3), WithinRel(glm::lxNorm(g3, 3), 1e-5F));
        CHECK_THAT(math::linf_norm(v3), WithinRel(glm::lMaxNorm(g3), 0));
        CHECK_THAT(math::cross(math::Vec2<float>{vx}, math::Vec2<float>{vy}),
                   WithinRel(glm::cross(glm::vec2{x}, glm::vec2{y}), 1e-5F) || WithinAbs(0, 1e-5F));

        // GLM's third polar component is the xz distance of the unit vector
        const math::Vec3<float> polar = math::polar(v3);
        const glm::vec3 glmPolar      = glm::polar(g3);
        CHECK_THAT(polar.x(), WithinAbs(glmPolar.x, 1e-5F));
        CHECK_THAT(polar.y(), WithinAbs(glmPolar.y, 1e-5F));
        check_near(math::Vec4<float>{math::euclidean(math::Vec2<float>{polar}), 0},
                   glm::vec4{glm::euclidean(glm::vec2{glmPolar}), 0}, 1e-5F);

        math::Mat4<float> m4;
        glm::mat4 g4;
        fill(generator, m4, g4);
        check_near(math::adjugate(m4), glm::adjugate(g4), 1e-4F);
        check_near(math::adjugate(math::Mat3<float>{m4}), glm::adjugate(glm::mat3{g4}), 1e-5F);
        check_near(math::adjugate(math::Mat2<float>{m4}), glm::adjugate(glm::mat2{g4}), 0);
        check_near(math::matrix_cross(v3), glm::matrixCross3(g3), 0);
        check_near(math::matrix_cross<4>(v3), glm::matrixCross4(g3), 0);
        check_near(math::diagonal(vx), glm::diagonal4x4(x), 0);
    }
}

TEST_CASE("2D shears, projections and mirrors match GLM", "[math][glm]")
{
    const glm::mat3 identity3{1};
    const glm::mat4 identity4{1};
    check_near((math::shear(math::Vec2<float>{}, 0.5F, 0.F)).matrix(),
               glm::shearX2D(identity3, 0.5F), 0);
    check_near((math::shear(math::Vec2<float>{}, 0.F, -2.F)).matrix(),
               glm::shearY2D(identity3, -2.F), 0);

    // GLM's proj2D takes a 3D normal, and its reflections a distance from the origin
    const math::Vec2<float> n2 = math::normalize(math::Vec2<float>{1, 2});
    const glm::vec2 g2         = glm::normalize(glm::vec2{1, 2});
    check_near(math::flatten(n2).matrix(), glm::proj2D(identity3, glm::vec3{g2, 0}), 1e-6F);
    check_near(math::mirror(n2).matrix(), glm::reflect2D(identity3, g2, 0.F), 1e-6F);

    const math::Vec3<float> n3 = math::normalize(math::Vec3<float>{1, -2, 3});
    const glm::vec3 g3         = glm::normalize(glm::vec3{1, -2, 3});
    check_near(math::flatten(n3).matrix(), glm::proj3D(identity4, g3), 1e-6F);
    check_near(math::mirror(n3).matrix(), glm::reflect3D(identity4, g3, 0.F), 1e-6F);
}
} // namespace aest::math::tests
