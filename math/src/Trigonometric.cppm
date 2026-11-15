/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Trigonometric.cppm
 * @brief Partition `aest.math:trigonometric`: the GLSL angle and
 *        trigonometric functions, radians(), sin(), atan() and the others,
 *        on vectors. radians() and degrees() also take scalars, which
 *        `<cmath>` has no function for; for the others, call `<cmath>`.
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
 * @tparam T The floating-point type
 * @param[in] degrees The angle, in degrees
 * @return The angle, in radians.
 */
template <std::floating_point T>
constexpr T radians(const T degrees)
{
    return degrees * (PI<T> / T{180});
}

/**
 * @brief Converts degrees to radians, GLSL `radians`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] degrees The angles, in degrees
 * @return The angles, in radians, per component.
 */
template <FloatVectorLike V>
constexpr VectorOf<V> radians(const V& degrees)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return radians(value);
    }, degrees);
}

/**
 * @brief Converts radians to degrees, GLSL `degrees`.
 * @tparam T The floating-point type
 * @param[in] radians The angle, in radians
 * @return The angle, in degrees.
 */
template <std::floating_point T>
constexpr T degrees(const T radians)
{
    return radians * (T{180} / PI<T>);
}

/**
 * @brief Converts radians to degrees, GLSL `degrees`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] radians The angles, in radians
 * @return The angles, in degrees, per component.
 */
template <FloatVectorLike V>
constexpr VectorOf<V> degrees(const V& radians)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return degrees(value);
    }, radians);
}

/**
 * @brief Sine, GLSL `sin`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The angle, in radians
 * @return The sine of @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> sin(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::sin(value);
    }, x);
}

/**
 * @brief Cosine, GLSL `cos`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The angle, in radians
 * @return The cosine of @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> cos(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::cos(value);
    }, x);
}

/**
 * @brief Tangent, GLSL `tan`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The angle, in radians
 * @return The tangent of @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> tan(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::tan(value);
    }, x);
}

/**
 * @brief Arc sine, GLSL `asin`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The sine, in [-1, 1]
 * @return The angle in [-π/2, π/2] whose sine is @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> asin(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::asin(value);
    }, x);
}

/**
 * @brief Arc cosine, GLSL `acos`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The cosine, in [-1, 1]
 * @return The angle in [0, π] whose cosine is @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> acos(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::acos(value);
    }, x);
}

/**
 * @brief Arc tangent, GLSL `atan`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The tangent
 * @return The angle in [-π/2, π/2] whose tangent is @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> atan(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::atan(value);
    }, x);
}

/**
 * @brief Arc tangent of a quotient, from the signs of both, GLSL `atan(y, x)`
 *        and C `atan2`.
 * @tparam V A vector-like type of floating-point elements
 * @tparam X The type of @p x, like @p V
 * @param[in] y The numerator, such as the y coordinate of a point
 * @param[in] x The denominator, such as the x coordinate of a point
 * @return The angle in [-π, π] of the point (@p x, @p y), per component.
 */
template <FloatVectorLike V, SameShape<V> X>
inline VectorOf<V> atan(const V& y, const X& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T numerator, const T denominator)
    {
        return std::atan2(numerator, denominator);
    }, y, x);
}

/**
 * @brief Hyperbolic sine, GLSL `sinh`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return `(e^x - e^-x) / 2`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> sinh(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::sinh(value);
    }, x);
}

/**
 * @brief Hyperbolic cosine, GLSL `cosh`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return `(e^x + e^-x) / 2`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> cosh(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::cosh(value);
    }, x);
}

/**
 * @brief Hyperbolic tangent, GLSL `tanh`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return `sinh(x) / cosh(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> tanh(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::tanh(value);
    }, x);
}

/**
 * @brief Inverse hyperbolic sine, GLSL `asinh`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return The value whose hyperbolic sine is @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> asinh(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::asinh(value);
    }, x);
}

/**
 * @brief Inverse hyperbolic cosine, GLSL `acosh`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, at least 1
 * @return The non-negative value whose hyperbolic cosine is @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> acosh(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::acosh(value);
    }, x);
}

/**
 * @brief Inverse hyperbolic tangent, GLSL `atanh`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, in (-1, 1)
 * @return The value whose hyperbolic tangent is @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> atanh(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::atanh(value);
    }, x);
}
} // namespace aest::math
