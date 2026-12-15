/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file morton.cpp
 * @brief Sorts points along the Z-order curve with Morton codes, so that
 *        points close in space sit close in memory, as BVH builders and GPU
 *        particle sorts do.
 */

import std;
import aest.math;

namespace
{
namespace math = aest::math;
using math::Vec2;

/** @brief A point with its Morton code, the key it sorts by. */
struct Keyed
{
    Vec2<float> point;    ///< The point, in the unit square.
    std::uint32_t code{}; ///< Its cell's Morton code.
};

/**
 * @brief The mean distance between points stored next to each other.
 * @param[in] points The points, in storage order
 * @return The mean distance from each point to the next.
 */
inline float mean_step(const std::vector<Keyed>& points)
{
    float sum = 0;
    for (const auto& [first, second] : points | std::views::adjacent<2>)
        sum += math::distance(first.point, second.point);
    return sum / static_cast<float>(points.size() - 1);
}
} // namespace

int main()
{
    // The code of each cell of an 8x8 grid: bit i of x goes to bit 2i, bit i
    // of y to bit 2i + 1. Counting up traces the Z shapes, inside each other.
    for (std::uint8_t y = 0; y < 8; ++y)
    {
        for (std::uint8_t x = 0; x < 8; ++x)
            std::print("{:3}", math::bitfield_interleave(Vec2{x, y}));
        std::println();
    }

    // Points in the unit square, quantized to 16-bit cells and keyed by code
    std::mt19937 generator(2026);
    std::vector<Keyed> points;
    for (std::int32_t index = 0; index < 4096; ++index)
    {
        const Vec2 point = math::linear_rand(Vec2{0.F}, Vec2{1.F}, generator);
        const Vec2 cell  = math::pack_unorm<std::uint16_t>(point);
        points.push_back({point, math::bitfield_interleave(cell)});
    }

    // Sorted by code, the next point in memory is nearly always a neighbor
    const float unsorted = mean_step(points);
    std::ranges::sort(points, {}, &Keyed::code);
    std::println("mean step between stored points: {:.4f} unsorted, {:.4f} sorted", unsorted,
                 mean_step(points));

    // The code splits back into its cell
    const Vec2 cell = math::bitfield_deinterleave(points.front().code);
    std::println("first point {:.4f}, in cell {}", points.front().point, cell);
}
