/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file MdIota.test.cpp
 * @brief Unit tests for `aest.math:md_iota`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
TEST_CASE("mdiota is a sized, borrowed forward view of vectors", "[math][md_iota]")
{
    using Range = MdIota<std::int32_t, 3>;
    STATIC_REQUIRE(std::ranges::forward_range<Range>);
    STATIC_REQUIRE(std::ranges::sized_range<Range>);
    STATIC_REQUIRE(std::ranges::view<Range>);
    STATIC_REQUIRE(std::ranges::borrowed_range<Range>);
    STATIC_REQUIRE(std::same_as<std::ranges::range_value_t<Range>, Vec3<std::int32_t>>);
    STATIC_REQUIRE(std::same_as<decltype(mdiota(1, 1, 1)), Range>);
    STATIC_REQUIRE(std::same_as<decltype(mdiota({-1, -1, -1}, {1, 1, 1})), Range>);
    STATIC_REQUIRE(std::same_as<decltype(mdiota(std::int64_t{1})), MdIota<std::int64_t, 1>>);
    STATIC_REQUIRE(
        std::same_as<decltype(mdiota(std::uint8_t{4}, std::uint8_t{4})), MdIota<std::uint8_t, 2>>);
}

TEST_CASE("mdiota replaces nested loops, x fastest", "[math][md_iota]")
{
    std::vector<Vec3<std::int32_t>> expected;
    for (std::int32_t dz = -1; dz <= 1; ++dz)
        for (std::int32_t dy = -1; dy <= 1; ++dy)
            for (std::int32_t dx = -1; dx <= 1; ++dx)
                expected.push_back({dx, dy, dz});

    std::vector<Vec3<std::int32_t>> visited;
    for (const auto [dx, dy, dz] : mdiota({-1, -1, -1}, {1, 1, 1}))
        visited.push_back({dx, dy, dz});

    CHECK(visited == expected);
    CHECK(mdiota({-1, -1, -1}, {1, 1, 1}).size() == 27);
}

TEST_CASE("mdiota of sizes starts from zero, sizes excluded", "[math][md_iota]")
{
    std::vector<Vec2<std::int32_t>> expected;
    for (std::int32_t y = 0; y < 2; ++y)
        for (std::int32_t x = 0; x < 3; ++x)
            expected.push_back({x, y});

    std::vector<Vec2<std::int32_t>> visited;
    for (const auto [x, y] : mdiota(3, 2))
        visited.push_back({x, y});
    CHECK(visited == expected);

    // A vector of sizes is the same box, and the sizes differ per axis
    CHECK(std::ranges::equal(mdiota(3, 2), mdiota(Vec2<std::int32_t>{3, 2})));
    CHECK(mdiota(1, 2, 3, 4).size() == 1 * 2 * 3 * 4);
    CHECK(std::ranges::equal(mdiota(std::uint32_t{3})
                                 | std::views::transform(
                                     [](const Vector<std::uint32_t, 1> v)
    {
        return v.x();
    }),
                             std::views::iota(0U, 3U)));

    // A size of 0, or below for signed elements, empties the box
    CHECK(mdiota(3, 0).empty());
    CHECK(mdiota(3, -2).empty());
    CHECK(mdiota(std::uint32_t{0}, std::uint32_t{5}).empty());
    CHECK(mdiota(Vec3<std::uint8_t>{4, 4, 0}).size() == 0);
}

TEST_CASE("mdiota takes two corners", "[math][md_iota]")
{
    // Corners, bounds included, unsigned elements too
    const std::array<Vec2<std::uint32_t>, 6> tile{{{0, 5}, {1, 5}, {2, 5}, {0, 6}, {1, 6}, {2, 6}}};
    CHECK(std::ranges::equal(mdiota(Vec2<std::uint32_t>{0, 5}, Vec2<std::uint32_t>{2, 6}), tile));

    // One component is std::views::iota, bounds included
    const auto transformed = mdiota(Vector<std::int32_t, 1>{3}, Vector<std::int32_t, 1>{6})
                           | std::views::transform([](const Vector<std::int32_t, 1> v)
    {
        return v.x();
    });
    CHECK(std::ranges::equal(transformed, std::views::iota(3, 7)));

    // Braced corners deduce the element type and size, as vectors do
    CHECK(std::ranges::equal(mdiota({0U, 5U}, {2U, 6U}), tile));
    CHECK(mdiota({0, 0, 0, 0}, {1, 1, 1, 1}).size() == 16);
    CHECK(mdiota({4, 4}, {0, 0}).empty());
}

TEST_CASE("mdiota takes swizzle views and the transform kinds", "[math][md_iota]")
{
    Vec4<std::int32_t> low{0, 9, 5, 9};
    Vec4<std::int32_t> high{2, 9, 6, 9};
    Vec3<std::int32_t> sizes{2, 3, 0};

    // Views of non-const vectors, mixed with a vector
    STATIC_REQUIRE(std::same_as<decltype(mdiota(low.xz(), high.xz())), MdIota<std::int32_t, 2>>);
    const std::array<Vec2<std::int32_t>, 6> tile{{{0, 5}, {1, 5}, {2, 5}, {0, 6}, {1, 6}, {2, 6}}};
    CHECK(std::ranges::equal(mdiota(low.xz(), high.xz()), tile));
    CHECK(std::ranges::equal(mdiota(low.xz(), Vec2<std::int32_t>{2, 6}), tile));

    // A view of sizes is the same box as the vector of them
    CHECK(std::ranges::equal(mdiota(sizes.yx()), mdiota(3, 2)));

    // Points, directions and normals are vectors too
    CHECK(std::ranges::equal(mdiota(Point<std::int32_t, 2>{0, 5}, Vec2<std::int32_t>{2, 6}), tile));
    STATIC_REQUIRE(mdiota(Direction<std::int32_t, 3>{3, 3, 3}).size() == 27);
}

TEST_CASE("mdiota of an inverted box is empty", "[math][md_iota]")
{
    const auto empty = mdiota(Vec3<std::int32_t>{0, 0, 0}, Vec3<std::int32_t>{4, -1, 4});
    CHECK(empty.empty());
    CHECK(empty.size() == 0);
    CHECK(empty.begin() == empty.end());
    CHECK(mdiota(Vec2<std::int32_t>{0, 0}, Vec2<std::int32_t>{0, 0}).size() == 1);
}

TEST_CASE("mdiota is constexpr and works with the standard algorithms", "[math][md_iota]")
{
    // The cells of a disc of radius 2, at compile time
    STATIC_REQUIRE(std::ranges::count_if(mdiota({-2, -2}, {2, 2}), [](const Vec2<std::int32_t> cell)
    {
        return dot(cell, cell) <= 4;
    }) == 13);

    STATIC_REQUIRE([]
    {
        std::int32_t sum = 0;
        for (const auto [x, y] : mdiota(Vec2<std::int32_t>{1, 1}, Vec2<std::int32_t>{3, 2}))
            sum += x * y;
        return sum;
    }() == (1 + 2 + 3) * (1 + 2));

    // Extremes of the element type do not overflow the size or the iteration
    constexpr std::int8_t low  = std::numeric_limits<std::int8_t>::min();
    constexpr std::int8_t high = std::numeric_limits<std::int8_t>::max();
    STATIC_REQUIRE(mdiota(Vector<std::int8_t, 1>{low}, Vector<std::int8_t, 1>{high}).size() == 256);
    STATIC_REQUIRE(
        std::ranges::distance(mdiota(Vector<std::int8_t, 1>{low}, Vector<std::int8_t, 1>{high}))
        == 256);
    STATIC_REQUIRE([]
    {
        Vector<std::int8_t, 1> visited{};
        for (const Vector<std::int8_t, 1> v :
             mdiota(Vector<std::int8_t, 1>{low}, Vector<std::int8_t, 1>{high}))
            visited = v;
        return visited;
    }() == Vector<std::int8_t, 1>{high});

    // Iterators outlive the view
    const auto first = std::ranges::begin(mdiota({-1, -1}, {1, 1}));
    CHECK(*first == Vec2<std::int32_t>{-1, -1});
}
} // namespace aest::math::tests
