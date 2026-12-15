/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Functions.bench.cpp
 * @brief Benchmarks of the GLSL common, exponential, trigonometric and
 *        geometric functions, the matrix functions and the angle between
 *        vectors, against GLM.
 *
 * The functions are called unqualified: argument-dependent lookup picks
 * `aest::math` or `glm` from the argument types.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Harness.hpp"

#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtx/vector_angle.hpp>

namespace bench
{
namespace
{
/**
 * @brief Times the transpose of a 4x4 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_transpose(benchmark::State& state)
{
    measure(state, [](const auto& matrix)
    {
        return transpose(matrix);
    }, samples<Backend>().mat4s);
}

/**
 * @brief Times the determinant of a 3x3 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat3_determinant(benchmark::State& state)
{
    measure(state, [](const auto& matrix)
    {
        return determinant(matrix);
    }, samples<Backend>().mat3s);
}

/**
 * @brief Times the inverse of a 3x3 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat3_inverse(benchmark::State& state)
{
    measure(state, [](const auto& matrix)
    {
        return inverse(matrix);
    }, samples<Backend>().mat3s);
}

/**
 * @brief Times the determinant of a 4x4 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_determinant(benchmark::State& state)
{
    measure(state, [](const auto& matrix)
    {
        return determinant(matrix);
    }, samples<Backend>().mat4s);
}

/**
 * @brief Times the inverse of a 4x4 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_inverse(benchmark::State& state)
{
    measure(state, [](const auto& matrix)
    {
        return inverse(matrix);
    }, samples<Backend>().mat4s);
}

/**
 * @brief Times the linear blend of two 4D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_lerp(benchmark::State& state)
{
    measure(state, [](const auto& lhs, const auto& rhs)
    {
        if constexpr (std::same_as<Backend, Aest>)
            return lerp(lhs, rhs, 0.25F);
        else
            return mix(lhs, rhs, 0.25F);
    }, samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the clamp of a 4D vector to a scalar range.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_clamp(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        return clamp(vector, 0.75F, 1.5F);
    }, samples<Backend>().vec4s);
}

/**
 * @brief Times the floor of a 4D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_floor(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        return floor(vector);
    }, samples<Backend>().vec4s);
}

/**
 * @brief Times the square root of a 4D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_sqrt(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        return sqrt(vector);
    }, samples<Backend>().vec4s);
}

/**
 * @brief Times the sine of a 4D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_sin(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        return sin(vector);
    }, samples<Backend>().vec4s);
}

/**
 * @brief Times the dot product of two 4D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_dot(benchmark::State& state)
{
    measure(state, [](const auto& lhs, const auto& rhs)
    {
        return dot(lhs, rhs);
    }, samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the cross product of two 3D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_cross(benchmark::State& state)
{
    measure(state, [](const auto& lhs, const auto& rhs)
    {
        return cross(lhs, rhs);
    }, samples<Backend>().vec3s, samples<Backend>().otherVec3s);
}

/**
 * @brief Times the normalization of a 3D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_normalize(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        return normalize(vector);
    }, samples<Backend>().vec3s);
}

/**
 * @brief Times the reflection of a 3D vector off another.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_reflect(benchmark::State& state)
{
    measure(state, [](const auto& incident, const auto& normal)
    {
        return reflect(incident, normal);
    }, samples<Backend>().vec3s, samples<Backend>().otherVec3s);
}

/** @brief Times the angle between two directions, aest. @param[in,out] state The benchmark state */
void angle_between_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& x, const math::Vec3<float>& y)
    {
        return math::angle(x, y);
    }, aest_directions(), aest_other_directions());
}

/** @brief Times the angle between two directions, GLM. @param[in,out] state The benchmark state */
void angle_between_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& x, const glm::vec3& y)
    {
        return glm::angle(x, y);
    }, glm_directions(), glm_other_directions());
}

/** @brief Times slerp between two directions, aest. @param[in,out] state The benchmark state */
void vec3_slerp_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& x, const math::Vec3<float>& y)
    {
        return math::slerp(x, y, 0.3F);
    }, aest_directions(), aest_other_directions());
}

/** @brief Times slerp between two directions, GLM. @param[in,out] state The benchmark state */
void vec3_slerp_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& x, const glm::vec3& y)
    {
        return glm::slerp(x, y, 0.3F);
    }, glm_directions(), glm_other_directions());
}
} // namespace

BENCHMARK(mat4_transpose<Aest>);
BENCHMARK(mat4_transpose<Glm>);
BENCHMARK(mat3_determinant<Aest>);
BENCHMARK(mat3_determinant<Glm>);
BENCHMARK(mat3_inverse<Aest>);
BENCHMARK(mat3_inverse<Glm>);
BENCHMARK(mat4_determinant<Aest>);
BENCHMARK(mat4_determinant<Glm>);
BENCHMARK(mat4_inverse<Aest>);
BENCHMARK(mat4_inverse<Glm>);
BENCHMARK(vec4_lerp<Aest>);
BENCHMARK(vec4_lerp<Glm>);
BENCHMARK(vec4_clamp<Aest>);
BENCHMARK(vec4_clamp<Glm>);
BENCHMARK(vec4_floor<Aest>);
BENCHMARK(vec4_floor<Glm>);
BENCHMARK(vec4_sqrt<Aest>);
BENCHMARK(vec4_sqrt<Glm>);
BENCHMARK(vec4_sin<Aest>);
BENCHMARK(vec4_sin<Glm>);
BENCHMARK(vec4_dot<Aest>);
BENCHMARK(vec4_dot<Glm>);
BENCHMARK(vec3_cross<Aest>);
BENCHMARK(vec3_cross<Glm>);
BENCHMARK(vec3_normalize<Aest>);
BENCHMARK(vec3_normalize<Glm>);
BENCHMARK(vec3_reflect<Aest>);
BENCHMARK(vec3_reflect<Glm>);
BENCHMARK(angle_between_aest);
BENCHMARK(angle_between_glm);
BENCHMARK(vec3_slerp_aest);
BENCHMARK(vec3_slerp_glm);
} // namespace bench
