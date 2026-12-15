/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Random.cppm
 * @brief Partition `aest.math:random`: uniform, Gaussian and geometric
 *        random values, drawn from a caller-supplied generator.
 *
 * These functions take a generator such as std::mt19937 by reference, and turn its bits
 * into values with their own arithmetic rather than the `std` distributions because their
 * algorithms do not have a standard implementation.
 *
 * Each draw is a free function, `linear_rand(min, max, generator)`, and a small
 * type that keeps the parameters, `LinearRandom{min, max}(generator)`.
 */
export module aest.math:random;

import std;
import :constants;
import :geometric;
import :vector;
import :shape;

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
concept RandomBitGenerator = std::uniform_random_bit_generator<T>
                          // Produces at least 24 bits of entropy per invocation
                          && (T::max() - T::min() >= 0xFF'FF'FFU)
                          // Output cardinality is an exact power of 2
                          && ((T::max() - T::min()) & (T::max() - T::min() + 1U)) == 0U;
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief Draws @p Bits random bits: the low bits of one output, or of
 *        several joined when one has fewer
 * @tparam Bits The number of bits, 1 to 64
 * @tparam Generator The random bit generator
 * @param[in,out] generator The generator; it advances by as many outputs as @p Bits needs
 * @return The bits, in the low @p Bits bits
 */
template <std::uint32_t Bits, RandomBitGenerator Generator>
constexpr std::uint64_t random_bits(Generator& generator)
{
    static_assert(Bits >= 1 && Bits <= 64, "random_bits draws 1 to 64 bits");

    constexpr std::uint32_t bitsPerDraw = std::bit_width(Generator::max() - Generator::min());

    const auto draw = [&generator]()
    {
        return static_cast<std::uint64_t>(generator() - Generator::min());
    };

    std::uint64_t bits = draw();

    // A 64-bit value cannot be shifted by 64. Both shifts sit behind
    // `if constexpr` because MSVC warns about such a shift (C4293).
    if constexpr (bitsPerDraw < 64)
    {
        for (std::uint32_t drawn = bitsPerDraw; drawn < Bits; drawn += bitsPerDraw)
            bits = (bits << bitsPerDraw) | draw();
    }

    if constexpr (Bits < 64)
    {
        bits &= (std::uint64_t{1} << Bits) - 1;
    }

    return bits;
}

/**
 * @brief Draws a floating-point number uniformly from [0, 1), with as many
 *        random bits as its significand holds
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in,out] generator The generator
 * @return A multiple of 2 to the minus the significand's digits
 */
template <std::floating_point T, RandomBitGenerator Generator>
constexpr T unit_random(Generator& generator)
{
    constexpr std::int32_t digits = std::numeric_limits<T>::digits;
    constexpr T scale             = T{1} / T{std::uint64_t{1} << digits};
    return static_cast<T>(random_bits<digits>(generator)) * scale;
}

/**
 * @brief Draws an integer uniformly from [@p low, @p high], without bias:
 *        draws of more bits than the span are rejected and drawn again
 * @tparam T The integer type
 * @tparam Generator The random bit generator
 * @param[in] low The smallest value
 * @param[in] high The largest value, not less than @p low
 * @param[in,out] generator The generator
 * @return The integer
 */
template <Integer T, RandomBitGenerator Generator>
constexpr T integer_random(const T low, const T high, Generator& generator)
{
    using U      = std::make_unsigned_t<T>;
    const U span = static_cast<U>(static_cast<U>(high) - static_cast<U>(low));
    if (span == U{0})
        return low;
    // Draws of the span's width; fewer than half are rejected
    const std::int32_t width = std::bit_width(span);
    const auto mask          = width >= 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << width) - 1;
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
/// @name Functions
/// @{

/**
 * @brief A uniform random value
 *
 * Floating-point values are drawn from [@p min, @p max), integers from
 * [@p min, @p max]; each component on its own, `x` first
 *
 * @tparam G A scalar or vector of integers or floating-point numbers
 * @tparam M The type of @p max, like @p G
 * @tparam Generator The random bit generator
 * @param[in] min The lower bound
 * @param[in] max The upper bound, not less than @p min
 * @param[in,out] generator The generator to draw from
 * @return The random value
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
 * @brief A normally distributed random value by the polar method of Marsaglia
 *
 * @remarks Unlike GLM, whose spread is the square of @p deviation, the standard
 *          deviation is @p deviation
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam D The type of @p deviation, like @p G
 * @tparam Generator The random bit generator
 * @param[in] mean The mean
 * @param[in] deviation The standard deviation
 * @param[in,out] generator The generator to draw from
 * @return The random value, each component drawn on its own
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
 * @brief A random point on a circle
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the circle, centered at the origin
 * @param[in,out] generator The generator to draw from
 * @return The point, uniform along the circle
 */
template <std::floating_point T, RandomBitGenerator Generator>
inline Vec2<T> circular_rand(const T radius, Generator& generator)
{
    const T angle = TWO_PI<T> * detail::unit_random<T>(generator);
    return {std::cos(angle) * radius, std::sin(angle) * radius};
}

/**
 * @brief A random point on a sphere
 *
 * The height is uniform, which by Archimedes' theorem makes the point
 * uniform over the surface; GLM gets the same distribution through `acos`.
 *
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the sphere, centered at the origin
 * @param[in,out] generator The generator to draw from
 * @return The point, uniform over the sphere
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
 * @brief A random point in a disk: points of the enclosing square are
 *       drawn until one falls inside
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the disk, centered at the origin
 * @param[in,out] generator The generator to draw from; about 1.3 draws of two values each
 * @return The point, uniform over the disk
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
 * @brief A random point in a ball: points of the enclosing cube are drawn until one falls inside
 * @tparam T The floating-point type
 * @tparam Generator The random bit generator
 * @param[in] radius The radius of the ball, centered at the origin
 * @param[in,out] generator The generator to draw from; about 1.9 draws of three values each
 * @return The point, uniform over the ball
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

/// @}
/// @name Distributions
/// @{

/**
 * @brief A uniform distribution with its bounds:
 *        `LinearRandom{min, max}(generator)` is `linear_rand(min, max, generator)`
 * @tparam G The type of the bounds, a aest::math::PlainValue
 */
template <PlainValue G>
struct LinearRandom
{
    G min; ///< The lower bound
    G max; ///< The upper bound, not less than #min; included for integers

    /**
     * @brief Draws a value
     * @tparam Generator The random bit generator
     * @param[in,out] generator The generator to draw from
     * @return linear_rand() of the bounds
     */
    template <RandomBitGenerator Generator>
    [[nodiscard]] constexpr G operator()(Generator& generator) const
    {
        return linear_rand(min, max, generator);
    }
};

/**
 * @brief A normal distribution with its mean and standard deviation:
 *        `GaussRandom{mean, deviation}(generator)` is `gauss_rand(mean, deviation, generator)`
 * @tparam G The type of the parameters, a aest::math::PlainFloat
 */
template <PlainFloat G>
struct GaussRandom
{
    G mean;      ///< The mean
    G deviation; ///< The standard deviation

    /**
     * @brief Draws a value
     * @tparam Generator The random bit generator
     * @param[in,out] generator The generator to draw from
     * @return gauss_rand() of the parameters
     */
    template <RandomBitGenerator Generator>
    [[nodiscard]] inline G operator()(Generator& generator) const
    {
        return gauss_rand(mean, deviation, generator);
    }
};

/**
 * @brief Points on a circle: `CircularRandom{radius}(generator)` is
 *        `circular_rand(radius, generator)`
 * @tparam T The floating-point type
 */
template <std::floating_point T>
struct CircularRandom
{
    T radius; ///< The radius of the circle, centered at the origin

    /**
     * @brief Draws a point
     * @tparam Generator The random bit generator
     * @param[in,out] generator The generator to draw from
     * @return circular_rand() of the radius
     */
    template <RandomBitGenerator Generator>
    [[nodiscard]] inline Vec2<T> operator()(Generator& generator) const
    {
        return circular_rand(radius, generator);
    }
};

/**
 * @brief Points on a sphere: `SphericalRandom{radius}(generator)` is
 *        `spherical_rand(radius, generator)`
 * @tparam T The floating-point type
 */
template <std::floating_point T>
struct SphericalRandom
{
    T radius; ///< The radius of the sphere, centered at the origin

    /**
     * @brief Draws a point
     * @tparam Generator The random bit generator
     * @param[in,out] generator The generator to draw from
     * @return spherical_rand() of the radius
     */
    template <RandomBitGenerator Generator>
    [[nodiscard]] inline Vec3<T> operator()(Generator& generator) const
    {
        return spherical_rand(radius, generator);
    }
};

/**
 * @brief Points in a disk: `DiskRandom{radius}(generator)` is `disk_rand(radius, generator)`
 * @tparam T The floating-point type
 */
template <std::floating_point T>
struct DiskRandom
{
    T radius; ///< The radius of the disk, centered at the origin

    /**
     * @brief Draws a point
     * @tparam Generator The random bit generator
     * @param[in,out] generator The generator to draw from
     * @return disk_rand() of the radius
     */
    template <RandomBitGenerator Generator>
    [[nodiscard]] constexpr Vec2<T> operator()(Generator& generator) const
    {
        return disk_rand(radius, generator);
    }
};

/**
 * @brief Points in a ball: `BallRandom{radius}(generator)` is `ball_rand(radius, generator)`
 * @tparam T The floating-point type
 */
template <std::floating_point T>
struct BallRandom
{
    T radius; ///< The radius of the ball, centered at the origin

    /**
     * @brief Draws a point
     * @tparam Generator The random bit generator
     * @param[in,out] generator The generator to draw from
     * @return ball_rand() of the radius
     */
    template <RandomBitGenerator Generator>
    [[nodiscard]] constexpr Vec3<T> operator()(Generator& generator) const
    {
        return ball_rand(radius, generator);
    }
};
/// @}
} // namespace aest::math
