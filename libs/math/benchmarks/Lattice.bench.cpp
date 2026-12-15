/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Lattice.bench.cpp
 * @brief Benchmarks of `lattice()` against the hand-written nested loops it replaces.
 *
 * The extents come from the benchmark argument to be unknown at compile time, like in real code.
 * Every body writes memory so neither version folds into a closed form.
 */

#include <benchmark/benchmark.h>

import std;
import aest.math;

namespace bench
{
namespace
{
namespace math = aest::math;

/**
 * @brief The extent of each axis, from the benchmark argument.
 * @param[in] state The benchmark state
 * @return The argument as a size.
 */
std::size_t extent(const benchmark::State& state)
{
    return static_cast<std::size_t>(state.range(0));
}

/**
 * @brief Times filling a square 2D grid with nested loops, `x` innermost.
 * @param[in,out] state The benchmark state, its argument the side
 */
void grid2_fill_nested(benchmark::State& state)
{
    const std::size_t side = extent(state);
    std::vector<std::size_t> grid(side * side);
    for ([[maybe_unused]] const auto iteration : state)
    {
        for (std::size_t y = 0; y < side; ++y)
        {
            for (std::size_t x = 0; x < side; ++x)
            {
                grid[(y * side) + x] = x ^ y;
            }
        }
        benchmark::DoNotOptimize(grid.data());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(grid.size()));
}

/**
 * @brief Times filling a square 2D grid with lattice().
 * @param[in,out] state The benchmark state, its argument the side
 */
void grid2_fill_lattice(benchmark::State& state)
{
    const std::size_t side = extent(state);
    std::vector<std::size_t> grid(side * side);
    for ([[maybe_unused]] const auto iteration : state)
    {
        for (const auto [x, y] : math::lattice(side, side))
        {
            grid[(y * side) + x] = x ^ y;
        }
        benchmark::DoNotOptimize(grid.data());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(grid.size()));
}

/**
 * @brief Times filling a cubic 3D grid with nested loops, `x` innermost.
 * @param[in,out] state The benchmark state, its argument the side
 */
void grid3_fill_nested(benchmark::State& state)
{
    const std::size_t side = extent(state);
    std::vector<std::size_t> grid(side * side * side);
    for ([[maybe_unused]] const auto iteration : state)
    {
        for (std::size_t z = 0; z < side; ++z)
        {
            for (std::size_t y = 0; y < side; ++y)
            {
                for (std::size_t x = 0; x < side; ++x)
                {
                    grid[(((z * side) + y) * side) + x] = x + y + z;
                }
            }
        }
        benchmark::DoNotOptimize(grid.data());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(grid.size()));
}

/**
 * @brief Times filling a cubic 3D grid with lattice().
 * @param[in,out] state The benchmark state, its argument the side
 */
void grid3_fill_lattice(benchmark::State& state)
{
    const std::size_t side = extent(state);
    std::vector<std::size_t> grid(side * side * side);
    for ([[maybe_unused]] const auto iteration : state)
    {
        for (const auto [x, y, z] : math::lattice(side, side, side))
        {
            grid[(((z * side) + y) * side) + x] = x + y + z;
        }
        benchmark::DoNotOptimize(grid.data());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(grid.size()));
}

/**
 * @brief A cubic 3D grid of distinct values, for the neighbourhood sums.
 * @param[in] side The extent of each axis
 * @return The grid, `x` fastest.
 */
std::vector<std::size_t> numbered_grid(const std::size_t side)
{
    std::vector<std::size_t> grid(side * side * side);
    std::ranges::iota(grid, std::size_t{0});
    return grid;
}

/**
 * @brief Times summing the 27 cells around every inner cell of a 3D grid,
 *        the neighbourhood visited with nested loops: many short loops, as
 *        in a spatial hash.
 * @param[in,out] state The benchmark state, its argument the side
 */
void neighbourhood_sum_nested(benchmark::State& state)
{
    const std::size_t side              = extent(state);
    const std::vector<std::size_t> grid = numbered_grid(side);
    std::vector<std::size_t> sums(grid.size());
    for ([[maybe_unused]] const auto iteration : state)
    {
        for (std::size_t cz = 0; cz < side - 2; ++cz)
        {
            for (std::size_t cy = 0; cy < side - 2; ++cy)
            {
                for (std::size_t cx = 0; cx < side - 2; ++cx)
                {
                    std::size_t sum = 0;
                    for (std::size_t z = cz; z <= cz + 2; ++z)
                    {
                        for (std::size_t y = cy; y <= cy + 2; ++y)
                        {
                            for (std::size_t x = cx; x <= cx + 2; ++x)
                            {
                                sum += grid[(((z * side) + y) * side) + x];
                            }
                        }
                    }
                    sums[(((cz * side) + cy) * side) + cx] = sum;
                }
            }
        }
        benchmark::DoNotOptimize(sums.data());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(grid.size()));
}

/**
 * @brief Times summing the 27 cells around every inner cell of a 3D grid,
 *        the neighbourhood visited with lattice(), the inner cells with
 *        nested loops as in the reference.
 * @param[in,out] state The benchmark state, its argument the side
 */
void neighbourhood_sum_lattice(benchmark::State& state)
{
    const std::size_t side              = extent(state);
    const std::vector<std::size_t> grid = numbered_grid(side);
    std::vector<std::size_t> sums(grid.size());
    for ([[maybe_unused]] const auto iteration : state)
    {
        for (std::size_t cz = 0; cz < side - 2; ++cz)
        {
            for (std::size_t cy = 0; cy < side - 2; ++cy)
            {
                for (std::size_t cx = 0; cx < side - 2; ++cx)
                {
                    std::size_t sum = 0;
                    for (const auto [x, y, z] :
                         math::lattice({cx, cy, cz}, {cx + 2, cy + 2, cz + 2}))
                    {
                        sum += grid[(((z * side) + y) * side) + x];
                    }
                    sums[(((cz * side) + cy) * side) + cx] = sum;
                }
            }
        }
        benchmark::DoNotOptimize(sums.data());
        benchmark::ClobberMemory();
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(grid.size()));
}
} // namespace

BENCHMARK(grid2_fill_nested)->Arg(256);
BENCHMARK(grid2_fill_lattice)->Arg(256);
BENCHMARK(grid3_fill_nested)->Arg(64);
BENCHMARK(grid3_fill_lattice)->Arg(64);
BENCHMARK(neighbourhood_sum_nested)->Arg(32);
BENCHMARK(neighbourhood_sum_lattice)->Arg(32);
} // namespace bench
