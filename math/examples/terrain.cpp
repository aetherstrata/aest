/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file terrain.cpp
 * @brief Generates a terrain from layered Perlin noise and scatters trees on
 *        it with a seeded generator, drawn as an ASCII map.
 */

import std;
import aest.math;

namespace
{
namespace math = aest::math;
using math::Vec2;

/** @brief The size of the map, in cells. */
constexpr Vec2<std::int32_t> SIZE{64, 20};

/**
 * @brief The height of the terrain: octaves of Perlin noise, each twice as
 *        fine and half as strong as the one before.
 * @param[in] position The position on the map, in cells
 * @return The height, about -1 to 1.
 */
float height(const Vec2<float>& position)
{
    float total     = 0;
    float amplitude = 0.5F;
    float frequency = 0.06F;
    for (std::int32_t octave = 0; octave < 4; ++octave)
    {
        total += amplitude * math::perlin(position * frequency);
        amplitude *= 0.5F;
        frequency *= 2;
    }
    return total * 2;
}

/**
 * @brief The map symbol of a height: water, sand, grass, hills, peaks.
 * @param[in] h The height
 * @return The symbol.
 */
char symbol(const float h)
{
    if (h < -0.15F)
        return '~';
    if (h < -0.05F)
        return '.';
    if (h < 0.25F)
        return ',';
    return h < 0.45F ? 'n' : '^';
}
} // namespace

int main()
{
    std::vector<std::string> map(static_cast<std::size_t>(SIZE.y()));
    for (std::int32_t y = 0; y < SIZE.y(); ++y)
        for (std::int32_t x = 0; x < SIZE.x(); ++x)
            map[static_cast<std::size_t>(y)] +=
                symbol(height(Vec2<float>{static_cast<float>(x), static_cast<float>(y)}));

    // Trees go on grass only. One seed gives the same forest with every
    // compiler: the random functions use their own arithmetic
    std::mt19937 generator(2026);
    std::int32_t planted = 0;
    for (std::int32_t attempt = 0; attempt < 120; ++attempt)
    {
        const Vec2<std::int32_t> cell =
            math::linear_rand(Vec2<std::int32_t>{0}, SIZE - 1, generator);
        char& ground = map[static_cast<std::size_t>(cell.y())][static_cast<std::size_t>(cell.x())];
        if (ground == ',')
        {
            ground = 'T';
            ++planted;
        }
    }

    for (const std::string& row : map)
        std::println("{}", row);
    std::println("{} trees; ~ water  . sand  , grass  n hills  ^ peaks", planted);
}
