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

#include <glm/gtc/noise.hpp>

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
 * @brief Times classic Perlin noise at a 3D position.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_perlin(benchmark::State& state)
{
    measure(state, [](const auto& position)
    {
        return perlin(position);
    }, samples<Backend>().vec3s);
}

/**
 * @brief Times simplex noise at a 3D position.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void vec3_simplex(benchmark::State& state)
{
    measure(state, [](const auto& position)
    {
        return simplex(position);
    }, samples<Backend>().vec3s);
}
} // namespace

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
BENCHMARK(vec3_perlin<Aest>);
BENCHMARK(vec3_perlin<Glm>);
BENCHMARK(vec3_simplex<Aest>);
BENCHMARK(vec3_simplex<Glm>);
} // namespace bench
