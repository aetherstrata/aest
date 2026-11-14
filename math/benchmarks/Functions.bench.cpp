/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Functions.bench.cpp
 * @brief Benchmarks of the GLSL common, exponential and trigonometric
 *        functions on vectors, against GLM.
 *
 * The functions are called unqualified: argument-dependent lookup picks
 * `aest::math` or `glm` from the argument types.
 */

#include "Harness.hpp"

namespace bench
{
namespace
{
/**
 * @brief Times the linear blend of two 4D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_mix(benchmark::State& state)
{
    measure(
        state,
        [](const auto& lhs, const auto& rhs) {
            return mix(lhs, rhs, 0.25F);
        },
        samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the clamp of a 4D vector to a scalar range.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_clamp(benchmark::State& state)
{
    measure(
        state,
        [](const auto& vector) {
            return clamp(vector, 0.75F, 1.5F);
        },
        samples<Backend>().vec4s);
}

/**
 * @brief Times the floor of a 4D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_floor(benchmark::State& state)
{
    measure(
        state,
        [](const auto& vector) {
            return floor(vector);
        },
        samples<Backend>().vec4s);
}

/**
 * @brief Times the square root of a 4D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_sqrt(benchmark::State& state)
{
    measure(
        state,
        [](const auto& vector) {
            return sqrt(vector);
        },
        samples<Backend>().vec4s);
}

/**
 * @brief Times the sine of a 4D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_sin(benchmark::State& state)
{
    measure(
        state,
        [](const auto& vector) {
            return sin(vector);
        },
        samples<Backend>().vec4s);
}
} // namespace

BENCHMARK(vec4_mix<Aest>);
BENCHMARK(vec4_mix<Glm>);
BENCHMARK(vec4_clamp<Aest>);
BENCHMARK(vec4_clamp<Glm>);
BENCHMARK(vec4_floor<Aest>);
BENCHMARK(vec4_floor<Glm>);
BENCHMARK(vec4_sqrt<Aest>);
BENCHMARK(vec4_sqrt<Glm>);
BENCHMARK(vec4_sin<Aest>);
BENCHMARK(vec4_sin<Glm>);
} // namespace bench
