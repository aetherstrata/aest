/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Geometry.bench.cpp
 * @brief Benchmarks of ray intersections and the Catmull-Rom spline,
 *        against GLM.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Harness.hpp"

#include <glm/gtx/intersect.hpp>
#include <glm/gtx/spline.hpp>

namespace bench
{
namespace
{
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

BENCHMARK(ray_triangle_aest);
BENCHMARK(ray_triangle_glm);
BENCHMARK(ray_sphere_aest);
BENCHMARK(ray_sphere_glm);
BENCHMARK(vec3_catmull_rom<Aest>);
BENCHMARK(vec3_catmull_rom<Glm>);
} // namespace bench
