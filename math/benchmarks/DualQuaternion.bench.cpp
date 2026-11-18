/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file DualQuaternion.bench.cpp
 * @brief Benchmarks of dual quaternions and splines against GLM: the
 *        product, moving a point, the blend, and the Catmull-Rom spline.
 */

#include "Harness.hpp"

#define GLM_ENABLE_EXPERIMENTAL
// GLM's dual quaternions call length2() without including it
#include <glm/gtx/dual_quaternion.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/spline.hpp>

namespace bench
{
namespace
{
/**
 * @brief The shared random rigid transforms, for aest.
 * @param[in] shift How far to rotate the pool, for a second operand
 * @return The pool of rotations from the 4D samples, translated by the 3D ones.
 */
std::vector<math::DualQuat<float>> aest_rigid(const std::size_t shift)
{
    std::vector<math::DualQuat<float>> result;
    const auto& samples = bench::samples<Aest>();
    for (const auto [v, t] : std::views::zip(samples.vec4s, samples.vec3s))
        result.emplace_back(math::normalize(math::Quat<float>{v.w(), v.x(), v.y(), v.z()}), t);
    std::ranges::rotate(result, result.begin() + static_cast<std::ptrdiff_t>(shift));
    return result;
}

/**
 * @brief The same rigid transforms, for GLM.
 * @param[in] shift How far to rotate the pool, for a second operand
 * @return The pool.
 */
std::vector<glm::dualquat> glm_rigid(const std::size_t shift)
{
    std::vector<glm::dualquat> result;
    const auto& samples = bench::samples<Glm>();
    for (const auto [v, t] : std::views::zip(samples.vec4s, samples.vec3s))
        result.emplace_back(glm::normalize(glm::quat::wxyz(v.w, v.x, v.y, v.z)), t);
    std::ranges::rotate(result, result.begin() + static_cast<std::ptrdiff_t>(shift));
    return result;
}

/** @brief The first pool, for aest. @return The pool. */
const std::vector<math::DualQuat<float>>& aest_transforms()
{
    static const std::vector<math::DualQuat<float>> pool = aest_rigid(0);
    return pool;
}

/** @brief The second pool, for aest. @return The pool. */
const std::vector<math::DualQuat<float>>& aest_other_transforms()
{
    static const std::vector<math::DualQuat<float>> pool = aest_rigid(1);
    return pool;
}

/** @brief The first pool, for GLM. @return The pool. */
const std::vector<glm::dualquat>& glm_transforms()
{
    static const std::vector<glm::dualquat> pool = glm_rigid(0);
    return pool;
}

/** @brief The second pool, for GLM. @return The pool. */
const std::vector<glm::dualquat>& glm_other_transforms()
{
    static const std::vector<glm::dualquat> pool = glm_rigid(1);
    return pool;
}

/** @brief Times the product of two dual quaternions, aest. @param[in,out] state The benchmark state
 */
void dualquat_mul_aest(benchmark::State& state)
{
    measure(state, std::multiplies{}, aest_transforms(), aest_other_transforms());
}

/** @brief Times the product of two dual quaternions, GLM. @param[in,out] state The benchmark state
 */
void dualquat_mul_glm(benchmark::State& state)
{
    measure(state, std::multiplies{}, glm_transforms(), glm_other_transforms());
}

/** @brief Times moving a point through the pipeline, aest. @param[in,out] state The benchmark state
 */
void dualquat_point_aest(benchmark::State& state)
{
    measure(state, [](const math::DualQuat<float>& dq, const math::Vec3<float>& p)
    {
        return math::point(p) | dq;
    }, aest_transforms(), samples<Aest>().vec3s);
}

/** @brief Times moving a point, GLM `dq * v`. @param[in,out] state The benchmark state */
void dualquat_point_glm(benchmark::State& state)
{
    measure(state, std::multiplies{}, glm_transforms(), samples<Glm>().vec3s);
}

/** @brief Times the normalized blend, aest nlerp(). @param[in,out] state The benchmark state */
void dualquat_blend_aest(benchmark::State& state)
{
    measure(state, [](const math::DualQuat<float>& a, const math::DualQuat<float>& b)
    {
        return math::nlerp(a, b, 0.3F);
    }, aest_transforms(), aest_other_transforms());
}

/** @brief Times the normalized blend, GLM `normalize(lerp())`. @param[in,out] state The benchmark
 * state */
void dualquat_blend_glm(benchmark::State& state)
{
    measure(state, [](const glm::dualquat& a, const glm::dualquat& b)
    {
        return glm::normalize(glm::lerp(a, b, 0.3F));
    }, glm_transforms(), glm_other_transforms());
}

/** @brief Times the 4x4 matrix of a dual quaternion, aest. @param[in,out] state The benchmark state
 */
void dualquat_matrix_aest(benchmark::State& state)
{
    measure(state, [](const math::DualQuat<float>& dq)
    {
        return dq.matrix();
    }, aest_transforms());
}

/** @brief Times the 3x4 matrix of a dual quaternion, GLM. @param[in,out] state The benchmark state
 */
void dualquat_matrix_glm(benchmark::State& state)
{
    measure(state, [](const glm::dualquat& dq)
    {
        return glm::mat3x4_cast(dq);
    }, glm_transforms());
}

/**
 * @brief Times a Catmull-Rom point on 3D vectors.
 * @tparam B The backend
 * @param[in,out] state The benchmark state
 */
template <typename B>
void vec3_catmull_rom(benchmark::State& state)
{
    const auto& points = samples<B>().vec3s;
    measure(state, [](const typename B::Vec3& p0, const typename B::Vec3& p1)
    {
        if constexpr (std::same_as<B, Aest>)
            return math::catmull_rom(p0, p1, p0 * 2.F, p1 * 2.F, 0.3F);
        else
            return glm::catmullRom(p0, p1, p0 * 2.F, p1 * 2.F, 0.3F);
    }, points, points);
}
} // namespace

BENCHMARK(dualquat_mul_aest);
BENCHMARK(dualquat_mul_glm);
BENCHMARK(dualquat_point_aest);
BENCHMARK(dualquat_point_glm);
BENCHMARK(dualquat_blend_aest);
BENCHMARK(dualquat_blend_glm);
BENCHMARK(dualquat_matrix_aest);
BENCHMARK(dualquat_matrix_glm);
BENCHMARK(vec3_catmull_rom<Aest>);
BENCHMARK(vec3_catmull_rom<Glm>);
} // namespace bench
