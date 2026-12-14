/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Random.test.cpp
 * @brief Unit tests for `aest.math:random`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;

namespace
{
/** @brief A constexpr generator of 64 random bits, SplitMix64, for compile-time tests. */
struct SplitMix
{
    using result_type = std::uint64_t; ///< The type of the outputs.

    std::uint64_t state = 0; ///< The state, advanced by each output.

    /** @brief The smallest output. @return 0. */
    static constexpr result_type min() { return 0; }

    /** @brief The largest output. @return `2^64 - 1`. */
    static constexpr result_type max() { return ~result_type{0}; }

    /**
     * @brief The next output.
     * @return 64 random bits.
     */
    constexpr result_type operator()()
    {
        std::uint64_t z = state += 0x9E37'79B9'7F4A'7C15U;
        z               = (z ^ (z >> 30U)) * 0xBF58'476D'1CE4'E5B9U;
        z               = (z ^ (z >> 27U)) * 0x94D0'49BB'1331'11EBU;
        return z ^ (z >> 31U);
    }
};

/**
 * @brief Draws a disk point at compile time.
 * @return The point for seed 1.
 */
constexpr Vec2<float> constexpr_disk()
{
    SplitMix generator{1};
    return disk_rand(2.F, generator);
}

/**
 * @brief Whether aest::math::GaussRandom takes a type
 * @tparam G The type to check
 */
template <typename G>
concept GaussRandomOf = requires { typename GaussRandom<G>; };
} // namespace

TEST_CASE("the generators must give every bit at random", "[math][random]")
{
    STATIC_REQUIRE(RandomBitGenerator<std::mt19937>);
    STATIC_REQUIRE(RandomBitGenerator<std::mt19937_64>);
    STATIC_REQUIRE(RandomBitGenerator<SplitMix>);
    STATIC_REQUIRE(!RandomBitGenerator<std::minstd_rand>);
}

TEST_CASE("linear_rand draws uniformly between the bounds", "[math][random]")
{
    std::mt19937 generator(42);
    std::array<std::int32_t, 6> counts{};
    double sum = 0;
    for (std::int32_t trial = 0; trial < 60000; ++trial)
    {
        const float value = linear_rand(-1.F, 3.F, generator);
        CHECK(value >= -1.F);
        CHECK(value < 3.F);
        sum += value;

        // Integers include both bounds, without bias
        const std::int32_t die = linear_rand(1, 6, generator);
        REQUIRE(die >= 1);
        REQUIRE(die <= 6);
        ++counts[static_cast<std::size_t>(die - 1)];
    }
    CHECK_THAT(sum / 60000, WithinAbs(1, 0.02));
    for (const std::int32_t count : counts)
        CHECK(std::abs(count - 10000) < 400);

    const Vec4 vector = linear_rand(Vec4{0.F}, Vec4{1.F, 2.F, 3.F, 4.F}, generator);
    for (const auto [component, high] : std::views::zip(vector, Vec4{1.F, 2.F, 3.F, 4.F}))
    {
        CHECK(component >= 0);
        CHECK(component < high);
    }
    CHECK(linear_rand(5U, 5U, generator) == 5U);
    const auto extremes = linear_rand(Vec2{std::numeric_limits<std::int64_t>::min()},
                                      Vec2{std::numeric_limits<std::int64_t>::max()}, generator);
    CHECK(extremes.x() != extremes.y());
}

TEST_CASE("one seed gives the same values on every standard library", "[math][random]")
{
    // std::mt19937 is specified to the bit; the conversion is aest's own
    std::mt19937 generator(2026);
    const float first  = linear_rand(0.F, 1.F, generator);
    const float second = linear_rand(0.F, 1.F, generator);
    std::mt19937 reference(2026);
    CHECK(first == static_cast<float>(reference() & 0xFF'FFFFU) * 0x1p-24F);
    CHECK(second == static_cast<float>(reference() & 0xFF'FFFFU) * 0x1p-24F);

    // A double takes 53 bits: two outputs of a 32-bit generator
    std::mt19937 doubles(2026);
    std::mt19937 doublesReference(2026);
    const std::uint64_t high = doublesReference();
    const std::uint64_t low  = doublesReference();
    CHECK(linear_rand(0.0, 1.0, doubles)
          == static_cast<double>(((high << 32U) | low) & ((std::uint64_t{1} << 53U) - 1))
                 * 0x1p-53);

    STATIC_REQUIRE(length2(constexpr_disk()) <= 4.F);
    STATIC_REQUIRE(constexpr_disk() == constexpr_disk());
}

TEST_CASE("gauss_rand has the mean and deviation it is given", "[math][random]")
{
    std::mt19937_64 generator(1);
    constexpr std::int32_t COUNT = 100000;
    double sum                   = 0;
    double squares               = 0;
    for (std::int32_t trial = 0; trial < COUNT; ++trial)
    {
        const double value = gauss_rand(10.0, 3.0, generator);
        sum += value;
        squares += value * value;
    }
    const double mean = sum / COUNT;
    CHECK_THAT(mean, WithinAbs(10, 0.05));
    CHECK_THAT(std::sqrt(squares / COUNT - mean * mean), WithinAbs(3, 0.05));

    const Vec2 pair = gauss_rand(Vec2{0.F, 100.F}, Vec2{1.F, 0.F}, generator);
    CHECK(pair.y() == 100);
}

TEST_CASE("the geometric draws land where they belong", "[math][random]")
{
    std::mt19937 generator(5);
    Vec3<float> sphereSum{};
    Vec3<float> ballSum{};
    for (std::int32_t trial = 0; trial < 20000; ++trial)
    {
        CHECK_THAT(length(circular_rand(2.F, generator)), WithinAbs(2, 1e-5));
        CHECK(length2(disk_rand(2.F, generator)) <= 4.F);

        const Vec3 surface = spherical_rand(3.F, generator);
        CHECK_THAT(length(surface), WithinAbs(3, 1e-5));
        sphereSum += surface;

        const Vec3 inside = ball_rand(3.F, generator);
        CHECK(length2(inside) <= 9.F);
        ballSum += inside;
    }
    // Centered on the origin: no direction is favored
    CHECK(length(sphereSum / 20000.F) < 0.1F);
    CHECK(length(ballSum / 20000.F) < 0.1F);
}

TEST_CASE("the distribution types draw what their functions draw", "[math][random]")
{
    // Equal seeds: each type must consume the generator like its function
    std::mt19937 left(7);
    std::mt19937 right(7);

    const LinearRandom die{1, 6};
    STATIC_REQUIRE(std::same_as<decltype(die), const LinearRandom<std::int32_t>>);
    CHECK(die(left) == linear_rand(1, 6, right));

    const LinearRandom box{Vec3{0.F}, Vec3{1.F, 2.F, 3.F}};
    STATIC_REQUIRE(std::same_as<decltype(box), const LinearRandom<Vec3<float>>>);
    CHECK(box(left) == linear_rand(Vec3{0.F}, Vec3{1.F, 2.F, 3.F}, right));

    CHECK(GaussRandom{10.0, 3.0}(left) == gauss_rand(10.0, 3.0, right));
    CHECK(CircularRandom{2.F}(left) == circular_rand(2.F, right));
    CHECK(SphericalRandom{2.F}(left) == spherical_rand(2.F, right));
    CHECK(DiskRandom{2.F}(left) == disk_rand(2.F, right));
    CHECK(BallRandom{2.F}(left) == ball_rand(2.F, right));

    // As constexpr as the functions they call
    STATIC_REQUIRE([]
    {
        SplitMix generator{1};
        return DiskRandom{2.F}(generator);
    }() == constexpr_disk());

    // GaussRandom takes no integers
    STATIC_REQUIRE(GaussRandomOf<Vec2<double>>);
    STATIC_REQUIRE_FALSE(GaussRandomOf<std::int32_t>);
}
} // namespace aest::math::tests
