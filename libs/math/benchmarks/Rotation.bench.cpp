/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Rotation.bench.cpp
 * @brief Benchmarks of quaternions, dual quaternions, Euler angles and the
 *        rotation between two directions, against GLM.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Harness.hpp"

#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/dual_quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>
// GLM's dual quaternions call length2() without including it
#include <glm/gtx/quaternion.hpp>

namespace bench
{
namespace
{
using math::letters::X;
using math::letters::Y;
using math::letters::Z;

/**
 * @brief Rotation matrices from the Euler angles of the samples, for aest.
 * @return The pool.
 */
const std::vector<math::Mat4<float>>& aest_rotation_matrices()
{
    static const std::vector<math::Mat4<float>> pool = []
    {
        std::vector<math::Mat4<float>> result;
        for (const math::Vec3<float>& v : samples<Aest>().vec3s)
            result.push_back(math::rotate<Y, X, Z>(v.x(), v.y(), v.z()).matrix());
        return result;
    }();
    return pool;
}

/**
 * @brief The same rotation matrices, for GLM.
 * @return The pool.
 */
const std::vector<glm::mat4>& glm_rotation_matrices()
{
    static const std::vector<glm::mat4> pool = []
    {
        std::vector<glm::mat4> result;
        for (const glm::vec3& v : samples<Glm>().vec3s)
            result.push_back(glm::eulerAngleZXY(v.z, v.y, v.x));
        return result;
    }();
    return pool;
}

/** @brief Times rotate<Y, X, Z> to a 4x4 matrix, aest. @param[in,out] state The benchmark state */
void euler_rotate_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& v)
    {
        return math::rotate<Y, X, Z>(v.x(), v.y(), v.z()).matrix();
    }, samples<Aest>().vec3s);
}

/** @brief Times the same matrix, GLM `eulerAngleZXY`. @param[in,out] state The benchmark state */
void euler_rotate_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& v)
    {
        return glm::eulerAngleZXY(v.z, v.y, v.x);
    }, samples<Glm>().vec3s);
}

/** @brief Times euler_angles<Y, X, Z>, aest. @param[in,out] state The benchmark state */
void euler_extract_aest(benchmark::State& state)
{
    measure(state, [](const math::Mat4<float>& m)
    {
        return math::euler_angles<Y, X, Z>(m);
    }, aest_rotation_matrices());
}

/** @brief Times the same angles, GLM `extractEulerAngleZXY`. @param[in,out] state The benchmark
 * state */
void euler_extract_glm(benchmark::State& state)
{
    measure(state, [](const glm::mat4& m)
    {
        glm::vec3 angles{0};
        glm::extractEulerAngleZXY(m, angles.z, angles.y, angles.x);
        return angles;
    }, glm_rotation_matrices());
}

/** @brief Times the rotation between two directions, aest. @param[in,out] state The benchmark
 * state */
void between_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& from, const math::Vec3<float>& to)
    {
        return math::Quat<float>::between(from, to);
    }, aest_directions(), aest_other_directions());
}

/** @brief Times the rotation between two directions, GLM. @param[in,out] state The benchmark
 * state */
void between_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& from, const glm::vec3& to)
    {
        return glm::rotation(from, to);
    }, glm_directions(), glm_other_directions());
}

/**
 * @brief Times the rotation matrix between two directions, aest: rotate(from, to).
 * @param[in,out] state The benchmark state
 */
void between_matrix_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& from, const math::Vec3<float>& to)
    {
        return math::rotate(from, to).basis;
    }, aest_directions(), aest_other_directions());
}

/**
 * @brief Times the same matrix through the quaternion, aest: `Quat::between(from, to).basis()`.
 * @param[in,out] state The benchmark state
 */
void between_quat_matrix_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& from, const math::Vec3<float>& to)
    {
        return math::Quat<float>::between(from, to).basis();
    }, aest_directions(), aest_other_directions());
}

/**
 * @brief Times the same matrix, GLM: `mat3_cast(rotation(from, to))`.
 * @param[in,out] state The benchmark state
 */
void between_matrix_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& from, const glm::vec3& to)
    {
        return glm::mat3_cast(glm::rotation(from, to));
    }, glm_directions(), glm_other_directions());
}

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
 * @brief The shared random unit quaternions, for aest.
 * @return The pool, built on first use from the 4D samples.
 */
const std::vector<math::Quat<float>>& aest_rotations()
{
    static const std::vector<math::Quat<float>> pool = []
    {
        std::vector<math::Quat<float>> result;
        for (const math::Vec4<float>& v : samples<Aest>().vec4s)
            result.push_back(math::normalize(math::Quat<float>{v.w(), v.x(), v.y(), v.z()}));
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
    static const std::vector<glm::quat> pool = []
    {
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
const std::vector<math::Quat<float>>& aest_other_rotations()
{
    static const std::vector<math::Quat<float>> pool = []
    {
        std::vector<math::Quat<float>> result = aest_rotations();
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
    static const std::vector<glm::quat> pool = []
    {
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
    measure(state, [](const math::Quat<float>& q, const math::Vec3<float>& p)
    {
        return math::point(p) | q;
    }, aest_rotations(), samples<Aest>().vec3s);
}

/** @brief Times rotating a vector, GLM `q * v`. @param[in,out] state The benchmark state */
void quat_rotate_glm(benchmark::State& state)
{
    measure(state, std::multiplies{}, glm_rotations(), samples<Glm>().vec3s);
}

/** @brief Times slerp halfway, aest. @param[in,out] state The benchmark state */
void quat_slerp_aest(benchmark::State& state)
{
    measure(state, [](const math::Quat<float>& a, const math::Quat<float>& b)
    {
        return math::slerp(a, b, 0.3F);
    }, aest_rotations(), aest_other_rotations());
}

/** @brief Times slerp halfway, GLM. @param[in,out] state The benchmark state */
void quat_slerp_glm(benchmark::State& state)
{
    measure(state, [](const glm::quat& a, const glm::quat& b)
    {
        return glm::slerp(a, b, 0.3F);
    }, glm_rotations(), glm_other_rotations());
}

/** @brief Times slerp with an extra spin, aest. @param[in,out] state The benchmark state */
void quat_slerp_spin_aest(benchmark::State& state)
{
    measure(state, [](const math::Quat<float>& a, const math::Quat<float>& b)
    {
        return math::slerp(a, b, 0.3F, 1);
    }, aest_rotations(), aest_other_rotations());
}

/** @brief Times slerp with an extra spin, GLM. @param[in,out] state The benchmark state */
void quat_slerp_spin_glm(benchmark::State& state)
{
    measure(state, [](const glm::quat& a, const glm::quat& b)
    {
        return glm::slerp(a, b, 0.3F, 1);
    }, glm_rotations(), glm_other_rotations());
}

/** @brief Times the conversion to a 3x3 matrix, aest. @param[in,out] state The benchmark state */
void quat_to_matrix_aest(benchmark::State& state)
{
    measure(state, [](const math::Quat<float>& q)
    {
        return q.basis();
    }, aest_rotations());
}

/** @brief Times the conversion to a 3x3 matrix, GLM. @param[in,out] state The benchmark state */
void quat_to_matrix_glm(benchmark::State& state)
{
    measure(state, [](const glm::quat& q)
    {
        return glm::mat3_cast(q);
    }, glm_rotations());
}

/** @brief Times the conversion back from a 3x3 matrix, aest. @param[in,out] state The benchmark
 * state */
void quat_from_matrix_aest(benchmark::State& state)
{
    measure(state, [](const math::Quat<float>& q)
    {
        return math::Quat<float>::from_matrix(q.basis());
    }, aest_rotations());
}

/** @brief Times the conversion back from a 3x3 matrix, GLM. @param[in,out] state The benchmark
 * state */
void quat_from_matrix_glm(benchmark::State& state)
{
    measure(state, [](const glm::quat& q)
    {
        return glm::quat_cast(glm::mat3_cast(q));
    }, glm_rotations());
}
} // namespace

BENCHMARK(euler_rotate_aest);
BENCHMARK(euler_rotate_glm);
BENCHMARK(euler_extract_aest);
BENCHMARK(euler_extract_glm);
BENCHMARK(between_aest);
BENCHMARK(between_glm);
BENCHMARK(between_matrix_aest);
BENCHMARK(between_quat_matrix_aest);
BENCHMARK(between_matrix_glm);
BENCHMARK(dualquat_mul_aest);
BENCHMARK(dualquat_mul_glm);
BENCHMARK(dualquat_point_aest);
BENCHMARK(dualquat_point_glm);
BENCHMARK(dualquat_blend_aest);
BENCHMARK(dualquat_blend_glm);
BENCHMARK(dualquat_matrix_aest);
BENCHMARK(dualquat_matrix_glm);
BENCHMARK(quat_mul_aest);
BENCHMARK(quat_mul_glm);
BENCHMARK(quat_rotate_aest);
BENCHMARK(quat_rotate_pipeline);
BENCHMARK(quat_rotate_glm);
BENCHMARK(quat_slerp_aest);
BENCHMARK(quat_slerp_glm);
BENCHMARK(quat_slerp_spin_aest);
BENCHMARK(quat_slerp_spin_glm);
BENCHMARK(quat_to_matrix_aest);
BENCHMARK(quat_to_matrix_glm);
BENCHMARK(quat_from_matrix_aest);
BENCHMARK(quat_from_matrix_glm);
} // namespace bench
