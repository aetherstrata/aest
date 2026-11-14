/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Epsilon.cppm
 * @brief Partition `aest.math:epsilon`: comparisons within a tolerance, and
 *        stepping through floating-point numbers by units in the last place
 *        (ULPs), after GLM's `gtc/epsilon` and `ext/scalar_ulp`.
 *
 * Everything is `constexpr`: the ULP functions read the bits of the numbers
 * through `std::bit_cast`.
 */
export module aest.math:epsilon;

import std;
import :common;
import :vector;
import :vector_traits;

namespace aest::math
{
/**
 * @brief A tolerance for the values of type @p G: a floating-point scalar,
 *        or for a vector @p G also a vector of the same shape.
 * @tparam E The tolerance type
 * @tparam G The type of the compared values
 */
template <typename E, typename G>
concept EpsilonOf = OperandOf<E, G> && std::floating_point<ElementTypeOf<E>>;

/**
 * @brief A number of ULPs for the values of type @p G: a `std::int32_t`,
 *        or for a vector @p G also a `std::int32_t` vector of its size.
 * @tparam U The type of the number of ULPs
 * @tparam G The type of the values
 */
template <typename U, typename G>
concept UlpsOf = std::same_as<std::remove_cvref_t<U>, std::int32_t>
              || (VectorLike<G> && VectorLike<U> && std::same_as<ValueTypeOf<U>, std::int32_t>
                  && SIZE_OF<U> == SIZE_OF<G>);
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The unsigned integer type as wide as a floating-point type.
 * @tparam T `float` or `double`
 */
template <std::floating_point T>
using FloatBits =
    std::conditional_t<sizeof(T) == sizeof(std::uint32_t), std::uint32_t, std::uint64_t>;

/**
 * @brief Maps a floating-point number to an integer that orders like it:
 *        consecutive numbers map to consecutive integers, and both zeros to 0.
 * @tparam T `float` or `double`
 * @param[in] value The number, not NaN
 * @return Its position among the floating-point numbers, negative below 0.
 */
template <std::floating_point T>
constexpr std::int64_t float_order(const T value)
{
    using Bits             = FloatBits<T>;
    constexpr Bits signBit = Bits{1} << (sizeof(T) * 8 - 1);
    const Bits bits        = std::bit_cast<Bits>(value);
    const auto magnitude   = static_cast<std::int64_t>(bits & ~signBit);
    return (bits & signBit) != 0 ? -magnitude : magnitude;
}

/**
 * @brief The floating-point number at a position of detail::float_order().
 * @tparam T `float` or `double`
 * @param[in] order The position, between those of the infinities
 * @return The number; +0 for position 0.
 */
template <std::floating_point T>
constexpr T from_float_order(const std::int64_t order)
{
    using Bits             = FloatBits<T>;
    constexpr Bits signBit = Bits{1} << (sizeof(T) * 8 - 1);
    return order < 0 ? std::bit_cast<T>(static_cast<Bits>(-order) | signBit)
                     : std::bit_cast<T>(static_cast<Bits>(order));
}

/**
 * @brief Moves a floating-point number by a number of ULPs, stopping at
 *        the infinities.
 * @tparam T `float` or `double`
 * @param[in] value The number
 * @param[in] steps The number of ULPs, toward +infinity when positive
 * @return The number @p steps positions away; @p value itself if NaN.
 */
template <std::floating_point T>
constexpr T step_float(const T value, const std::int64_t steps)
{
    if (value != value)
        return value;
    const std::int64_t limit = float_order(std::numeric_limits<T>::infinity());
    return from_float_order<T>(std::clamp(float_order(value) + steps, -limit, limit));
}

/**
 * @brief The number of ULPs between two floating-point numbers.
 * @tparam T `float` or `double`
 * @param[in] x The first number, not NaN
 * @param[in] y The second number, not NaN
 * @return How many representable steps lead from @p x to @p y; 0 between
 *         the two zeros.
 */
template <std::floating_point T>
constexpr FloatBits<T> ulp_distance(const T x, const T y)
{
    // Unsigned subtraction wraps, so it is exact even past std::int64_t
    const auto first  = static_cast<std::uint64_t>(float_order(x));
    const auto second = static_cast<std::uint64_t>(float_order(y));
    return static_cast<FloatBits<T>>(float_order(x) < float_order(y) ? second - first
                                                                     : first - second);
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief The next floating-point number toward +infinity, GLM `nextFloat`.
 *
 * GLM stops at the largest finite number; this steps on to +infinity, as
 * `std::nextafter(x, INFINITY)` does.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return The smallest number greater than @p x, per component; NaN and
 *         +infinity stay.
 */
template <GenFloat G>
constexpr GenTypeOf<G> next_float(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return detail::step_float(value, 1);
        },
        x);
}

/**
 * @brief The floating-point number some ULPs toward +infinity, GLM
 *        `nextFloat`.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam U `std::int32_t`, or a `std::int32_t` vector for a vector @p G
 * @param[in] x The value
 * @param[in] ulps The number of steps, backward when negative
 * @return The number @p ulps representable steps above @p x, per
 *         component, stopping at the infinities; NaN stays.
 */
template <GenFloat G, UlpsOf<G> U>
constexpr GenTypeOf<G> next_float(const G& x, const U& ulps)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value, const std::int32_t steps) {
            return detail::step_float(value, steps);
        },
        x, ulps);
}

/**
 * @brief The previous floating-point number toward -infinity, GLM
 *        `prevFloat`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return The greatest number less than @p x, per component; NaN and
 *         -infinity stay.
 */
template <GenFloat G>
constexpr GenTypeOf<G> prev_float(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return detail::step_float(value, -1);
        },
        x);
}

/**
 * @brief The floating-point number some ULPs toward -infinity, GLM
 *        `prevFloat`.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam U `std::int32_t`, or a `std::int32_t` vector for a vector @p G
 * @param[in] x The value
 * @param[in] ulps The number of steps, forward when negative
 * @return The number @p ulps representable steps below @p x, per
 *         component, stopping at the infinities; NaN stays.
 */
template <GenFloat G, UlpsOf<G> U>
constexpr GenTypeOf<G> prev_float(const G& x, const U& ulps)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value, const std::int32_t steps) {
            return detail::step_float(value, -std::int64_t{steps});
        },
        x, ulps);
}

/**
 * @brief The distance in ULPs between two floating-point numbers, GLM
 *        `floatDistance`.
 *
 * Unlike GLM, the result is unsigned and as wide as the numbers,
 * `std::uint32_t` for `float` and `std::uint64_t` for `double`, so that
 * every distance fits, and it counts across zero.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @param[in] x The first value, not NaN
 * @param[in] y The second value, not NaN
 * @return How many representable steps lead from @p x to @p y, per
 *         component; 0 between `-0` and `+0`.
 */
template <GenFloat G, SameGenType<G> Y>
constexpr GenTypeOf<G, detail::FloatBits<ElementTypeOf<G>>> float_distance(const G& x, const Y& y)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<detail::FloatBits<T>>(
        [](const T first, const T second) {
            return detail::ulp_distance(first, second);
        },
        x, y);
}

/**
 * @brief Whether two values differ by less than a tolerance, GLM
 *        `epsilonEqual` (GTC).
 *
 * The bound is strict, as in GLM's GTC; aest::math::equal() with a
 * tolerance allows the difference to equal it, as in GLM's EXT.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @tparam E A floating-point scalar, or a vector like @p G
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] epsilon The tolerance, per component for a vector
 * @return Whether `|x - y| < epsilon`, per component.
 */
template <GenFloat G, SameGenType<G> Y, EpsilonOf<G> E>
constexpr GenTypeOf<G, bool> epsilon_equal(const G& x, const Y& y, const E& epsilon)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<bool>(
        [](const T first, const T second, const T tolerance) {
            const T difference = first - second;
            return (difference < T{0} ? -difference : difference) < tolerance;
        },
        x, y, epsilon);
}

/**
 * @brief Whether two values differ by at least a tolerance, GLM
 *        `epsilonNotEqual` (GTC).
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @tparam E A floating-point scalar, or a vector like @p G
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] epsilon The tolerance, per component for a vector
 * @return Whether `|x - y| >= epsilon`, per component; false if either is
 *         NaN, as in GLM.
 */
template <GenFloat G, SameGenType<G> Y, EpsilonOf<G> E>
constexpr GenTypeOf<G, bool> epsilon_not_equal(const G& x, const Y& y, const E& epsilon)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<bool>(
        [](const T first, const T second, const T tolerance) {
            const T difference = first - second;
            return (difference < T{0} ? -difference : difference) >= tolerance;
        },
        x, y, epsilon);
}
} // namespace aest::math
