/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Exponential.cppm
 * @brief Partition `aest.math:exponential`: the GLSL exponential functions,
 *        pow(), exp(), log(), sqrt() and the others, on vectors. For scalars,
 *        call `<cmath>`.
 *
 * They call `<cmath>`, which is constexpr in C++26 but not yet on every supported compiler,
 * so they run at run time.
 */
export module aest.math:exponential;

import std;
import :common;

export namespace aest::math
{
/**
 * @brief Power, GLSL `pow`.
 * @tparam V A vector-like type of floating-point elements
 * @tparam Y The type of @p y, like @p V
 * @param[in] x The base, not negative
 * @param[in] y The exponent
 * @return @p x raised to @p y, per component.
 */
template <FloatVectorLike V, SameShape<V> Y>
inline VectorOf<V> pow(const V& x, const Y& y)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T base, const T exponent)
    {
        return std::pow(base, exponent);
    }, x, y);
}

/**
 * @brief Natural exponential, GLSL `exp`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The exponent
 * @return e raised to @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> exp(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::exp(value);
    }, x);
}

/**
 * @brief Natural logarithm, GLSL `log`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, positive
 * @return The power of e that gives @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> log(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::log(value);
    }, x);
}

/**
 * @brief Base-2 exponential, GLSL `exp2`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The exponent
 * @return 2 raised to @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> exp2(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::exp2(value);
    }, x);
}

/**
 * @brief Base-2 logarithm, GLSL `log2`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, positive
 * @return The power of 2 that gives @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> log2(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::log2(value);
    }, x);
}

/**
 * @brief Square root, GLSL `sqrt`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, not negative
 * @return The non-negative square root of @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> sqrt(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::sqrt(value);
    }, x);
}

/**
 * @brief Reciprocal square root, GLSL `inversesqrt`.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, positive
 * @return `1 / sqrt(x)`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> inverse_sqrt(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return T{1} / std::sqrt(value);
    }, x);
}
} // namespace aest::math
