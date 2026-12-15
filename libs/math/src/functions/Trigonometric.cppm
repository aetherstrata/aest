/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Trigonometric.cppm
 * @brief Partition `aest.math:trigonometric`: the GLSL angle and
 *        trigonometric functions, radians(), sin(), atan() and the others,
 *        and the reciprocal ones, sec(), csc(), cot() and their inverse and
 *        hyperbolic forms, on vectors. radians() and degrees() also take
 *        scalars, which `<cmath>` has no function for.
 *
 * radians() and degrees() are constexpr; the others call `<cmath>`, which
 * is constexpr in C++26 but not yet on every supported compiler, so they run at run time.
 */
export module aest.math:trigonometric;

import std;
import :constants;
import :vector;
import :shape;

export namespace aest::math
{
/**
 * @brief Converts degrees to radians.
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
 * @brief Converts degrees to radians.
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
 * @brief Converts radians to degrees.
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
 * @brief Converts radians to degrees.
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
 * @brief Sine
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
 * @brief Cosine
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
 * @brief Tangent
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
 * @brief Arc sine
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
 * @brief Arc cosine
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
 * @brief Arc tangent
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
 * @brief Arc tangent of a quotient, from the signs of both, as C `atan2`.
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
 * @brief Secant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The angle, in radians
 * @return `1 / cos(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> sec(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return T{1} / std::cos(value);
    }, x);
}

/**
 * @brief Cosecant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The angle, in radians
 * @return `1 / sin(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> csc(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return T{1} / std::sin(value);
    }, x);
}

/**
 * @brief Cotangent
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The angle, in radians
 * @return `1 / tan(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> cot(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return T{1} / std::tan(value);
    }, x);
}

/**
 * @brief Arc secant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The secant, with `|x| >= 1`
 * @return The angle in [0, π] whose secant is @p x: `acos(1 / x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> asec(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::acos(T{1} / value);
    }, x);
}

/**
 * @brief Arc cosecant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The cosecant, with `|x| >= 1`
 * @return The angle in [-π/2, π/2] whose cosecant is @p x: `asin(1 / x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> acsc(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::asin(T{1} / value);
    }, x);
}

/**
 * @brief Arc cotangent
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The cotangent
 * @return The angle in (0, π) whose cotangent is @p x: `π/2 - atan(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> acot(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return HALF_PI<T> - std::atan(value);
    }, x);
}

/**
 * @brief Hyperbolic sine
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
 * @brief Hyperbolic cosine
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
 * @brief Hyperbolic tangent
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
 * @brief Inverse hyperbolic sine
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
 * @brief Inverse hyperbolic cosine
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
 * @brief Inverse hyperbolic tangent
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

/**
 * @brief Hyperbolic secant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return `1 / cosh(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> sech(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return T{1} / std::cosh(value);
    }, x);
}

/**
 * @brief Hyperbolic cosecant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, not zero
 * @return `1 / sinh(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> csch(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return T{1} / std::sinh(value);
    }, x);
}

/**
 * @brief Hyperbolic cotangent
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, not zero
 * @return `cosh(x) / sinh(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> coth(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::cosh(value) / std::sinh(value);
    }, x);
}

/**
 * @brief Inverse hyperbolic secant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, in (0, 1]
 * @return `acosh(1 / x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> asech(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::acosh(T{1} / value);
    }, x);
}

/**
 * @brief Inverse hyperbolic cosecant
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, not zero
 * @return `asinh(1 / x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> acsch(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::asinh(T{1} / value);
    }, x);
}

/**
 * @brief Inverse hyperbolic cotangent
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, with `|x| > 1`
 * @return `atanh(1 / x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> acoth(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::atanh(T{1} / value);
    }, x);
}
} // namespace aest::math
