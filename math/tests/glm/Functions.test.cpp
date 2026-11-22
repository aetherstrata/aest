/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Functions.test.cpp
 * @brief Tests that the GLSL and GLM functions on scalars, vectors and
 *        matrices match GLM.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Glm.hpp"

#include <glm/ext/matrix_relational.hpp>
#include <glm/ext/scalar_integer.hpp>
#include <glm/ext/scalar_relational.hpp>
#include <glm/ext/scalar_ulp.hpp>
#include <glm/ext/vector_integer.hpp>
#include <glm/ext/vector_relational.hpp>
#include <glm/gtc/bitfield.hpp>
#include <glm/gtc/epsilon.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/packing.hpp>
#include <glm/gtc/reciprocal.hpp>
#include <glm/gtc/round.hpp>
#include <glm/gtx/component_wise.hpp>
#include <glm/gtx/extended_min_max.hpp>
#include <glm/gtx/exterior_product.hpp>
#include <glm/gtx/matrix_cross_product.hpp>
#include <glm/gtx/matrix_operation.hpp>
#include <glm/gtx/norm.hpp>
#include <glm/gtx/orthonormalize.hpp>
#include <glm/gtx/perpendicular.hpp>
#include <glm/gtx/polar_coordinates.hpp>
#include <glm/gtx/projection.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtx/vector_angle.hpp>

namespace aest::math::tests
{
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
        const math::Mat3 inverted         = math::inverse(matrix);
        const glm::mat3 referenceInverted = glm::inverse(reference);
        for (std::size_t column = 0; column < 3; ++column)
            for (std::size_t row = 0; row < 3; ++row)
                CHECK_THAT(inverted(row, column),
                           WithinRel(referenceInverted[static_cast<glm::length_t>(column)]
                                                      [static_cast<glm::length_t>(row)],
                                     1e-3F));
    }
}

TEST_CASE("common functions match GLM", "[math][glm]")
{
    std::mt19937 generator(2024);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        glm::vec4 a;
        const math::Vec4 vx = draw(generator, -8, 8, x);
        const math::Vec4 vy = draw(generator, 0.5F, 4, y);
        const math::Vec4 va = draw(generator, 0, 1, a);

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
        const math::Vec4 vx = draw(generator, 0.01F, 10, x);
        const math::Vec4 vy = draw(generator, -3, 3, y);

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
        const math::Vec4 vangle = draw(generator, -6, 6, angle);
        const math::Vec4 vunit  = draw(generator, -0.99F, 0.99F, unit);
        const math::Vec4 vlarge = draw(generator, 1, 8, large);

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

TEST_CASE("geometric functions match GLM", "[math][glm]")
{
    std::mt19937 generator(1618);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        const math::Vec4 vx = draw(generator, -4, 4, x);
        const math::Vec4 vy = draw(generator, -4, 4, y);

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

        const math::Vec4 normal   = math::normalize(vy);
        const glm::vec4 glmNormal = glm::normalize(y);
        const math::Vec4 unit     = math::normalize(vx);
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
        const math::Vec4 vx = draw(generator, -2, 2, x);
        const math::Vec4 vy = draw(generator, -2, 2, y);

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
        const math::Vec4 vtranslation = draw(generator, -5, 5, translation);
        math::Mat4<float> transform{linear};
        transform[3] = math::Vec4<float>{math::Vec3<float>{vtranslation}, 1};
        glm::mat4 transformReference{linearReference};
        transformReference[3] = glm::vec4{glm::vec3{translation}, 1};
        check_near(math::affine_inverse(transform), glm::affineInverse(transformReference), 1e-3F);

        glm::vec4 x;
        const math::Vec4 vx = draw(generator, -2, 2, x);
        check_near(math::outer_product(vx, math::Vec3<float>{vtranslation}),
                   glm::outerProduct(x, glm::vec3{translation}), 0);
        check_near(math::hadamard_product(transform, transform),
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
        const math::Vec4 vx       = draw_integers(generator, 0U, MAX, x);
        const math::Vec4 vy       = draw_integers(generator, 0U, MAX, y);
        const math::Vec4 vi       = draw_integers(generator, -(1 << 30), 1 << 30, i);
        const math::Vec4 vj       = draw_integers(generator, -(1 << 30), 1 << 30, j);
        const std::int32_t offset = offsets(generator);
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
        const math::Vec4 vx      = draw_integers(generator, 0U, MAX, x);
        const math::Vec4 vcounts = draw_integers(generator, 0U, 32U, counts);
        const std::int32_t first = offsets(generator);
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
        const math::Vec4 vx = draw_integers(generator, 1U, 1U << 30U, x);
        const math::Vec4 vi = draw_integers(generator, -(1 << 20), 1 << 20, i);
        const math::Vec4 vm = draw_integers(generator, 1, 1000, m);
        const math::Vec4 vf = draw(generator, -100, 100, f);
        const math::Vec4 vg = draw(generator, 0.5F, 10, g);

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
        const math::Vec4 vangle = draw(generator, 0.1F, 1.4F, angle);
        const math::Vec4 vlarge = draw(generator, 1.1F, 8, large);
        const math::Vec4 vunit  = draw(generator, 0.1F, 0.9F, unit);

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

TEST_CASE("packing matches GLM", "[math][glm]")
{
    std::mt19937 generator(65504);
    for (std::int32_t trial = 0; trial < 1000; ++trial)
    {
        glm::vec4 u;
        glm::vec4 n;
        glm::vec4 h;
        glm::vec4 p;
        const math::Vec4 vu = draw(generator, -0.2F, 1.2F, u);
        const math::Vec4 vn = draw(generator, -1.2F, 1.2F, n);
        const math::Vec4 vh = draw(generator, -70000, 70000, h);
        const math::Vec4 vp = draw(generator, 0, 1000, p);
        const glm::vec2 u2{u.x, u.y};
        const glm::vec2 n2{n.x, n.y};
        const glm::vec3 u3{u};
        const glm::vec3 p3{p};
        const math::Vec2 vu2{vu.x(), vu.y()};
        const math::Vec2 vn2{vn.x(), vn.y()};
        const math::Vec3 vu3{vu.x(), vu.y(), vu.z()};
        const math::Vec3 vp3{vp.x(), vp.y(), vp.z()};

        check_same(math::pack_unorm<std::uint8_t>(vu), glm::packUnorm<std::uint8_t>(u));
        check_same(math::pack_unorm<std::uint16_t>(vu), glm::packUnorm<std::uint16_t>(u));
        check_same(math::pack_snorm<std::int8_t>(vn), glm::packSnorm<std::int8_t>(n));
        check_same(math::pack_snorm<std::int16_t>(vn), glm::packSnorm<std::int16_t>(n));
        const math::Vec4 halves              = math::unpack_half(math::pack_half(vh));
        const glm::vec4 referenceHalves      = glm::unpackHalf(glm::packHalf(h));
        const math::Vec4 smallHalves         = math::unpack_half(math::pack_half(vu));
        const glm::vec4 referenceSmallHalves = glm::unpackHalf(glm::packHalf(u));
        for (std::size_t index = 0; index < 4; ++index)
        {
            const auto glmIndex = static_cast<glm::length_t>(index);
            check_closer(vh[index], halves[index], referenceHalves[glmIndex]);
            check_closer(vu[index], smallHalves[index], referenceSmallHalves[glmIndex]);
        }

        const glm::u8vec4 bytes = glm::packUnorm<std::uint8_t>(u);
        const math::Vec4 vbytes{bytes.x, bytes.y, bytes.z, bytes.w};
        check_near(math::unpack_unorm(vbytes), glm::unpackUnorm<float>(bytes), 1e-6F);
        const glm::i8vec4 signedBytes = glm::packSnorm<std::int8_t>(n);
        const math::Vec4 vsignedBytes{signedBytes.x, signedBytes.y, signedBytes.z, signedBytes.w};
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
        const math::Vec2 half2         = math::unpack_half2x16(word);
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
        const math::Vec4 fields          = math::unpack_u3x10_1x2(word);
        const glm::uvec4 referenceFields = glm::unpackU3x10_1x2(word);
        check_same(fields, referenceFields);
        CHECK(math::pack_u3x10_1x2(fields) == glm::packU3x10_1x2(referenceFields));
        const math::Vec4 signedFields          = math::unpack_i3x10_1x2(word);
        const glm::ivec4 referenceSignedFields = glm::unpackI3x10_1x2(word);
        check_same(signedFields, referenceSignedFields);
        CHECK(math::pack_i3x10_1x2(signedFields) == glm::packI3x10_1x2(referenceSignedFields));

        CHECK(math::pack_f3x9_e1x5(vp3) == glm::packF3x9_E1x5(p3));
        // GLM truncates the mantissas; aest rounds them to nearest even
        const math::Vec3 floats         = math::unpack_f2x11_1x10(math::pack_f2x11_1x10(vp3));
        const glm::vec3 referenceFloats = glm::unpackF2x11_1x10(glm::packF2x11_1x10(p3));
        for (std::size_t index = 0; index < 3; ++index)
            check_closer(vp3[index], floats[index],
                         referenceFloats[static_cast<glm::length_t>(index)]);
        const std::uint32_t packedFloats = glm::packF2x11_1x10(p3);
        const math::Vec3 decodedFloats   = math::unpack_f2x11_1x10(packedFloats);
        const glm::vec3 glmDecoded       = glm::unpackF2x11_1x10(packedFloats);
        CHECK(std::memcmp(&decodedFloats, &glmDecoded, sizeof decodedFloats) == 0);
        const math::Vec3 shared         = math::unpack_f3x9_e1x5(glm::packF3x9_E1x5(p3));
        const glm::vec3 referenceShared = glm::unpackF3x9_E1x5(glm::packF3x9_E1x5(p3));
        CHECK(std::memcmp(&shared, &referenceShared, sizeof shared) == 0);
    }
}

TEST_CASE("angles, slerp, projections and orthonormal bases match GLM", "[math][glm]")
{
    std::mt19937 generator(5678);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        glm::vec4 r;
        const math::Vec3 vx = math::normalize(math::Vec3<float>{draw(generator, -1, 1, x)});
        const math::Vec3 vy = math::normalize(math::Vec3<float>{draw(generator, -1, 1, y)});
        const math::Vec3<float> vr{draw(generator, -1, 1, r)};
        const glm::vec3 gx = glm::normalize(glm::vec3{x});
        const glm::vec3 gy = glm::normalize(glm::vec3{y});
        const glm::vec3 gr{r};
        const float t = (r.w + 1) / 2;

        CHECK_THAT(math::angle(vx, vy), WithinAbs(glm::angle(gx, gy), 1e-3F));
        CHECK_THAT(math::oriented_angle(vx, vy, vr),
                   WithinAbs(glm::orientedAngle(gx, gy, gr), 1e-3F));
        const math::Vec2 vx2 = math::normalize(math::Vec2<float>{vx});
        const math::Vec2 vy2 = math::normalize(math::Vec2<float>{vy});
        CHECK_THAT(math::oriented_angle(vx2, vy2),
                   WithinAbs(glm::orientedAngle(glm::normalize(glm::vec2{gx}),
                                                glm::normalize(glm::vec2{gy})),
                             1e-3F));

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
        const math::Vec4 vx = draw(generator, -3, 3, x);
        const math::Vec4 vy = draw(generator, -3, 3, y);
        const math::Vec4 vz = draw(generator, -3, 3, z);
        const math::Vec4 vw = draw(generator, -3, 3, w);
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
} // namespace aest::math::tests
