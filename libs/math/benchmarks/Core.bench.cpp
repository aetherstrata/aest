/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Core.bench.cpp
 * @brief Benchmarks of the vector operators, swizzles and iteration, and the
 *        matrix products, against GLM.
 */

#include "Harness.hpp"

namespace bench
{
namespace
{
/**
 * @brief Times the sum of two 4D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_add(benchmark::State& state)
{
    measure(state, [](const auto& lhs, const auto& rhs)
    {
        return lhs + rhs;
    }, samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the componentwise product of two 4D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_mul(benchmark::State& state)
{
    measure(state, [](const auto& lhs, const auto& rhs)
    {
        return lhs * rhs;
    }, samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the product of a 4D vector and a scalar.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_scale(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        return vector * 2.F;
    }, samples<Backend>().vec4s);
}

/**
 * @brief Times a multiply-add chain on 4D vectors, `a * b + a`.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_mul_add(benchmark::State& state)
{
    measure(state, [](const auto& lhs, const auto& rhs)
    {
        return lhs * rhs + lhs;
    }, samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the swizzle `zyx` of a 3D vector, into a copy.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_swizzle(benchmark::State& state)
{
    measure(state, &Backend::reverse, samples<Backend>().vec3s);
}

/**
 * @brief Times summing the components of a 4D vector by index.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_sum_indexed(benchmark::State& state)
{
    measure(state, [](const auto& vector)
    {
        float sum = 0;
        for (std::int32_t index = 0; index < 4; ++index)
            sum += vector[index];
        return sum;
    }, samples<Backend>().vec4s);
}

/** @brief Times summing the components of a 4D vector with ranged-for, aest.
 * @param[in,out] state The benchmark state */
void vec4_sum_ranged(benchmark::State& state)
{
    measure(state, [](const math::Vec4<float>& vector)
    {
        float sum = 0;
        for (const float component : vector)
            sum += component;
        return sum;
    }, samples<Aest>().vec4s);
}

/**
 * @brief Times squaring the components of a 4D vector in place, by index.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_square_indexed(benchmark::State& state)
{
    measure(state, [](auto vector)
    {
        for (std::int32_t index = 0; index < 4; ++index)
            vector[index] *= vector[index];
        return vector;
    }, samples<Backend>().vec4s);
}

/** @brief Times squaring the components of a 4D vector in place with
 * ranged-for, aest. @param[in,out] state The benchmark state */
void vec4_square_ranged(benchmark::State& state)
{
    measure(state, [](math::Vec4<float> vector)
    {
        for (float& component : vector)
            component *= component;
        return vector;
    }, samples<Aest>().vec4s);
}

/**
 * @brief Times the product of two 4x4 matrices.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_mul(benchmark::State& state)
{
    measure(state, [](const auto& lhs, const auto& rhs)
    {
        return lhs * rhs;
    }, samples<Backend>().mat4s, samples<Backend>().otherMat4s);
}

/**
 * @brief Times the product of a 4x4 matrix and a 4D column vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_mul_vec4(benchmark::State& state)
{
    measure(state, [](const auto& matrix, const auto& vector)
    {
        return matrix * vector;
    }, samples<Backend>().mat4s, samples<Backend>().vec4s);
}
} // namespace

BENCHMARK(vec4_add<Aest>);
BENCHMARK(vec4_add<Glm>);
BENCHMARK(vec4_mul<Aest>);
BENCHMARK(vec4_mul<Glm>);
BENCHMARK(vec4_scale<Aest>);
BENCHMARK(vec4_scale<Glm>);
BENCHMARK(vec4_mul_add<Aest>);
BENCHMARK(vec4_mul_add<Glm>);
BENCHMARK(vec3_swizzle<Aest>);
BENCHMARK(vec3_swizzle<Glm>);
BENCHMARK(vec4_sum_indexed<Aest>);
BENCHMARK(vec4_sum_ranged);
BENCHMARK(vec4_sum_indexed<Glm>);
BENCHMARK(vec4_square_indexed<Aest>);
BENCHMARK(vec4_square_ranged);
BENCHMARK(vec4_square_indexed<Glm>);
BENCHMARK(mat4_mul<Aest>);
BENCHMARK(mat4_mul<Glm>);
BENCHMARK(mat4_mul_vec4<Aest>);
BENCHMARK(mat4_mul_vec4<Glm>);
} // namespace bench
