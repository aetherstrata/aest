/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Noise.test.cpp
 * @brief Unit tests for `aest.math:noise`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::Vec2;
using math::Vec3;
using math::Vec4;

namespace
{
/**
 * @brief Whether math::perlin() accepts a value of type @p V.
 * @tparam V The argument type
 */
template <typename V>
concept HasPerlin = requires(const V& x) { math::perlin(x); };

/**
 * @brief Whether math::simplex() accepts a value of type @p V.
 * @tparam V The argument type
 */
template <typename V>
concept HasSimplex = requires(const V& x) { math::simplex(x); };
} // namespace

TEST_CASE("noise takes vectors of 2 to 4 floating-point components", "[math][noise]")
{
    STATIC_REQUIRE(HasPerlin<Vec2<float>>);
    STATIC_REQUIRE(HasPerlin<Vec4<float>>);
    STATIC_REQUIRE(HasPerlin<Vec2<double>>);
    STATIC_REQUIRE(!HasPerlin<float>);
    STATIC_REQUIRE(!HasPerlin<math::Vector<float, 1>>);
    STATIC_REQUIRE(!HasPerlin<math::Vec2<std::int32_t>>);
    STATIC_REQUIRE(HasSimplex<Vec3<float>>);
    STATIC_REQUIRE(!HasSimplex<math::Vector<float, 1>>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::perlin(Vec2<double>{})), double>);
}

TEST_CASE("perlin is zero on the lattice and repeats with its period", "[math][noise]")
{
    // The gradients meet the lattice points with no offset
    CHECK(math::perlin(Vec2<float>{3, -7}) == 0);
    CHECK(math::perlin(Vec3<float>{1, 2, 3}) == 0);
    CHECK(math::perlin(Vec4<float>{-4, 0, 5, 9}) == 0);

    const Vec2<float> period2{4, 6};
    const Vec3<float> period3{3, 5, 2};
    const Vec4<float> period4{2, 3, 4, 5};
    const Vec4<float> point{0.3F, 1.7F, 2.2F, 0.6F};
    const Vec2<float> point2{point.x(), point.y()};
    const Vec3<float> point3{point.x(), point.y(), point.z()};
    CHECK_THAT(math::perlin(point2 + period2, period2),
               WithinAbs(math::perlin(point2, period2), 1e-5));
    CHECK_THAT(math::perlin(point3 + Vec3<float>{0, period3.y(), 0}, period3),
               WithinAbs(math::perlin(point3, period3), 1e-5));
    CHECK_THAT(math::perlin(point + Vec4<float>{period4.x(), 0, 0, period4.w()}, period4),
               WithinAbs(math::perlin(point, period4), 1e-5));
}

TEST_CASE("noise stays in range and varies smoothly", "[math][noise]")
{
    std::mt19937 generator(7);
    std::uniform_real_distribution<float> distribution(-100, 100);
    float smallest = 0;
    float largest  = 0;
    for (std::int32_t trial = 0; trial < 10000; ++trial)
    {
        const Vec4<float> point{distribution(generator), distribution(generator),
                                distribution(generator), distribution(generator)};
        const Vec3<float> point3{point.x(), point.y(), point.z()};
        const Vec2<float> point2{point.x(), point.y()};
        for (const float value :
             {math::perlin(point2), math::perlin(point3), math::perlin(point),
              math::simplex(point2), math::simplex(point3), math::simplex(point)})
        {
            smallest = std::min(smallest, value);
            largest  = std::max(largest, value);
        }

        // A small step changes the noise little
        const Vec3<float> step{1e-3F, 0, 0};
        CHECK_THAT(math::simplex(point3 + step), WithinAbs(math::simplex(point3), 0.05));
        CHECK_THAT(math::perlin(point3 + step), WithinAbs(math::perlin(point3), 0.05));
    }
    CHECK(smallest >= -1.1F);
    CHECK(largest <= 1.1F);
    // It spans most of the range
    CHECK(smallest < -0.7F);
    CHECK(largest > 0.7F);
}
