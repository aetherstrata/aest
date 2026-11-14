/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Transform.bench.cpp
 * @brief Benchmarks of the transform pipeline against GLM's matrices: a
 *        point through a chain, building and folding a chain, inverting one,
 *        and moving a normal.
 *
 * The angle and axis come from the inputs, so the compiler cannot fold the
 * rotation's sine and cosine away.
 */

#include "Harness.hpp"

#include <glm/gtc/matrix_inverse.hpp>

namespace bench
{
namespace
{
using math::Vec3f;

constexpr float ANGLE = 0.7F; ///< The angle of the prebuilt transforms.

/**
 * @brief The aest model: move, turn about @p axis, scale.
 * @param[in] offset The translation
 * @param[in] axis The axis, whose x is also the angle
 * @return The chain.
 */
auto aest_model(const Vec3f& offset, const Vec3f& axis)
{
    return math::translate(offset) | math::rotate(axis.x, axis) | math::scale(Vec3f{2, 1.5F, 0.5F});
}

/**
 * @brief The same model as a GLM matrix.
 * @param[in] offset The translation
 * @param[in] axis The axis, whose x is also the angle
 * @return The matrix.
 */
glm::mat4 glm_model(const glm::vec3& offset, const glm::vec3& axis)
{
    return glm::translate(
        glm::rotate(glm::scale(glm::mat4{1}, glm::vec3{2, 1.5F, 0.5F}), axis.x, axis), offset);
}

/**
 * @brief Times a point through a prebuilt chain.
 * @param[in,out] state The benchmark state
 */
void point_through_chain(benchmark::State& state)
{
    const auto model = aest_model(Vec3f{0.5F, -1, 2}, Vec3f{ANGLE, 1, 0.2F});
    benchmark::DoNotOptimize(&model);
    measure(
        state,
        [&model](const Vec3f& p) {
            return math::point(p) | model;
        },
        samples<Aest>().vec3s);
}

/**
 * @brief Times a point through the chain folded to a matrix.
 * @param[in,out] state The benchmark state
 */
void point_through_folded(benchmark::State& state)
{
    const math::Mat4f model = aest_model(Vec3f{0.5F, -1, 2}, Vec3f{ANGLE, 1, 0.2F}).matrix();
    benchmark::DoNotOptimize(&model);
    measure(
        state,
        [&model](const Vec3f& p) {
            return Vec3f{model * math::Vec4f{p, 1}};
        },
        samples<Aest>().vec3s);
}

/**
 * @brief Times a point through a GLM matrix.
 * @param[in,out] state The benchmark state
 */
void point_through_glm(benchmark::State& state)
{
    const glm::mat4 model = glm_model(glm::vec3{0.5F, -1, 2}, glm::vec3{ANGLE, 1, 0.2F});
    benchmark::DoNotOptimize(&model);
    measure(
        state,
        [&model](const glm::vec3& p) {
            return glm::vec3{model * glm::vec4{p, 1}};
        },
        samples<Glm>().vec3s);
}

/**
 * @brief Times building a chain and folding it to a matrix.
 * @param[in,out] state The benchmark state
 */
void build_chain(benchmark::State& state)
{
    measure(
        state,
        [](const Vec3f& offset, const Vec3f& axis) {
            return aest_model(offset, axis).matrix();
        },
        samples<Aest>().vec3s, samples<Aest>().otherVec3s);
}

/**
 * @brief Times building the same matrix with GLM.
 * @param[in,out] state The benchmark state
 */
void build_glm(benchmark::State& state)
{
    measure(state, glm_model, samples<Glm>().vec3s, samples<Glm>().otherVec3s);
}

/**
 * @brief Times building a chain, inverting it exactly, and folding the inverse.
 * @param[in,out] state The benchmark state
 */
void inverse_chain(benchmark::State& state)
{
    measure(
        state,
        [](const Vec3f& offset, const Vec3f& axis) {
            return math::inverse(aest_model(offset, axis)).matrix();
        },
        samples<Aest>().vec3s, samples<Aest>().otherVec3s);
}

/**
 * @brief Times building the folded matrix and its general 4x4 inverse.
 * @param[in,out] state The benchmark state
 */
void inverse_folded(benchmark::State& state)
{
    measure(
        state,
        [](const Vec3f& offset, const Vec3f& axis) {
            return math::inverse(aest_model(offset, axis).matrix());
        },
        samples<Aest>().vec3s, samples<Aest>().otherVec3s);
}

/**
 * @brief Times building the GLM matrix and its 4x4 inverse.
 * @param[in,out] state The benchmark state
 */
void inverse_glm(benchmark::State& state)
{
    measure(
        state,
        [](const glm::vec3& offset, const glm::vec3& axis) {
            return glm::inverse(glm_model(offset, axis));
        },
        samples<Glm>().vec3s, samples<Glm>().otherVec3s);
}

/**
 * @brief Times building a chain and its normal matrix.
 * @param[in,out] state The benchmark state
 */
void normal_matrix_chain(benchmark::State& state)
{
    measure(
        state,
        [](const Vec3f& offset, const Vec3f& axis) {
            return aest_model(offset, axis).normal_matrix();
        },
        samples<Aest>().vec3s, samples<Aest>().otherVec3s);
}

/**
 * @brief Times building the GLM matrix and its normal matrix.
 * @param[in,out] state The benchmark state
 */
void normal_matrix_glm(benchmark::State& state)
{
    measure(
        state,
        [](const glm::vec3& offset, const glm::vec3& axis) {
            return glm::inverseTranspose(glm::mat3{glm_model(offset, axis)});
        },
        samples<Glm>().vec3s, samples<Glm>().otherVec3s);
}
} // namespace

BENCHMARK(point_through_chain);
BENCHMARK(point_through_folded);
BENCHMARK(point_through_glm);
BENCHMARK(build_chain);
BENCHMARK(build_glm);
BENCHMARK(inverse_chain);
BENCHMARK(inverse_folded);
BENCHMARK(inverse_glm);
BENCHMARK(normal_matrix_chain);
BENCHMARK(normal_matrix_glm);
} // namespace bench
