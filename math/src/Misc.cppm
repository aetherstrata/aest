/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Misc.cppm
 * @brief Partition `aest.math:misc`: sums and products of the components,
 *        norms and polar coordinates, after GLM's `gtx/component_wise`,
 *        `gtx/norm` and `gtx/polar_coordinates`.
 *
 * The smallest and largest component, GLM `compMin` and `compMax`, are
 * `std::ranges::min(v)` and `std::ranges::max(v)`, since vectors are ranges.
 * sum(), product(), l1_norm() and linf_norm() are `constexpr`; the others
 * need `<cmath>`.
 */
export module aest.math:misc;

import std;
import :common;
import :geometric;
import :vector;
import :vector_like;

namespace aest::math::detail
{
/**
 * @brief The magnitude of a component, without `std::abs`, which is not
 *        `constexpr` everywhere and takes no unsigned types.
 * @tparam T The element type
 * @param[in] value The component
 * @return `|value|`.
 */
template <Arithmetic T>
constexpr T magnitude(const T value)
{
    if constexpr (std::is_unsigned_v<T>)
        return value;
    else
        return value < T{0} ? static_cast<T>(-value) : value;
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief The sum of the components, GLM `compAdd`.
 * @tparam V A vector-like type of integer or floating-point elements
 * @param[in] v The vector
 * @return `v[0] + v[1] + ...`, from the first component on.
 */
template <ArithmeticVectorLike V>
constexpr ValueTypeOf<V> sum(const V& v)
{
    return [&v]<std::size_t... I>(std::index_sequence<I...>)
    {
        return static_cast<ValueTypeOf<V>>((v[I] + ...));
    }(std::make_index_sequence<SIZE_OF<V>>{});
}

/**
 * @brief The product of the components, GLM `compMul`: the area or volume
 *        of a box of that size.
 * @tparam V A vector-like type of integer or floating-point elements
 * @param[in] v The vector
 * @return `v[0] * v[1] * ...`, from the first component on.
 */
template <ArithmeticVectorLike V>
constexpr ValueTypeOf<V> product(const V& v)
{
    return [&v]<std::size_t... I>(std::index_sequence<I...>)
    {
        return static_cast<ValueTypeOf<V>>((v[I] * ...));
    }(std::make_index_sequence<SIZE_OF<V>>{});
}

/**
 * @brief The L1 norm, GLM `l1Norm`: the taxicab or Manhattan length.
 *
 * The distance of two points is `l1_norm(b - a)`.
 *
 * @tparam V A vector-like type of integer or floating-point elements
 * @param[in] v The vector
 * @return The sum of the magnitudes of the components.
 */
template <ArithmeticVectorLike V>
constexpr ValueTypeOf<V> l1_norm(const V& v)
{
    return [&v]<std::size_t... I>(std::index_sequence<I...>)
    {
        return static_cast<ValueTypeOf<V>>((detail::magnitude(v[I]) + ...));
    }(std::make_index_sequence<SIZE_OF<V>>{});
}

/**
 * @brief The L2 norm, GLM `l2Norm`: the Euclidean length, as length().
 * @tparam V A vector-like type of floating-point elements
 * @param[in] v The vector
 * @return `length(v)`.
 */
template <FloatVectorLike V>
inline ValueTypeOf<V> l2_norm(const V& v)
{
    return length(v);
}

/**
 * @brief The Lp norm for an integer p, GLM `lxNorm`.
 *
 * Unlike GLM, p is a template argument, and any size of vector works,
 * where GLM's takes 3 components only.
 *
 * @tparam P The power, 1 or more
 * @tparam V A vector-like type of floating-point elements
 * @param[in] v The vector
 * @return `(|v[0]|^P + |v[1]|^P + ...)^(1/P)`.
 */
template <std::size_t P, FloatVectorLike V>
    requires(P >= 1)
inline ValueTypeOf<V> lx_norm(const V& v)
{
    using T           = ValueTypeOf<V>;
    const auto raised = [](const T value)
    {
        const T base = detail::magnitude(value);
        T result     = base;
        for (std::size_t power = 1; power < P; ++power)
            result *= base;
        return result;
    };
    const T total = [&]<std::size_t... I>(std::index_sequence<I...>)
    {
        return (raised(v[I]) + ...);
    }(std::make_index_sequence<SIZE_OF<V>>{});
    if constexpr (P == 1)
        return total;
    else if constexpr (P == 2)
        return std::sqrt(total);
    else
        return std::pow(total, T{1} / static_cast<T>(P));
}

/**
 * @brief The L-infinity norm, GLM `lMaxNorm`: the Chebyshev length.
 * @tparam V A vector-like type of integer or floating-point elements
 * @param[in] v The vector
 * @return The largest magnitude of the components.
 */
template <ArithmeticVectorLike V>
constexpr ValueTypeOf<V> linf_norm(const V& v)
{
    using T = ValueTypeOf<V>;
    T result{};
    for (const T component : VectorOf<V>{v})
        result = std::max(result, detail::magnitude(component));
    return result;
}

/**
 * @brief Polar coordinates of a 3D point, GLM `polar`: what euclidean()
 *        turns back into it.
 *
 * Unlike GLM, whose third component is the xz distance of the unit vector,
 * here it is the length, so `euclidean(polar(p)) == p`.
 *
 * @tparam V The type of @p p, vector-like of 3 floating-point elements
 * @param[in] p The point, not the origin
 * @return The latitude, the angle above the xz plane, -pi/2 to pi/2; the
 *         longitude, the angle about y from +z toward +x, -pi to pi; and the
 *         distance from the origin.
 */
template <FloatVectorLike V>
    requires(SIZE_OF<V> == 3)
inline VectorOf<V> polar(const V& p)
{
    using T              = ValueTypeOf<V>;
    const auto [x, y, z] = VectorOf<V>{p};
    const T radius       = length(p);
    return {std::asin(std::clamp(y / radius, T{-1}, T{1})), std::atan2(x, z), radius};
}

/**
 * @brief The unit vector of a latitude and a longitude, GLM `euclidean`.
 * @tparam V The type of @p angles, vector-like of 2 floating-point elements
 * @param[in] angles The latitude and the longitude, in radians, as polar()
 *                   gives them
 * @return The point on the unit sphere.
 */
template <FloatVectorLike V>
    requires(SIZE_OF<V> == 2)
inline Vec3<ValueTypeOf<V>> euclidean(const V& angles)
{
    using T                          = ValueTypeOf<V>;
    const auto [latitude, longitude] = VectorOf<V>{angles};
    const T cosLatitude              = std::cos(latitude);
    return {cosLatitude * std::sin(longitude), std::sin(latitude),
            cosLatitude * std::cos(longitude)};
}

/**
 * @brief The point of polar coordinates, as polar() gives them.
 * @tparam V The type of @p coordinates, vector-like of 3 floating-point
 *           elements
 * @param[in] coordinates The latitude and the longitude, in radians, and the
 *                        distance from the origin
 * @return The point.
 */
template <FloatVectorLike V>
    requires(SIZE_OF<V> == 3)
inline VectorOf<V> euclidean(const V& coordinates)
{
    using T                                  = ValueTypeOf<V>;
    const auto [latitude, longitude, radius] = VectorOf<V>{coordinates};
    return euclidean(Vec2<T>{latitude, longitude}) * radius;
}
} // namespace aest::math
