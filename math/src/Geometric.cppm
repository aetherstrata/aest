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
import :common;
import :vector;
import :vector_members;
import :vector_traits;

export namespace aest::math
{
/**
 * @brief Dot product, GLSL `dot`.
 * @tparam G A scalar or vector of integers or floating-point numbers
 * @tparam Y The type of @p y, like @p G
 * @param[in] x The first value
 * @param[in] y The second value
 * @return The sum of the products of the components; the product of two
 *         scalars.
 */
template <GenArithmetic G, SameGenType<G> Y>
constexpr ElementTypeOf<G> dot(const G& x, const Y& y)
{
    using T                     = ElementTypeOf<G>;
    constexpr std::size_t count = std::max(detail::size_or_zero<G>(), std::size_t{1});

    // Summed in pairs, (x0y0 + x1y1) + (x2y2 + x3y3), as GLM does: the two
    // halves add independently, and the results match GLM's
    std::array<T, 2> halves{};
    for (std::size_t index = 0; index < count; ++index)
        halves[index / 2] = static_cast<T>(
            halves[index / 2] + detail::component(x, index) * detail::component(y, index));
    return static_cast<T>(halves[0] + halves[1]);
}

/**
 * @brief Cross product of two 3-component vectors, GLSL `cross`.
 * @tparam L The type of @p x, vector-like of 3 components
 * @tparam R The type of @p y, of the same shape
 * @param[in] x The first vector
 * @param[in] y The second vector
 * @return The vector perpendicular to both, of length the area of the
 *         parallelogram they span, by the right-hand rule.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && SIZE_OF<L> == 3 && Arithmetic<ValueTypeOf<L>>)
constexpr VectorOf<L> cross(const L& x, const R& y)
{
    using T = ValueTypeOf<L>;
    return {static_cast<T>(element(x, 1) * element(y, 2) - element(y, 1) * element(x, 2)),
            static_cast<T>(element(x, 2) * element(y, 0) - element(y, 2) * element(x, 0)),
            static_cast<T>(element(x, 0) * element(y, 1) - element(y, 0) * element(x, 1))};
}

/**
 * @brief Squared length, GLM `length2` (GTX norm).
 *
 * Cheaper than length() when only comparing lengths.
 *
 * @tparam G A scalar or vector of integers or floating-point numbers
 * @param[in] x The value
 * @return `dot(x, x)`.
 */
template <GenArithmetic G>
constexpr ElementTypeOf<G> length2(const G& x)
{
    return dot(x, x);
}

/**
 * @brief Length, GLSL `length`.
 *
 * Unlike GLM's `v.length()`, which counts the components, the member
 * `v.length()` of aest::math::Vector calls this function.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return The Euclidean length of @p x; the absolute value of a scalar.
 */
template <GenFloat G>
inline ElementTypeOf<G> length(const G& x)
{
    return std::sqrt(dot(x, x));
}

/**
 * @brief Squared distance between two points, GLM `distance2` (GTX norm).
 * @tparam G A scalar or vector of integers or floating-point numbers
 * @tparam Y The type of @p p1, like @p G
 * @param[in] p0 The first point
 * @param[in] p1 The second point
 * @return `length2(p0 - p1)`.
 */
template <GenArithmetic G, SameGenType<G> Y>
constexpr ElementTypeOf<G> distance2(const G& p0, const Y& p1)
{
    using T = ElementTypeOf<G>;
    return length2(detail::componentwise<T>(std::minus{}, p0, p1));
}

/**
 * @brief Distance between two points, GLSL `distance`.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p p1, like @p G
 * @param[in] p0 The first point
 * @param[in] p1 The second point
 * @return `length(p0 - p1)`.
 */
template <GenFloat G, SameGenType<G> Y>
inline ElementTypeOf<G> distance(const G& p0, const Y& p1)
{
    return std::sqrt(distance2(p0, p1));
}

/**
 * @brief Unit vector in the same direction, GLSL `normalize`.
 *
 * Like GLM, it multiplies by the reciprocal of the length, so a zero
 * vector gives NaN components.
 *
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value, not zero
 * @return @p x divided by its length; the sign of a scalar.
 */
template <GenFloat G>
inline GenTypeOf<G> normalize(const G& x)
{
    using T         = ElementTypeOf<G>;
    const T inverse = T{1} / length(x);
    return detail::componentwise<T>(
        [inverse](const T value) {
            return value * inverse;
        },
        x);
}

/**
 * @brief Orients a normal to face against an incident vector, GLSL
 *        `faceforward`.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam I The type of @p incident, like @p G
 * @tparam N The type of @p reference, like @p G
 * @param[in] normal The normal to orient
 * @param[in] incident The incident vector
 * @param[in] reference The normal that decides the side
 * @return @p normal if `dot(reference, incident) < 0`, otherwise `-normal`.
 */
template <GenFloat G, SameGenType<G> I, SameGenType<G> N>
constexpr GenTypeOf<G> face_forward(const G& normal, const I& incident, const N& reference)
{
    using T           = ElementTypeOf<G>;
    const bool facing = dot(reference, incident) < T{0};
    return detail::componentwise<T>(
        [facing](const T value) {
            return facing ? value : -value;
        },
        normal);
}

/**
 * @brief Reflects an incident vector off a surface, GLSL `reflect`.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam N The type of @p normal, like @p G
 * @param[in] incident The incident vector
 * @param[in] normal The normal of the surface, of unit length
 * @return `incident - 2 * dot(normal, incident) * normal`.
 */
template <GenFloat G, SameGenType<G> N>
constexpr GenTypeOf<G> reflect(const G& incident, const N& normal)
{
    using T            = ElementTypeOf<G>;
    const T projection = dot(normal, incident);
    return detail::componentwise<T>(
        [projection](const T incidentValue, const T normalValue) {
            return incidentValue - normalValue * projection * T{2};
        },
        incident, normal);
}

/**
 * @brief Refracts an incident vector through a surface, GLSL `refract`.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam N The type of @p normal, like @p G
 * @param[in] incident The incident vector, of unit length
 * @param[in] normal The normal of the surface, of unit length
 * @param[in] eta The ratio of the indices of refraction, outside over inside
 * @return The refracted vector; zero on total internal reflection.
 */
template <GenFloat G, SameGenType<G> N>
inline GenTypeOf<G> refract(const G& incident,
                            const N& normal,
                            const std::type_identity_t<ElementTypeOf<G>> eta)
{
    using T            = ElementTypeOf<G>;
    const T projection = dot(normal, incident);
    const T k          = T{1} - eta * eta * (T{1} - projection * projection);
    const T scale      = k >= T{0} ? eta * projection + std::sqrt(k) : T{0};
    const T keep       = k >= T{0} ? eta : T{0};
    return detail::componentwise<T>(
        [keep, scale](const T incidentValue, const T normalValue) {
            return keep * incidentValue - scale * normalValue;
        },
        incident, normal);
}
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief Calls the free functions behind the members of
 *        aest::math::VectorMembers, which need them declared first.
 * @tparam V The vector type
 */
template <typename V>
struct VectorMemberFunctions
{
    /**
     * @brief Calls aest::math::length2().
     * @param[in] vector The vector
     * @return Its squared length.
     */
    static constexpr auto length2(const V& vector) { return math::length2(vector); }

    /**
     * @brief Calls aest::math::length().
     * @param[in] vector The vector
     * @return Its length.
     */
    static inline auto length(const V& vector) { return math::length(vector); }

    /**
     * @brief Calls aest::math::normalize().
     * @param[in] vector The vector
     * @return The unit vector in its direction.
     */
    static inline auto normalize(const V& vector) { return math::normalize(vector); }

    /**
     * @brief Calls aest::math::map().
     * @tparam F The function type
     * @param[in] vector The vector
     * @param[in] function The function, called with each component
     * @return The vector of what @p function returns.
     */
    template <typename F>
    static constexpr auto map(const V& vector, F function)
    {
        return math::map(vector, std::move(function));
    }
};
} // namespace aest::math::detail
