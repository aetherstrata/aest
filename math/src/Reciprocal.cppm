/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Reciprocal.cppm
 * @brief Partition `aest.math:reciprocal`: the reciprocal trigonometric
 *        functions of GLM, sec(), csc(), cot() and their inverse and
 *        hyperbolic forms, on vectors.
 *
 * Like the trigonometric functions, they take vectors only; for scalars,
 * write the `<cmath>` expression each one documents. They call `<cmath>`,
 * which is constexpr in C++26 but not yet on every supported compiler, so
 * they run at run time.
 */
export module aest.math:reciprocal;

import std;
import :common;
import :constants;
import :vector;
import :vector_like;

export namespace aest::math
{
/**
 * @brief Secant, GLM `sec`.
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
 * @brief Cosecant, GLM `csc`.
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
 * @brief Cotangent, GLM `cot`.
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
 * @brief Arc secant, GLM `asec`.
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
 * @brief Arc cosecant, GLM `acsc`.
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
 * @brief Arc cotangent, GLM `acot`.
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
 * @brief Hyperbolic secant, GLM `sech`.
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
 * @brief Hyperbolic cosecant, GLM `csch`.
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
 * @brief Hyperbolic cotangent, GLM `coth`.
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
 * @brief Inverse hyperbolic secant, GLM `asech`.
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
 * @brief Inverse hyperbolic cosecant, GLM `acsch`.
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
 * @brief Inverse hyperbolic cotangent, GLM `acoth`.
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
