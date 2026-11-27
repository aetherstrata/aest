/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file LatticePoints.test.cpp
 * @brief Unit tests for `aest.math:lattice_points`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
TEST_CASE("lattice is a sized, borrowed forward view of vectors", "[math][lattice_points]")
{
    using Range = LatticePoints<std::int32_t, 3>;
    STATIC_REQUIRE(std::ranges::forward_range<Range>);
    STATIC_REQUIRE(std::ranges::sized_range<Range>);
    STATIC_REQUIRE(std::ranges::view<Range>);
    STATIC_REQUIRE(std::ranges::borrowed_range<Range>);
    STATIC_REQUIRE(std::same_as<std::ranges::range_value_t<Range>, Vec3<std::int32_t>>);
    STATIC_REQUIRE(std::same_as<decltype(lattice(1, 1, 1)), Range>);
    STATIC_REQUIRE(std::same_as<decltype(lattice({-1, -1, -1}, {1, 1, 1})), Range>);
    STATIC_REQUIRE(
        std::same_as<decltype(lattice(std::int64_t{1})), LatticePoints<std::int64_t, 1>>);
    STATIC_REQUIRE(std::same_as<decltype(lattice(std::uint8_t{4}, std::uint8_t{4})),
                                LatticePoints<std::uint8_t, 2>>);
}

TEST_CASE("lattice replaces nested loops, x fastest", "[math][lattice_points]")
{
    std::vector<Vec3<std::int32_t>> expected;
    for (std::int32_t dz = -1; dz <= 1; ++dz)
        for (std::int32_t dy = -1; dy <= 1; ++dy)
            for (std::int32_t dx = -1; dx <= 1; ++dx)
                expected.emplace_back(dx, dy, dz);

    std::vector<Vec3<std::int32_t>> visited;
    for (const auto [dx, dy, dz] : lattice({-1, -1, -1}, {1, 1, 1}))
        visited.emplace_back(dx, dy, dz);

    CHECK(visited == expected);
    CHECK(lattice({-1, -1, -1}, {1, 1, 1}).size() == 27);
}

TEST_CASE("lattice of sizes starts from zero, sizes excluded", "[math][lattice_points]")
{
    std::vector<Vec2<std::int32_t>> expected;
    for (std::int32_t y = 0; y < 2; ++y)
        for (std::int32_t x = 0; x < 3; ++x)
            expected.emplace_back(x, y);

    std::vector<Vec2<std::int32_t>> visited;
    for (const auto [x, y] : lattice(3, 2))
        visited.emplace_back(x, y);
    CHECK(visited == expected);

    // A vector of sizes is the same box, and the sizes differ per axis
    CHECK(std::ranges::equal(lattice(3, 2), lattice(Vec2<std::int32_t>{3, 2})));
    CHECK(lattice(1, 2, 3, 4).size() == 1 * 2 * 3 * 4);
    CHECK(std::ranges::equal(lattice(std::uint32_t{3})
                                 | std::views::transform(
                                     [](const Vector<std::uint32_t, 1> v)
    {
        return v.x();
    }),
                             std::views::iota(0U, 3U)));

    // A size of 0, or below for signed elements, empties the box
    CHECK(lattice(3, 0).empty());
    CHECK(lattice(3, -2).empty());
    CHECK(lattice(std::uint32_t{0}, std::uint32_t{5}).empty());
    CHECK(lattice(Vec3<std::uint8_t>{4, 4, 0}).size() == 0);
}

TEST_CASE("lattice takes two corners", "[math][lattice_points]")
{
    // Corners, bounds included, unsigned elements too
    const std::array<Vec2<std::uint32_t>, 6> tile{{{0, 5}, {1, 5}, {2, 5}, {0, 6}, {1, 6}, {2, 6}}};
    CHECK(std::ranges::equal(lattice(Vec2<std::uint32_t>{0, 5}, Vec2<std::uint32_t>{2, 6}), tile));

    // One component is std::views::iota, bounds included
    const auto transformed = lattice(Vector<std::int32_t, 1>{3}, Vector<std::int32_t, 1>{6})
                           | std::views::transform([](const Vector<std::int32_t, 1> v)
    {
        return v.x();
    });
    CHECK(std::ranges::equal(transformed, std::views::iota(3, 7)));

    // Braced corners deduce the element type and size, as vectors do
    CHECK(std::ranges::equal(lattice({0U, 5U}, {2U, 6U}), tile));
    CHECK(lattice({0, 0, 0, 0}, {1, 1, 1, 1}).size() == 16);
    CHECK(lattice({4, 4}, {0, 0}).empty());
}

TEST_CASE("lattice takes swizzle views and the transform kinds", "[math][lattice_points]")
{
    Vec4<std::int32_t> low{0, 9, 5, 9};
    Vec4<std::int32_t> high{2, 9, 6, 9};
    Vec3<std::int32_t> sizes{2, 3, 0};

    // Views of non-const vectors, mixed with a vector
    STATIC_REQUIRE(
        std::same_as<decltype(lattice(low.xz(), high.xz())), LatticePoints<std::int32_t, 2>>);
    const std::array<Vec2<std::int32_t>, 6> tile{{{0, 5}, {1, 5}, {2, 5}, {0, 6}, {1, 6}, {2, 6}}};
    CHECK(std::ranges::equal(lattice(low.xz(), high.xz()), tile));
    CHECK(std::ranges::equal(lattice(low.xz(), Vec2<std::int32_t>{2, 6}), tile));

    // A view of sizes is the same box as the vector of them
    CHECK(std::ranges::equal(lattice(sizes.yx()), lattice(3, 2)));

    // Points, directions and normals are vectors too
    CHECK(
        std::ranges::equal(lattice(Point<std::int32_t, 2>{0, 5}, Vec2<std::int32_t>{2, 6}), tile));
    STATIC_REQUIRE(lattice(Direction<std::int32_t, 3>{3, 3, 3}).size() == 27);
}

TEST_CASE("lattice of an inverted box is empty", "[math][lattice_points]")
{
    const auto empty = lattice(Vec3<std::int32_t>{0, 0, 0}, Vec3<std::int32_t>{4, -1, 4});
    CHECK(empty.empty());
    CHECK(empty.size() == 0);
    CHECK(empty.begin() == empty.end());
    CHECK(lattice(Vec2<std::int32_t>{0, 0}, Vec2<std::int32_t>{0, 0}).size() == 1);
}

TEST_CASE("lattice is constexpr and works with the standard algorithms", "[math][lattice_points]")
{
    // The cells of a disc of radius 2, at compile time
    STATIC_REQUIRE(std::ranges::count_if(lattice({-2, -2}, {2, 2}),
                                         [](const Vec2<std::int32_t> cell)
    {
        return dot(cell, cell) <= 4;
    }) == 13);

    STATIC_REQUIRE([]
    {
        std::int32_t sum = 0;
        for (const auto [x, y] : lattice(Vec2<std::int32_t>{1, 1}, Vec2<std::int32_t>{3, 2}))
            sum += x * y;
        return sum;
    }() == (1 + 2 + 3) * (1 + 2));

    // Extremes of the element type do not overflow the size or the iteration
    constexpr std::int8_t low  = std::numeric_limits<std::int8_t>::min();
    constexpr std::int8_t high = std::numeric_limits<std::int8_t>::max();
    STATIC_REQUIRE(lattice(Vector<std::int8_t, 1>{low}, Vector<std::int8_t, 1>{high}).size()
                   == 256);
    STATIC_REQUIRE(
        std::ranges::distance(lattice(Vector<std::int8_t, 1>{low}, Vector<std::int8_t, 1>{high}))
        == 256);
    STATIC_REQUIRE([]
    {
        Vector<std::int8_t, 1> visited{};
        for (const Vector<std::int8_t, 1> v :
             lattice(Vector<std::int8_t, 1>{low}, Vector<std::int8_t, 1>{high}))
            visited = v;
        return visited;
    }() == Vector<std::int8_t, 1>{high});

    // Iterators outlive the view
    const auto first = std::ranges::begin(lattice({-1, -1}, {1, 1}));
    CHECK(*first == Vec2<std::int32_t>{-1, -1});
}
} // namespace aest::math::tests
