/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Quaternion.bench.cpp
 * @brief Benchmarks of quaternions against GLM: the product, rotating a
 *        vector, slerp, and the conversions to and from a matrix.
 */

#include "Harness.hpp"

#include <glm/gtc/quaternion.hpp>

namespace bench
{
namespace
{
/**
 * @brief The shared random unit quaternions, for aest.
 * @return The pool, built on first use from the 4D samples.
 */
const std::vector<math::Quatf>& aest_rotations()
{
    static const std::vector<math::Quatf> pool = [] {
        std::vector<math::Quatf> result;
        for (const math::Vec4f& v : samples<Aest>().vec4s)
            result.push_back(math::normalize(math::Quatf{v.w, v.x, v.y, v.z}));
        return result;
    }();
    return pool;
}

/**
 * @brief The same unit quaternions, for GLM.
 * @return The pool, built on first use from the 4D samples.
 */
const std::vector<glm::quat>& glm_rotations()
{
    static const std::vector<glm::quat> pool = [] {
        std::vector<glm::quat> result;
        for (const glm::vec4& v : samples<Glm>().vec4s)
            result.push_back(glm::normalize(glm::quat::wxyz(v.w, v.x, v.y, v.z)));
        return result;
    }();
    return pool;
}

/**
 * @brief The second pool of rotations, for aest: the first one shifted.
 * @return The pool.
 */
const std::vector<math::Quatf>& aest_other_rotations()
{
    static const std::vector<math::Quatf> pool = [] {
        std::vector<math::Quatf> result = aest_rotations();
        std::ranges::rotate(result, result.begin() + 1);
        return result;
    }();
    return pool;
}

/**
 * @brief The second pool of rotations, for GLM: the first one shifted.
 * @return The pool.
 */
const std::vector<glm::quat>& glm_other_rotations()
{
    static const std::vector<glm::quat> pool = [] {
        std::vector<glm::quat> result = glm_rotations();
        std::ranges::rotate(result, result.begin() + 1);
        return result;
    }();
    return pool;
}

/** @brief Times the product of two quaternions, aest. @param[in,out] state The benchmark state */
void quat_mul_aest(benchmark::State& state)
{
    measure(state, std::multiplies{}, aest_rotations(), aest_other_rotations());
}

/** @brief Times the product of two quaternions, GLM. @param[in,out] state The benchmark state */
void quat_mul_glm(benchmark::State& state)
{
    measure(state, std::multiplies{}, glm_rotations(), glm_other_rotations());
}

/** @brief Times rotating a vector, aest `q * v`. @param[in,out] state The benchmark state */
void quat_rotate_aest(benchmark::State& state)
{
    measure(state, std::multiplies{}, aest_rotations(), samples<Aest>().vec3s);
}

/** @brief Times rotating a point through the pipeline, aest. @param[in,out] state The benchmark
 * state */
void quat_rotate_pipeline(benchmark::State& state)
{
    measure(
        state,
        [](const math::Quatf& q, const math::Vec3f& p) {
            return math::point(p) | q;
        },
        aest_rotations(), samples<Aest>().vec3s);
}

/** @brief Times rotating a vector, GLM `q * v`. @param[in,out] state The benchmark state */
void quat_rotate_glm(benchmark::State& state)
{
    measure(state, std::multiplies{}, glm_rotations(), samples<Glm>().vec3s);
}

/** @brief Times slerp halfway, aest. @param[in,out] state The benchmark state */
void quat_slerp_aest(benchmark::State& state)
{
    measure(
        state,
        [](const math::Quatf& a, const math::Quatf& b) {
            return math::slerp(a, b, 0.3F);
        },
        aest_rotations(), aest_other_rotations());
}

/** @brief Times slerp halfway, GLM. @param[in,out] state The benchmark state */
void quat_slerp_glm(benchmark::State& state)
{
    measure(
        state,
        [](const glm::quat& a, const glm::quat& b) {
            return glm::slerp(a, b, 0.3F);
        },
        glm_rotations(), glm_other_rotations());
}

/** @brief Times the conversion to a 3x3 matrix, aest. @param[in,out] state The benchmark state */
void quat_to_matrix_aest(benchmark::State& state)
{
    measure(
        state,
        [](const math::Quatf& q) {
            return q.basis();
        },
        aest_rotations());
}

/** @brief Times the conversion to a 3x3 matrix, GLM. @param[in,out] state The benchmark state */
void quat_to_matrix_glm(benchmark::State& state)
{
    measure(
        state,
        [](const glm::quat& q) {
            return glm::mat3_cast(q);
        },
        glm_rotations());
}

/** @brief Times the conversion back from a 3x3 matrix, aest. @param[in,out] state The benchmark
 * state */
void quat_from_matrix_aest(benchmark::State& state)
{
    measure(
        state,
        [](const math::Quatf& q) {
            return math::Quatf::from_matrix(q.basis());
        },
        aest_rotations());
}

/** @brief Times the conversion back from a 3x3 matrix, GLM. @param[in,out] state The benchmark
 * state */
void quat_from_matrix_glm(benchmark::State& state)
{
    measure(
        state,
        [](const glm::quat& q) {
            return glm::quat_cast(glm::mat3_cast(q));
        },
        glm_rotations());
}
} // namespace

BENCHMARK(quat_mul_aest);
BENCHMARK(quat_mul_glm);
BENCHMARK(quat_rotate_aest);
BENCHMARK(quat_rotate_pipeline);
BENCHMARK(quat_rotate_glm);
BENCHMARK(quat_slerp_aest);
BENCHMARK(quat_slerp_glm);
BENCHMARK(quat_to_matrix_aest);
BENCHMARK(quat_to_matrix_glm);
BENCHMARK(quat_from_matrix_aest);
BENCHMARK(quat_from_matrix_glm);
} // namespace bench
