/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Geometric.cppm
 * @brief Partition `aest.math:geometric`: the GLSL geometric functions,
 *        dot(), cross(), length(), normalize(), reflect() and the others.
 *
 * Those that need a square root, length(), distance(), normalize() and
 * refract(), run at run time; the others are `constexpr`.
 */
export module aest.math:geometric;

import std;
import :vector;
import :shape;

export namespace aest::math
{
/**
 * @brief Dot product.
 * @tparam V A vector-like type of integer or floating-point elements
 * @tparam Y The type of @p y, like @p V
 * @param[in] x The first value
 * @param[in] y The second value
 * @return The sum of the products of the components.
 */
template <ArithmeticVectorLike V, SameShape<V> Y>
constexpr ValueTypeOf<V> dot(const V& x, const Y& y)
{
    // Summed in pairs, `(x0 y0 + x1 y1) + (x2 y2 + x3 y3)`, as GLM does, so
    // the results match GLM's and the two halves add independently
    using T = ValueTypeOf<V>;
    std::array<T, 2> halves{};
    for (std::size_t index = 0; index < SIZE_OF<V>; ++index)
        halves[index / 2] = static_cast<T>(halves[index / 2] + x[index] * y[index]);
    return static_cast<T>(halves[0] + halves[1]);
}

/**
 * @brief Cross product of two 3-component vectors.
 * @tparam L The type of @p x, vector-like of 3 components
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The vector perpendicular to both, of length the area of the
 *         parallelogram they span, by the right-hand rule.
 */
template <VectorOfSize<3> L, SameShape<L> R>
requires Arithmetic<ValueTypeOf<L>>
constexpr VectorOf<L> cross(const L& x, const R& y)
{
    using T = ValueTypeOf<L>;
    return {static_cast<T>(x[1] * y[2] - y[1] * x[2]), static_cast<T>(x[2] * y[0] - y[2] * x[0]),
            static_cast<T>(x[0] * y[1] - y[0] * x[1])};
}

/**
 * @brief Cross product of two 2-component vectors: the z of the 3D cross product.
 * @tparam L The type of @p x, vector-like of 2 components
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return `x.x * y.y - x.y * y.x`: the signed area of the parallelogram they
 *         span, positive when @p y lies counterclockwise of @p x.
 */
template <VectorOfSize<2> L, SameShape<L> R>
requires Arithmetic<ValueTypeOf<L>>
constexpr ValueTypeOf<L> cross(const L& x, const R& y)
{
    return static_cast<ValueTypeOf<L>>(x[0] * y[1] - y[0] * x[1]);
}

/**
 * @brief Squared length
 *
 * @note Cheaper than length() when only comparing lengths.
 *
 * @tparam V A vector-like type of integer or floating-point elements
 * @param[in] x The value
 * @return `dot(x, x)`.
 */
template <ArithmeticVectorLike V>
constexpr ValueTypeOf<V> length2(const V& x)
{
    return dot(x, x);
}

/**
 * @brief Length.
 *
 * @remarks GLM's `v.length()` counts the components; aest::math::Vector
 *          has no such member, and its `size()` counts them.
 *
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return The Euclidean length of @p x.
 */
template <FloatVectorLike V>
inline ValueTypeOf<V> length(const V& x)
{
    return std::sqrt(length2(x));
}

/**
 * @brief Squared distance between two points
 * @tparam V A vector-like type of integer or floating-point elements
 * @tparam Y The type of @p p1, like @p V
 * @param[in] p0 The first point
 * @param[in] p1 The second point
 * @return `length2(p0 - p1)`.
 */
template <ArithmeticVectorLike V, SameShape<V> Y>
constexpr ValueTypeOf<V> distance2(const V& p0, const Y& p1)
{
    using T = ValueTypeOf<V>;
    return length2(detail::componentwise<T>(std::minus{}, p0, p1));
}

/**
 * @brief Distance between two points
 * @tparam V A vector-like type of floating-point elements
 * @tparam Y The type of @p p1, like @p V
 * @param[in] p0 The first point
 * @param[in] p1 The second point
 * @return `length(p0 - p1)`.
 */
template <FloatVectorLike V, SameShape<V> Y>
inline ValueTypeOf<V> distance(const V& p0, const Y& p1)
{
    return std::sqrt(distance2(p0, p1));
}

/**
 * @brief Unit vector in the same direction
 *
 * Like GLM, it multiplies by the reciprocal of the length, so a zero
 * vector gives NaN components.
 *
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value, not zero
 * @return @p x divided by its length.
 */
template <FloatVectorLike V>
inline VectorOf<V> normalize(const V& x)
{
    using T         = ValueTypeOf<V>;
    const T inverse = T{1} / length(x);
    return detail::componentwise<T>([inverse](const T value)
    {
        return value * inverse;
    }, x);
}

/**
 * @brief Orients a normal to face against an incident vector
 * @tparam V A vector-like type of floating-point elements
 * @tparam I The type of @p incident, like @p V
 * @tparam N The type of @p reference, like @p V
 * @param[in] normal The normal to orient
 * @param[in] incident The incident vector
 * @param[in] reference The normal that decides the side
 * @return @p normal if `dot(reference, incident) < 0`, otherwise `-normal`.
 */
template <FloatVectorLike V, SameShape<V> I, SameShape<V> N>
constexpr VectorOf<V> face_forward(const V& normal, const I& incident, const N& reference)
{
    using T           = ValueTypeOf<V>;
    const bool facing = dot(reference, incident) < T{0};
    return detail::componentwise<T>([facing](const T value)
    {
        return facing ? value : -value;
    }, normal);
}

/**
 * @brief Reflects an incident vector off a surface
 * @tparam V A vector-like type of floating-point elements
 * @tparam N The type of @p normal, like @p V
 * @param[in] incident The incident vector
 * @param[in] normal The normal of the surface, of unit length
 * @return `incident - 2 * dot(normal, incident) * normal`.
 */
template <FloatVectorLike V, SameShape<V> N>
constexpr VectorOf<V> reflect(const V& incident, const N& normal)
{
    using T            = ValueTypeOf<V>;
    const T projection = dot(normal, incident);
    return detail::componentwise<T>([projection](const T incidentValue, const T normalValue)
    {
        return incidentValue - normalValue * projection * T{2};
    }, incident, normal);
}

/**
 * @brief Refracts an incident vector through a surface
 * @tparam V A vector-like type of floating-point elements
 * @tparam N The type of @p normal, like @p V
 * @param[in] incident The incident vector, of unit length
 * @param[in] normal The normal of the surface, of unit length
 * @param[in] eta The ratio of the indices of refraction, outside over inside
 * @return The refracted vector; zero on total internal reflection.
 */
template <FloatVectorLike V, SameShape<V> N>
inline VectorOf<V> refract(const V& incident,
                           const N& normal,
                           const std::type_identity_t<ValueTypeOf<V>> eta)
{
    using T            = ValueTypeOf<V>;
    const T projection = dot(normal, incident);
    const T k          = T{1} - eta * eta * (T{1} - projection * projection);
    const T scale      = k >= T{0} ? eta * projection + std::sqrt(k) : T{0};
    const T keep       = k >= T{0} ? eta : T{0};
    return detail::componentwise<T>([keep, scale](const T incidentValue, const T normalValue)
    {
        return keep * incidentValue - scale * normalValue;
    }, incident, normal);
}
} // namespace aest::math
