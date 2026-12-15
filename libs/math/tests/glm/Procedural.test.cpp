/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Procedural.test.cpp
 * @brief Tests that noise match GLM.
 */

#include "Glm.hpp"

namespace aest::math::tests
{
namespace
{
/**
 * @brief How far aest's noise may stray from GLM's, per unit of the position.
 * @details aest builds here with floating-point contraction, the reference
 *          without, so the two round differently: by up to 0.71 ε·|p|∞ for
 *          Perlin and 3.9 ε·|p|∞ for simplex on GCC and Clang with FMA. These
 *          allow about twice that.
 */
constexpr float PERLIN_ULPS  = 2.F;
constexpr float SIMPLEX_ULPS = 8.F; ///< See PERLIN_ULPS.

/**
 * @brief The tolerance for noise at a position: rounding grows with the
 *        magnitude of the coordinates.
 * @param[in] ulps The multiple of float's epsilon allowed per unit of position
 * @param[in] position The position
 * @return `ulps · ε · max(1, |position|∞)`.
 */
double noise_tolerance(const float ulps, const auto& position)
{
    float largest = 1.F;
    for (const float component : position)
    {
        largest = std::max(largest, std::abs(component));
    }
    return ulps * std::numeric_limits<float>::epsilon() * largest;
}
} // namespace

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

        const double perlin2  = noise_tolerance(PERLIN_ULPS, vp2);
        const double perlin3  = noise_tolerance(PERLIN_ULPS, vp3);
        const double perlin4  = noise_tolerance(PERLIN_ULPS, vp);
        const double simplex2 = noise_tolerance(SIMPLEX_ULPS, vp2);
        const double simplex3 = noise_tolerance(SIMPLEX_ULPS, vp3);
        const double simplex4 = noise_tolerance(SIMPLEX_ULPS, vp);

        CHECK_THAT(math::perlin(vp2), WithinAbs(glm::perlin(p2), perlin2));
        CHECK_THAT(math::perlin(vp3), WithinAbs(glm::perlin(p3), perlin3));
        CHECK_THAT(math::perlin(vp), WithinAbs(glm::perlin(p), perlin4));
        CHECK_THAT(math::perlin(vp2, vperiod2), WithinAbs(glm::perlin(p2, period2), perlin2));
        CHECK_THAT(math::perlin(vp3, vperiod3), WithinAbs(glm::perlin(p3, period3), perlin3));
        CHECK_THAT(math::perlin(vp, vperiod), WithinAbs(glm::perlin(p, period), perlin4));
        CHECK_THAT(math::simplex(vp2), WithinAbs(glm::simplex(p2), simplex2));
        CHECK_THAT(math::simplex(vp3), WithinAbs(glm::simplex(p3), simplex3));
        CHECK_THAT(math::simplex(vp), WithinAbs(glm::simplex(p), simplex4));
    }
}
} // namespace aest::math::tests
