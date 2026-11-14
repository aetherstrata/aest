/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Trigonometric.cppm
 * @brief Partition `aest.math:trigonometric`: the GLSL angle and
 *        trigonometric functions, radians(), sin(), atan() and the others,
 *        on scalars and vectors.
 *
 * radians() and degrees() are constexpr; the others call `<cmath>`, which
 * is constexpr in C++26 but not yet on every supported compiler, so they run at run time.
 */
export module aest.math:trigonometric;

import std;
import :common;
import :constants;

export namespace aest::math
{
/**
 * @brief Converts degrees to radians, GLSL `radians`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] degrees The angle, in degrees
 * @return The angle, in radians, per component.
 */
template <GenFloat G>
constexpr GenTypeOf<G> radians(const G& degrees)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return value * (PI<T> / T{180});
        },
        degrees);
}

/**
 * @brief Converts radians to degrees, GLSL `degrees`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] radians The angle, in radians
 * @return The angle, in degrees, per component.
 */
template <GenFloat G>
constexpr GenTypeOf<G> degrees(const G& radians)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return value * (T{180} / PI<T>);
        },
        radians);
}

/**
 * @brief Sine, GLSL `sin`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The angle, in radians
 * @return The sine of @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> sin(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::sin(value);
        },
        x);
}

/**
 * @brief Cosine, GLSL `cos`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The angle, in radians
 * @return The cosine of @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> cos(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::cos(value);
        },
        x);
}

/**
 * @brief Tangent, GLSL `tan`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The angle, in radians
 * @return The tangent of @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> tan(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::tan(value);
        },
        x);
}

/**
 * @brief Arc sine, GLSL `asin`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The sine, in [-1, 1]
 * @return The angle in [-π/2, π/2] whose sine is @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> asin(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::asin(value);
        },
        x);
}

/**
 * @brief Arc cosine, GLSL `acos`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The cosine, in [-1, 1]
 * @return The angle in [0, π] whose cosine is @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> acos(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::acos(value);
        },
        x);
}

/**
 * @brief Arc tangent, GLSL `atan`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The tangent
 * @return The angle in [-π/2, π/2] whose tangent is @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> atan(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::atan(value);
        },
        x);
}

/**
 * @brief Arc tangent of a quotient, from the signs of both, GLSL `atan(y, x)`
 *        and C `atan2`.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam X The type of @p x, like @p G
 * @param[in] y The numerator, such as the y coordinate of a point
 * @param[in] x The denominator, such as the x coordinate of a point
 * @return The angle in [-π, π] of the point (@p x, @p y), per component.
 */
template <GenFloat G, SameGenType<G> X>
inline GenTypeOf<G> atan(const G& y, const X& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T numerator, const T denominator) {
            return std::atan2(numerator, denominator);
        },
        y, x);
}

/**
 * @brief Hyperbolic sine, GLSL `sinh`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return `(e^x - e^-x) / 2`, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> sinh(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::sinh(value);
        },
        x);
}

/**
 * @brief Hyperbolic cosine, GLSL `cosh`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return `(e^x + e^-x) / 2`, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> cosh(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::cosh(value);
        },
        x);
}

/**
 * @brief Hyperbolic tangent, GLSL `tanh`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return `sinh(x) / cosh(x)`, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> tanh(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::tanh(value);
        },
        x);
}

/**
 * @brief Inverse hyperbolic sine, GLSL `asinh`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return The value whose hyperbolic sine is @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> asinh(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::asinh(value);
        },
        x);
}

/**
 * @brief Inverse hyperbolic cosine, GLSL `acosh`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, at least 1
 * @return The non-negative value whose hyperbolic cosine is @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> acosh(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::acosh(value);
        },
        x);
}

/**
 * @brief Inverse hyperbolic tangent, GLSL `atanh`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, in (-1, 1)
 * @return The value whose hyperbolic tangent is @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> atanh(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::atanh(value);
        },
        x);
}
} // namespace aest::math
