/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Geometric.bench.cpp
 * @brief Benchmarks of the GLSL geometric functions, against GLM.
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
 * @brief Times the dot product of two 4D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec4_dot(benchmark::State& state)
{
    measure(
        state,
        [](const auto& lhs, const auto& rhs) {
            return dot(lhs, rhs);
        },
        samples<Backend>().vec4s, samples<Backend>().otherVec4s);
}

/**
 * @brief Times the cross product of two 3D vectors.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_cross(benchmark::State& state)
{
    measure(
        state,
        [](const auto& lhs, const auto& rhs) {
            return cross(lhs, rhs);
        },
        samples<Backend>().vec3s, samples<Backend>().otherVec3s);
}

/**
 * @brief Times the normalization of a 3D vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_normalize(benchmark::State& state)
{
    measure(
        state,
        [](const auto& vector) {
            return normalize(vector);
        },
        samples<Backend>().vec3s);
}

/**
 * @brief Times the reflection of a 3D vector off another.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_reflect(benchmark::State& state)
{
    measure(
        state,
        [](const auto& incident, const auto& normal) {
            return reflect(incident, normal);
        },
        samples<Backend>().vec3s, samples<Backend>().otherVec3s);
}
} // namespace

BENCHMARK(vec4_dot<Aest>);
BENCHMARK(vec4_dot<Glm>);
BENCHMARK(vec3_cross<Aest>);
BENCHMARK(vec3_cross<Glm>);
BENCHMARK(vec3_normalize<Aest>);
BENCHMARK(vec3_normalize<Glm>);
BENCHMARK(vec3_reflect<Aest>);
BENCHMARK(vec3_reflect<Glm>);
} // namespace bench
