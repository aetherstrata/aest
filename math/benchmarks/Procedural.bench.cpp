/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Procedural.bench.cpp
 * @brief Benchmarks of Perlin and simplex noise, against GLM.
 */

#include "Harness.hpp"

#include <glm/gtc/noise.hpp>

namespace bench
{
namespace
{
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

BENCHMARK(vec3_perlin<Aest>);
BENCHMARK(vec3_perlin<Glm>);
BENCHMARK(vec3_simplex<Aest>);
BENCHMARK(vec3_simplex<Glm>);
} // namespace bench
