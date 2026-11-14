/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Vector.bench.cpp
 * @brief Benchmarks of the vector operators and swizzles, against GLM.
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
    measure(
        state,
        [](const auto& lhs, const auto& rhs) {
            return lhs + rhs;
        },
        samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the componentwise product of two 4D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_mul(benchmark::State& state)
{
    measure(
        state,
        [](const auto& lhs, const auto& rhs) {
            return lhs * rhs;
        },
        samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the product of a 4D vector and a scalar.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_scale(benchmark::State& state)
{
    measure(
        state,
        [](const auto& vector) {
            return vector * 2.F;
        },
        samples<Backend>().vec4s);
}

/**
 * @brief Times a multiply-add chain on 4D vectors, `a * b + a`.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_mul_add(benchmark::State& state)
{
    measure(
        state,
        [](const auto& lhs, const auto& rhs) {
            return lhs * rhs + lhs;
        },
        samples<Backend>().vec4s, samples<Backend>().otherVec4s);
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
} // namespace bench
