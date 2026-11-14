/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Matrix.bench.cpp
 * @brief Benchmarks of the matrix operators and functions, against GLM.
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
 * @brief Times the product of two 4x4 matrices.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_mul(benchmark::State& state)
{
    measure(
        state,
        [](const auto& lhs, const auto& rhs) {
            return lhs * rhs;
        },
        samples<Backend>().mat4s, samples<Backend>().otherMat4s);
}

/**
 * @brief Times the product of a 4x4 matrix and a 4D column vector.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_mul_vec4(benchmark::State& state)
{
    measure(
        state,
        [](const auto& matrix, const auto& vector) {
            return matrix * vector;
        },
        samples<Backend>().mat4s, samples<Backend>().vec4s);
}

/**
 * @brief Times the transpose of a 4x4 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_transpose(benchmark::State& state)
{
    measure(
        state,
        [](const auto& matrix) {
            return transpose(matrix);
        },
        samples<Backend>().mat4s);
}

/**
 * @brief Times the determinant of a 3x3 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat3_determinant(benchmark::State& state)
{
    measure(
        state,
        [](const auto& matrix) {
            return determinant(matrix);
        },
        samples<Backend>().mat3s);
}

/**
 * @brief Times the inverse of a 3x3 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat3_inverse(benchmark::State& state)
{
    measure(
        state,
        [](const auto& matrix) {
            return inverse(matrix);
        },
        samples<Backend>().mat3s);
}

/**
 * @brief Times the determinant of a 4x4 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_determinant(benchmark::State& state)
{
    measure(
        state,
        [](const auto& matrix) {
            return determinant(matrix);
        },
        samples<Backend>().mat4s);
}

/**
 * @brief Times the inverse of a 4x4 matrix.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_inverse(benchmark::State& state)
{
    measure(
        state,
        [](const auto& matrix) {
            return inverse(matrix);
        },
        samples<Backend>().mat4s);
}

/**
 * @brief Times a view matrix from an eye and a target.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_look_at(benchmark::State& state)
{
    measure(
        state,
        [](const auto& eye, const auto& center) {
            return Backend::look_at(eye, center);
        },
        samples<Backend>().vec3s, samples<Backend>().otherVec3s);
}

/**
 * @brief Times a perspective projection, depth 0 to 1, from the near plane.
 * @tparam Backend `Aest` or `Glm`
 * @param[in,out] state The benchmark state
 */
template <typename Backend>
void mat4_perspective(benchmark::State& state)
{
    measure(
        state,
        [](const auto& vector) {
            return Backend::perspective(vector.x);
        },
        samples<Backend>().vec3s);
}
} // namespace

BENCHMARK(mat4_mul<Aest>);
BENCHMARK(mat4_mul<Glm>);
BENCHMARK(mat4_mul_vec4<Aest>);
BENCHMARK(mat4_mul_vec4<Glm>);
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
BENCHMARK(mat4_look_at<Aest>);
BENCHMARK(mat4_look_at<Glm>);
BENCHMARK(mat4_perspective<Aest>);
BENCHMARK(mat4_perspective<Glm>);
} // namespace bench
