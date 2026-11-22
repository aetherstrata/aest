/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Geometry.bench.cpp
 * @brief Benchmarks of Euler angles, intersections, rotations between
 *        vectors and decomposition against GLM.
 */

#include "Harness.hpp"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/intersect.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/vector_angle.hpp>

namespace bench
{
namespace
{
using math::letters::X;
using math::letters::Y;
using math::letters::Z;

/**
 * @brief Normalizes every vector of a pool.
 * @tparam V The vector type
 * @tparam F The type of @p normalize
 * @param[in] vectors The pool
 * @param[in] normalize The normalizing function of the backend
 * @return The unit vectors.
 */
template <typename V, typename F>
std::vector<V> unit(const std::vector<V>& vectors, F normalize)
{
    std::vector<V> result;
    for (const V& v : vectors)
        result.push_back(normalize(v - V{1.25F}));
    return result;
}

/**
 * @brief The unit directions, for aest: the samples centered and normalized.
 * @return The pool.
 */
const std::vector<math::Vec3<float>>& aest_directions()
{
    static const std::vector<math::Vec3<float>> pool =
        unit(samples<Aest>().vec3s, [](const math::Vec3<float>& v)
    {
        return math::normalize(v);
    });
    return pool;
}

/**
 * @brief The same unit directions, for GLM.
 * @return The pool.
 */
const std::vector<glm::vec3>& glm_directions()
{
    static const std::vector<glm::vec3> pool = unit(samples<Glm>().vec3s, [](const glm::vec3& v)
    {
        return glm::normalize(v);
    });
    return pool;
}

/**
 * @brief The other unit directions, for aest.
 * @return The pool.
 */
const std::vector<math::Vec3<float>>& aest_other_directions()
{
    static const std::vector<math::Vec3<float>> pool =
        unit(samples<Aest>().otherVec3s, [](const math::Vec3<float>& v)
    {
        return math::normalize(v);
    });
    return pool;
}

/**
 * @brief The same other unit directions, for GLM.
 * @return The pool.
 */
const std::vector<glm::vec3>& glm_other_directions()
{
    static const std::vector<glm::vec3> pool =
        unit(samples<Glm>().otherVec3s, [](const glm::vec3& v)
    {
        return glm::normalize(v);
    });
    return pool;
}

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

/**
 * @brief Model matrices, scale, then rotation, then translation, for aest.
 * @return The pool.
 */
const std::vector<math::Mat4<float>>& aest_models()
{
    static const std::vector<math::Mat4<float>> pool = []
    {
        std::vector<math::Mat4<float>> result;
        const auto& s = samples<Aest>();
        for (std::size_t index = 0; index < SAMPLE_COUNT; ++index)
            result.push_back((math::scale(s.otherVec3s[index]) | math::rotate(1.F, s.vec3s[index])
                              | math::translate(s.vec3s[index]))
                                 .matrix());
        return result;
    }();
    return pool;
}

/**
 * @brief The same model matrices, for GLM.
 * @return The pool.
 */
const std::vector<glm::mat4>& glm_models()
{
    static const std::vector<glm::mat4> pool = []
    {
        std::vector<glm::mat4> result;
        const auto& s = samples<Glm>();
        for (std::size_t index = 0; index < SAMPLE_COUNT; ++index)
            result.push_back(glm::scale(glm::rotate(glm::translate(glm::mat4{1}, s.vec3s[index]),
                                                    1.F, glm::normalize(s.vec3s[index])),
                                        s.otherVec3s[index]));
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

/** @brief Times a ray against a triangle, aest. @param[in,out] state The benchmark state */
void ray_triangle_aest(benchmark::State& state)
{
    const auto& s = samples<Aest>();
    measure(state,
            [](const math::Vec3<float>& direction, const math::Vec3<float>& a,
               const math::Vec3<float>& b)
    {
        const auto hit =
            math::intersect(math::Ray<float>{math::Vec3<float>{}, direction},
                            math::Triangle<float>{a, b, math::Vec3<float>{a.z(), b.x(), a.y()}});
        return hit ? hit->distance : -1.F;
    },
            aest_directions(), s.vec3s, s.otherVec3s);
}

/** @brief Times a ray against a triangle, GLM. @param[in,out] state The benchmark state */
void ray_triangle_glm(benchmark::State& state)
{
    const auto& s = samples<Glm>();
    measure(state, [](const glm::vec3& direction, const glm::vec3& a, const glm::vec3& b)
    {
        glm::vec2 barycentric{0};
        float distance = 0;
        const bool hit = glm::intersectRayTriangle(glm::vec3{0}, direction, a, b,
                                                   glm::vec3{a.z, b.x, a.y}, barycentric, distance);
        return hit ? distance : -1.F;
    }, glm_directions(), s.vec3s, s.otherVec3s);
}

/** @brief Times a ray against a sphere, aest. @param[in,out] state The benchmark state */
void ray_sphere_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& direction, const math::Vec3<float>& center)
    {
        return math::intersect(math::Ray<float>{math::Vec3<float>{}, direction},
                               math::Sphere<float>{center, 1.F})
            .value_or(-1.F);
    }, aest_directions(), samples<Aest>().vec3s);
}

/** @brief Times a ray against a sphere, GLM. @param[in,out] state The benchmark state */
void ray_sphere_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& direction, const glm::vec3& center)
    {
        float distance = 0;
        return glm::intersectRaySphere(glm::vec3{0}, direction, center, 1.F, distance) ? distance
                                                                                       : -1.F;
    }, glm_directions(), samples<Glm>().vec3s);
}

/** @brief Times the rotation between two directions, aest. @param[in,out] state The benchmark
 * state */
void rotation_between_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& from, const math::Vec3<float>& to)
    {
        return math::rotation_between(from, to);
    }, aest_directions(), aest_other_directions());
}

/** @brief Times the rotation between two directions, GLM. @param[in,out] state The benchmark
 * state */
void rotation_between_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& from, const glm::vec3& to)
    {
        return glm::rotation(from, to);
    }, glm_directions(), glm_other_directions());
}

/** @brief Times the angle between two directions, aest. @param[in,out] state The benchmark state */
void angle_between_aest(benchmark::State& state)
{
    measure(state, [](const math::Vec3<float>& x, const math::Vec3<float>& y)
    {
        return math::angle(x, y);
    }, aest_directions(), aest_other_directions());
}

/** @brief Times the angle between two directions, GLM. @param[in,out] state The benchmark state */
void angle_between_glm(benchmark::State& state)
{
    measure(state, [](const glm::vec3& x, const glm::vec3& y)
    {
        return glm::angle(x, y);
    }, glm_directions(), glm_other_directions());
}

/** @brief Times taking a model matrix apart, aest. @param[in,out] state The benchmark state */
void decompose_aest(benchmark::State& state)
{
    measure(state, [](const math::Mat4<float>& m)
    {
        return math::decompose(m);
    }, aest_models());
}

/** @brief Times taking a model matrix apart, GLM. @param[in,out] state The benchmark state */
void decompose_glm(benchmark::State& state)
{
    measure(state, [](const glm::mat4& m)
    {
        glm::vec3 scale{0};
        glm::quat orientation{1, 0, 0, 0};
        glm::vec3 translation{0};
        glm::vec3 skew{0};
        glm::vec4 perspective{0};
        glm::decompose(m, scale, orientation, translation, skew, perspective);
        return orientation;
    }, glm_models());
}
} // namespace

BENCHMARK(euler_rotate_aest);
BENCHMARK(euler_rotate_glm);
BENCHMARK(euler_extract_aest);
BENCHMARK(euler_extract_glm);
BENCHMARK(ray_triangle_aest);
BENCHMARK(ray_triangle_glm);
BENCHMARK(ray_sphere_aest);
BENCHMARK(ray_sphere_glm);
BENCHMARK(rotation_between_aest);
BENCHMARK(rotation_between_glm);
BENCHMARK(angle_between_aest);
BENCHMARK(angle_between_glm);
BENCHMARK(decompose_aest);
BENCHMARK(decompose_glm);
} // namespace bench
