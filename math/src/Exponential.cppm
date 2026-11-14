/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Exponential.cppm
 * @brief Partition `aest.math:exponential`: the GLSL exponential functions,
 *        pow(), exp(), log(), sqrt() and the others, on scalars and vectors.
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
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @param[in] x The base, not negative
 * @param[in] y The exponent
 * @return @p x raised to @p y, per component.
 */
template <GenFloat G, SameGenType<G> Y>
inline GenTypeOf<G> pow(const G& x, const Y& y)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T base, const T exponent) {
            return std::pow(base, exponent);
        },
        x, y);
}

/**
 * @brief Natural exponential, GLSL `exp`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The exponent
 * @return e raised to @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> exp(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::exp(value);
        },
        x);
}

/**
 * @brief Natural logarithm, GLSL `log`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, positive
 * @return The power of e that gives @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> log(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::log(value);
        },
        x);
}

/**
 * @brief Base-2 exponential, GLSL `exp2`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The exponent
 * @return 2 raised to @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> exp2(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::exp2(value);
        },
        x);
}

/**
 * @brief Base-2 logarithm, GLSL `log2`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, positive
 * @return The power of 2 that gives @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> log2(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::log2(value);
        },
        x);
}

/**
 * @brief Square root, GLSL `sqrt`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, not negative
 * @return The non-negative square root of @p x, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> sqrt(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return std::sqrt(value);
        },
        x);
}

/**
 * @brief Reciprocal square root, GLSL `inversesqrt`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, positive
 * @return `1 / sqrt(x)`, per component.
 */
template <GenFloat G>
inline GenTypeOf<G> inverse_sqrt(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [](const T value) {
            return T{1} / std::sqrt(value);
        },
        x);
}
} // namespace aest::math
