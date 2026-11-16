/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Random.cppm
 * @brief Partition `aest.math:random`: uniform, Gaussian and geometric
 *        random values, as GLM's `gtc/random`, drawn from a caller-supplied
 *        generator.
 *
 * GLM draws from `std::rand`; these take a generator such as std::mt19937
 * by reference, and turn its bits into values with their own arithmetic
 * rather than the `std` distributions, whose algorithms each standard
 * library chooses: one seed gives the same values on every compiler.
 * linear_rand(), disk_rand() and ball_rand() are constexpr; the others call
 * `<cmath>` and run at run time.
 */
export module aest.math:random;

import std;
import :common;
import :constants;
import :geometric;
import :vector;
import :vector_like;

export namespace aest::math
{
/**
 * @brief A uniform random bit generator whose every output bit is random:
 *        its range is a power of two, of at least 2^24.
 *
 * std::mt19937, std::mt19937_64, std::ranlux24 and std::ranlux48 qualify;
 * std::minstd_rand does not, as its range is `2^31 - 2`.
 *
 * @tparam T The type to check
 */
template <typename T>
concept RandomBitGenerator =
    std::uniform_random_bit_generator<T> && (T::max() - T::min() >= 0xFF'FF'FFU)
    && ((T::max() - T::min()) & (T::max() - T::min() + 1U)) == 0U;
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief Draws @p Bits random bits: the low bits of one output, or of
 *        several joined when one has fewer.
 * @tparam Bits The number of bits, 1 to 64
 * @tparam Generator The random bit generator
 * @param[in,out] generator The generator; it advances by as many outputs as
 *                          @p Bits needs
 * @return The bits, in the low @p Bits bits.
 */
template <std::int32_t Bits, RandomBitGenerator Generator>
constexpr std::uint64_t random_bits(Generator& generator)
{
    constexpr auto bitsPerDraw =
        static_cast<std::int32_t>(std::bit_width(Generator::max() - Generator::min()));
    std::uint64_t bits = 0;
    for (std::int32_t drawn = 0; drawn < Bits; drawn += bitsPerDraw)
    {
        const auto draw = static_cast<std::uint64_t>(generator() - Generator::min());
        // A draw of 64 bits is always the only one
        bits = bitsPerDraw >= 64 ? draw : (bits << static_cast<std::uint32_t>(bitsPerDraw)) | draw;
    }
    return Bits >= 64 ? bits : bits & ((std::uint64_t{1} << static_cast<std::uint32_t>(Bits)) - 1);
}

/**
 * @brief Draws a floating-point number uniformly from [0, 1), with as many
 *        random bits as its significand holds.
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in,out] generator The generator
 * @return A multiple of 2 to the minus the significand's digits.
 */
template <std::floating_point T, RandomBitGenerator Generator>
constexpr T unit_random(Generator& generator)
{
    constexpr std::int32_t digits = std::numeric_limits<T>::digits;
    constexpr T scale             = T{1} / static_cast<T>(std::uint64_t{1} << digits);
    return static_cast<T>(random_bits<digits>(generator)) * scale;
}

/**
 * @brief Draws an integer uniformly from [@p low, @p high], without bias:
 *        draws of more bits than the span are rejected and drawn again.
 * @tparam T The integer type
 * @tparam Generator The random bit generator
 * @param[in] low The smallest value
 * @param[in] high The largest value, not less than @p low
 * @param[in,out] generator The generator
 * @return The integer.
 */
template <Integer T, RandomBitGenerator Generator>
constexpr T integer_random(const T low, const T high, Generator& generator)
{
    using U      = std::make_unsigned_t<T>;
    const U span = static_cast<U>(static_cast<U>(high) - static_cast<U>(low));
    if (span == U{0})
        return low;
    // Draws of the span's width; fewer than half are rejected
    const auto width = static_cast<std::int32_t>(std::bit_width(span));
    const auto mask  = width >= 64 ? ~std::uint64_t{0}
                                   : (std::uint64_t{1} << static_cast<std::uint32_t>(width)) - 1;
    for (;;)
    {
        const std::uint64_t draw = random_bits<std::numeric_limits<U>::digits>(generator) & mask;
        if (draw <= span)
            return static_cast<T>(static_cast<U>(static_cast<U>(low) + static_cast<U>(draw)));
    }
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief A uniform random value, GLM `linearRand`.
 *
 * Floating-point values are drawn from [@p min, @p max), integers from
 * [@p min, @p max]; each component on its own, `x` first.
 *
 * @tparam G A scalar or vector of integers or floating-point numbers
 * @tparam M The type of @p max, like @p G
 * @tparam Generator The random bit generator
 * @param[in] min The lower bound
 * @param[in] max The upper bound, not less than @p min
 * @param[in,out] generator The generator to draw from
 * @return The random value.
 */
template <GenArithmetic G, SameGenType<G> M, RandomBitGenerator Generator>
constexpr GenTypeOf<G> linear_rand(const G& min, const M& max, Generator& generator)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([&generator](const T low, const T high)
    {
        if constexpr (std::floating_point<T>)
            return low + (high - low) * detail::unit_random<T>(generator);
        else
            return detail::integer_random(low, high, generator);
    }, min, max);
}

/**
 * @brief A normally distributed random value, GLM `gaussRand`, by the polar
 *        method of Marsaglia.
 *
 * Unlike GLM, whose spread is the square of @p deviation, the standard
 * deviation is @p deviation.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam D The type of @p deviation, like @p G
 * @tparam Generator The random bit generator
 * @param[in] mean The mean
 * @param[in] deviation The standard deviation
 * @param[in,out] generator The generator to draw from
 * @return The random value, each component drawn on its own.
 */
template <GenFloat G, SameGenType<G> D, RandomBitGenerator Generator>
inline GenTypeOf<G> gauss_rand(const G& mean, const D& deviation, Generator& generator)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([&generator](const T center, const T spread)
    {
        // A point uniform in the unit disk, not at its center
        T x      = 0;
        T y      = 0;
        T square = 0;
        do
        {
            x      = T{2} * detail::unit_random<T>(generator) - T{1};
            y      = T{2} * detail::unit_random<T>(generator) - T{1};
            square = x * x + y * y;
        } while (square >= T{1} || square == T{0});
        return center + spread * y * std::sqrt(T{-2} * std::log(square) / square);
    }, mean, deviation);
}

/**
 * @brief A random point on a circle, GLM `circularRand`.
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the circle, centered at the origin
 * @param[in,out] generator The generator to draw from
 * @return The point, uniform along the circle.
 */
template <std::floating_point T, RandomBitGenerator Generator>
inline Vec2<T> circular_rand(const T radius, Generator& generator)
{
    const T angle = TWO_PI<T> * detail::unit_random<T>(generator);
    return {std::cos(angle) * radius, std::sin(angle) * radius};
}

/**
 * @brief A random point on a sphere, GLM `sphericalRand`.
 *
 * The height is uniform, which by Archimedes' theorem makes the point
 * uniform over the surface; GLM gets the same distribution through `acos`.
 *
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the sphere, centered at the origin
 * @param[in,out] generator The generator to draw from
 * @return The point, uniform over the sphere.
 */
template <std::floating_point T, RandomBitGenerator Generator>
inline Vec3<T> spherical_rand(const T radius, Generator& generator)
{
    const T angle = TWO_PI<T> * detail::unit_random<T>(generator);
    const T z     = T{2} * detail::unit_random<T>(generator) - T{1};
    const T ring  = std::sqrt(T{1} - z * z);
    return Vec3<T>{ring * std::cos(angle), ring * std::sin(angle), z} * radius;
}

/**
 * @brief A random point in a disk, GLM `diskRand`: points of the enclosing
 *        square are drawn until one falls inside.
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the disk, centered at the origin
 * @param[in,out] generator The generator to draw from; about 1.3 draws of
 *                          two values each
 * @return The point, uniform over the disk.
 */
template <std::floating_point T, RandomBitGenerator Generator>
constexpr Vec2<T> disk_rand(const T radius, Generator& generator)
{
    for (;;)
    {
        const Vec2<T> point = linear_rand(Vec2<T>{-radius}, Vec2<T>{radius}, generator);
        if (length2(point) <= radius * radius)
            return point;
    }
}

/**
 * @brief A random point in a ball, GLM `ballRand`: points of the enclosing
 *        cube are drawn until one falls inside.
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the ball, centered at the origin
 * @param[in,out] generator The generator to draw from; about 1.9 draws of
 *                          three values each
 * @return The point, uniform over the ball.
 */
template <std::floating_point T, RandomBitGenerator Generator>
constexpr Vec3<T> ball_rand(const T radius, Generator& generator)
{
    for (;;)
    {
        const Vec3<T> point = linear_rand(Vec3<T>{-radius}, Vec3<T>{radius}, generator);
        if (length2(point) <= radius * radius)
            return point;
    }
}
} // namespace aest::math
