/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Procedural.test.cpp
 * @brief Tests that noise match GLM.
 */

#include "Glm.hpp"

#include <glm/gtc/noise.hpp>

namespace aest::math::tests
{
TEST_CASE("noise matches GLM", "[math][glm]")
{
    std::mt19937 generator(289);
    for (std::int32_t trial = 0; trial < 1000; ++trial)
    {
        glm::vec4 p;
        glm::vec4 period;
        const math::Vec4 vp      = draw(generator, -50, 50, p);
        const math::Vec4 vperiod = math::floor(draw(generator, 1, 16, period));
        period                   = glm::floor(period);
        const glm::vec2 p2{p};
        const glm::vec3 p3{p};
        const glm::vec2 period2{period};
        const glm::vec3 period3{period};
        const math::Vec2 vp2{vp.x(), vp.y()};
        const math::Vec3 vp3{vp.x(), vp.y(), vp.z()};
        const math::Vec2 vperiod2{vperiod.x(), vperiod.y()};
        const math::Vec3 vperiod3{vperiod.x(), vperiod.y(), vperiod.z()};

        CHECK(math::perlin(vp2) == glm::perlin(p2));
        CHECK(math::perlin(vp3) == glm::perlin(p3));
        CHECK(math::perlin(vp) == glm::perlin(p));
        CHECK(math::perlin(vp2, vperiod2) == glm::perlin(p2, period2));
        CHECK(math::perlin(vp3, vperiod3) == glm::perlin(p3, period3));
        CHECK(math::perlin(vp, vperiod) == glm::perlin(p, period));
        CHECK(math::simplex(vp2) == glm::simplex(p2));
        CHECK(math::simplex(vp3) == glm::simplex(p3));
        CHECK(math::simplex(vp) == glm::simplex(p));
    }
}
} // namespace aest::math::tests
