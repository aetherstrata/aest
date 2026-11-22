/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Transform.bench.cpp
 * @brief Benchmarks of the transform pipeline against GLM's matrices: a
 *        point through a chain, building and folding a chain, inverting one,
 *        moving a normal, the view and projection matrices, and decomposition.
 *
 * The angle and axis come from the inputs, so the compiler cannot fold the
 * rotation's sine and cosine away.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Harness.hpp"

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtx/matrix_decompose.hpp>

namespace bench
{
namespace
{
using math::Vec3;

constexpr float ANGLE = 0.7F; ///< The angle of the prebuilt transforms.

/**
 * @brief Times a view matrix from an eye and a target.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_look_at(benchmark::State& state)
{
    measure(state, [](const auto& eye, const auto& center)
    {
        return Backend::look_at(eye, center);
    }, samples<Backend>().vec3s, samples<Backend>().otherVec3s);
}

/**
 * @brief Times a perspective projection, depth 0 to 1, from the near plane.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_perspective(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        if constexpr (std::same_as<Backend, Aest>)
            return Backend::perspective(vector.x());
        else
            return Backend::perspective(vector.x);
    }, samples<Backend>().vec3s);
}

/**
 * @brief Model matrices, scale, then rotation, then translation, for aest.
 * @return The pool.
 */
const std::vector<math::Mat4<float>>& aest_models()
{
    static const std::vector<math::Mat4<float>> pool = []
    {
        std::vector<math::Mat4<float>> result;
        const auto& s = samples<Aest>();
        for (std::size_t index = 0; index < SAMPLE_COUNT; ++index)
            result.push_back((math::scale(s.otherVec3s[index]) | math::rotate(1.F, s.vec3s[index])
                              | math::translate(s.vec3s[index]))
                                 .matrix());
        return result;
    }();
    return pool;
}

/**
 * @brief The same model matrices, for GLM.
 * @return The pool.
 */
const std::vector<glm::mat4>& glm_models()
{
    static const std::vector<glm::mat4> pool = []
    {
        std::vector<glm::mat4> result;
        const auto& s = samples<Glm>();
        for (std::size_t index = 0; index < SAMPLE_COUNT; ++index)
            result.push_back(glm::scale(glm::rotate(glm::translate(glm::mat4{1}, s.vec3s[index]),
                                                    1.F, glm::normalize(s.vec3s[index])),
                                        s.otherVec3s[index]));
        return result;
    }();
    return pool;
}

/** @brief Times taking a model matrix apart, aest. @param[in,out] state The benchmark state */
void decompose_aest(benchmark::State& state)
{
    measure(state, [](const math::Mat4<float>& m)
    {
        return math::decompose(m);
    }, aest_models());
}

/** @brief Times taking a model matrix apart, GLM. @param[in,out] state The benchmark state */
void decompose_glm(benchmark::State& state)
{
    measure(state, [](const glm::mat4& m)
    {
        glm::vec3 scale{0};
        glm::quat orientation{1, 0, 0, 0};
        glm::vec3 translation{0};
        glm::vec3 skew{0};
        glm::vec4 perspective{0};
        glm::decompose(m, scale, orientation, translation, skew, perspective);
        return orientation;
    }, glm_models());
}

/**
 * @brief The aest model: move, turn about @p axis, scale.
 * @param[in] offset The translation
 * @param[in] axis The axis, whose x is also the angle
 * @return The chain.
 */
auto aest_model(const Vec3<float>& offset, const Vec3<float>& axis)
{
    return math::translate(offset) | math::rotate(axis.x(), axis)
         | math::scale(Vec3<float>{2, 1.5F, 0.5F});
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
    const auto model = aest_model(Vec3<float>{0.5F, -1, 2}, Vec3<float>{ANGLE, 1, 0.2F});
    benchmark::DoNotOptimize(&model);
    measure(state, [&model](const Vec3<float>& p)
    {
        return math::point(p) | model;
    }, samples<Aest>().vec3s);
}

/**
 * @brief Times a point through the chain folded to a matrix.
 * @param[in,out] state The benchmark state
 */
void point_through_folded(benchmark::State& state)
{
    const math::Mat4 model =
        aest_model(Vec3<float>{0.5F, -1, 2}, Vec3<float>{ANGLE, 1, 0.2F}).matrix();
    benchmark::DoNotOptimize(&model);
    measure(state, [&model](const Vec3<float>& p)
    {
        return Vec3<float>{model * math::Vec4<float>{p, 1}};
    }, samples<Aest>().vec3s);
}

/**
 * @brief Times a point through a GLM matrix.
 * @param[in,out] state The benchmark state
 */
void point_through_glm(benchmark::State& state)
{
    const glm::mat4 model = glm_model(glm::vec3{0.5F, -1, 2}, glm::vec3{ANGLE, 1, 0.2F});
    benchmark::DoNotOptimize(&model);
    measure(state, [&model](const glm::vec3& p)
    {
        return glm::vec3{model * glm::vec4{p, 1}};
    }, samples<Glm>().vec3s);
}

/**
 * @brief Times building a chain and folding it to a matrix.
 * @param[in,out] state The benchmark state
 */
void build_chain(benchmark::State& state)
{
    measure(state, [](const Vec3<float>& offset, const Vec3<float>& axis)
    {
        return aest_model(offset, axis).matrix();
    }, samples<Aest>().vec3s, samples<Aest>().otherVec3s);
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
    measure(state, [](const Vec3<float>& offset, const Vec3<float>& axis)
    {
        return math::inverse(aest_model(offset, axis)).matrix();
    }, samples<Aest>().vec3s, samples<Aest>().otherVec3s);
}

/**
 * @brief Times building the folded matrix and its general 4x4 inverse.
 * @param[in,out] state The benchmark state
 */
void inverse_folded(benchmark::State& state)
{
    measure(state, [](const Vec3<float>& offset, const Vec3<float>& axis)
    {
        return math::inverse(aest_model(offset, axis).matrix());
    }, samples<Aest>().vec3s, samples<Aest>().otherVec3s);
}

/**
 * @brief Times building the GLM matrix and its 4x4 inverse.
 * @param[in,out] state The benchmark state
 */
void inverse_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& offset, const glm::vec3& axis)
    {
        return glm::inverse(glm_model(offset, axis));
    }, samples<Glm>().vec3s, samples<Glm>().otherVec3s);
}

/**
 * @brief Times building a chain and its normal matrix.
 * @param[in,out] state The benchmark state
 */
void normal_matrix_chain(benchmark::State& state)
{
    measure(state, [](const Vec3<float>& offset, const Vec3<float>& axis)
    {
        return aest_model(offset, axis).normal_matrix();
    }, samples<Aest>().vec3s, samples<Aest>().otherVec3s);
}

/**
 * @brief Times building the GLM matrix and its normal matrix.
 * @param[in,out] state The benchmark state
 */
void normal_matrix_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& offset, const glm::vec3& axis)
    {
        return glm::inverseTranspose(glm::mat3{glm_model(offset, axis)});
    }, samples<Glm>().vec3s, samples<Glm>().otherVec3s);
}
} // namespace

BENCHMARK(mat4_look_at<Aest>);
BENCHMARK(mat4_look_at<Glm>);
BENCHMARK(mat4_perspective<Aest>);
BENCHMARK(mat4_perspective<Glm>);
BENCHMARK(decompose_aest);
BENCHMARK(decompose_glm);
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
