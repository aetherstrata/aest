/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Hash.test.cpp
 * @brief Unit tests for `aest.math:hash`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace math = aest::math;
using math::Vec2;
using math::Vec3;

namespace
{
/**
 * @brief Hashes a value with its `std::hash`.
 * @tparam T The type
 * @param[in] value The value
 * @return The hash.
 */
template <typename T>
std::size_t hash_of(const T& value)
{
    return std::hash<T>{}(value);
}
} // namespace

TEST_CASE("vectors, matrices and quaternions have a std::hash", "[math][hash]")
{
    STATIC_REQUIRE(std::is_default_constructible_v<std::hash<Vec3<std::int32_t>>>);
    STATIC_REQUIRE(std::is_default_constructible_v<std::hash<math::Mat4<float>>>);
    STATIC_REQUIRE(std::is_default_constructible_v<std::hash<math::Quat<double>>>);
    STATIC_REQUIRE(std::is_default_constructible_v<std::hash<Vec2<bool>>>);
}

TEST_CASE("the hash agrees with ==", "[math][hash]")
{
    CHECK(hash_of(Vec3<float>{1, 2, 3}) == hash_of(Vec3<float>{1, 2, 3}));
    CHECK(hash_of(Vec3<float>{0.F, 1, 2}) == hash_of(Vec3<float>{-0.F, 1, 2}));
    CHECK(hash_of(math::Mat3<float>{2}) == hash_of(math::Mat3<float>{2}));
    CHECK(hash_of(math::Quat<float>{1, 0, 0, 0}) == hash_of(math::Quat<float>::identity()));

    // Order matters: permuted components and transposed matrices hash apart
    CHECK(hash_of(Vec2<std::int32_t>{1, 2}) != hash_of(Vec2<std::int32_t>{2, 1}));
    CHECK(hash_of(math::Mat2<float>{1, 2, 3, 4}) != hash_of(math::Mat2<float>{1, 3, 2, 4}));
    CHECK(hash_of(math::Quat<float>{1, 0, 0, 0}) != hash_of(math::Quat<float>{0, 0, 0, 1}));
}

TEST_CASE("vectors key unordered containers", "[math][hash]")
{
    // Every cell of a 64x64x64 grid, with few collisions
    std::unordered_set<Vec3<std::int32_t>> cells;
    std::unordered_set<std::size_t> hashes;
    for (std::int32_t x = -32; x < 32; ++x)
        for (std::int32_t y = -32; y < 32; ++y)
            for (std::int32_t z = -32; z < 32; ++z)
            {
                cells.insert(Vec3<std::int32_t>{x, y, z});
                hashes.insert(hash_of(Vec3<std::int32_t>{x, y, z}));
            }
    CHECK(cells.size() == 64 * 64 * 64);
    CHECK(hashes.size() > 64 * 64 * 64 - 8);
    CHECK(cells.contains(Vec3<std::int32_t>{3, -7, 31}));
    CHECK(!cells.contains(Vec3<std::int32_t>{32, 0, 0}));

    std::unordered_map<Vec2<std::int32_t>, std::string> tiles{{{0, 0}, "origin"}, {{1, 0}, "east"}};
    CHECK(tiles.at(Vec2<std::int32_t>{1, 0}) == "east");
}
