/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Norms.cppm
 * @brief Partition `aest.math:norms`: sums and products of the components,
 *        and norms.
 *
 * The smallest and largest component are `std::ranges::min(v)` and `std::ranges::max(v)`,
 * since vectors are ranges. sum(), product(), l1_norm() and linf_norm() are `constexpr`;
 * the others need `<cmath>`.
 */
export module aest.math:norms;

import std;
import :geometric;
import :vector;
import :shape;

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
 * @brief The sum of the components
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
 * @brief The product of the components: the area or volume of a box of that size.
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
 * @brief The L1 norm: the taxicab or Manhattan length.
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
 * @brief The L2 norm: the Euclidean length, as length().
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
 * @brief The Lp norm for an integer p
 *
 * @remarks Unlike GLM, p is a template argument, and any size of vector works,
 *          where GLM's takes 3 components only.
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
 * @brief The L-infinity norm: the Chebyshev length.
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
} // namespace aest::math
