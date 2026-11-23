/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file spatial_hash.cpp
 * @brief Buckets particles into grid cells keyed by integer vectors in a
 *        `std::unordered_map`, to find neighbors without testing every pair.
 */

import std;
import aest.math;

namespace
{
namespace math = aest::math;
using math::Vec3;

/** @brief The cell of a grid. */
using Cell = Vec3<std::int32_t>;

/** @brief The size of a cell, the radius of a neighbor search. */
constexpr float CELL_SIZE = 1.5F;

/**
 * @brief The cell holding a position.
 * @param[in] position The position
 * @return The integer coordinates of its cell.
 */
Cell cell_of(const Vec3<float>& position)
{
    return Cell{math::floor(position / CELL_SIZE)};
}
} // namespace

int main()
{
    // Particles in a ball of radius 6
    std::mt19937 generator(7);
    std::vector<Vec3<float>> particles;
    for (std::int32_t index = 0; index < 2000; ++index)
        particles.push_back(math::ball_rand(6.F, generator));

    // std::hash of a vector makes it a key, as for any std type
    std::unordered_map<Cell, std::vector<Vec3<float>>> grid;
    for (const Vec3<float>& particle : particles)
        grid[cell_of(particle)].push_back(particle);
    std::println("{} particles in {} cells", particles.size(), grid.size());

    // The neighbors of a probe within one cell size: they can only be in
    // its cell or the 26 around it
    const Vec3<float> probe{1, -2, 0.5F};
    const Cell center  = cell_of(probe);
    std::size_t found  = 0;
    std::size_t tested = 0;
    for (std::int32_t dz = -1; dz <= 1; ++dz)
        for (std::int32_t dy = -1; dy <= 1; ++dy)
            for (std::int32_t dx = -1; dx <= 1; ++dx)
                if (const auto bucket = grid.find(center + Cell{dx, dy, dz}); bucket != grid.end())
                    for (const Vec3<float>& particle : bucket->second)
                    {
                        ++tested;
                        if (math::distance(particle, probe) <= CELL_SIZE)
                            ++found;
                    }

    // The same answer by brute force, testing every particle
    const auto brute = std::ranges::count_if(particles, [&](const Vec3<float>& particle)
    {
        return math::distance(particle, probe) <= CELL_SIZE;
    });

    std::println("probe {} in cell {}: {} neighbors, {} tested (brute force: {} of {})", probe,
                 center, found, tested, brute, particles.size());
}
