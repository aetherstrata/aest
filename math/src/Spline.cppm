/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Spline.cppm
 * @brief Partition `aest.math:spline`: cubic curves, after GLM's
 *        `gtx/spline`, on scalars and vectors alike.
 *
 * Each curve is a free function, `catmull_rom(p0, p1, p2, p3, t)`, and a
 * small type that keeps the control points, `CatmullRom{p0, p1, p2, p3}(t)`.
 * All are `constexpr`.
 */
export module aest.math:spline;

import std;
import :common;
import :componentwise;
import :vector;
import :vector_like;

export namespace aest::math
{
/**
 * @brief A value a curve passes through: a floating-point scalar or an
 *        aest::math::Vector of floating-point elements, which the curve
 *        types keep.
 * @tparam G The type to check
 */
template <typename G>
concept CurveValue = GenFloat<G> && std::same_as<G, GenTypeOf<G>>;

/// @name Functions
/// @{

/**
 * @brief The Catmull-Rom spline, GLM `catmullRom`: the curve from @p p1 to
 *        @p p2 whose tangents point from the neighbour before to the one
 *        after.
 * @tparam G A scalar or vector-like type of floating-point elements
 * @tparam P1 The type of @p p1, like @p G
 * @tparam P2 The type of @p p2, like @p G
 * @tparam P3 The type of @p p3, like @p G
 * @param[in] p0 The point before the segment
 * @param[in] p1 The start of the segment, at 0
 * @param[in] p2 The end of the segment, at 1
 * @param[in] p3 The point after the segment
 * @param[in] t The position along the segment, 0 to 1
 * @return The point of the curve at @p t.
 */
template <GenFloat G, SameGenType<G> P1, SameGenType<G> P2, SameGenType<G> P3>
constexpr GenTypeOf<G> catmull_rom(const G& p0,
                                   const P1& p1,
                                   const P2& p2,
                                   const P3& p3,
                                   const ElementTypeOf<G> t)
{
    using T    = ElementTypeOf<G>;
    const T t2 = t * t;
    const T t3 = t2 * t;
    const T w0 = -t3 + T{2} * t2 - t;
    const T w1 = T{3} * t3 - T{5} * t2 + T{2};
    const T w2 = T{-3} * t3 + T{4} * t2 + t;
    const T w3 = t3 - t2;
    return detail::componentwise<T>([=](const T a, const T b, const T c, const T d)
    {
        return (w0 * a + w1 * b + w2 * c + w3 * d) * T{0.5};
    }, p0, p1, p2, p3);
}

/**
 * @brief The cubic Hermite spline, GLM `hermite`: the curve between two
 *        points with given tangents.
 *
 * The arguments go point, tangent, point, tangent, as GLM orders them.
 *
 * @tparam G A scalar or vector-like type of floating-point elements
 * @tparam M0 The type of @p m0, like @p G
 * @tparam P1 The type of @p p1, like @p G
 * @tparam M1 The type of @p m1, like @p G
 * @param[in] p0 The start, at 0
 * @param[in] m0 The tangent at the start
 * @param[in] p1 The end, at 1
 * @param[in] m1 The tangent at the end
 * @param[in] t The position along the curve, 0 to 1
 * @return The point of the curve at @p t.
 */
template <GenFloat G, SameGenType<G> M0, SameGenType<G> P1, SameGenType<G> M1>
constexpr GenTypeOf<G> hermite(const G& p0,
                               const M0& m0,
                               const P1& p1,
                               const M1& m1,
                               const ElementTypeOf<G> t)
{
    using T    = ElementTypeOf<G>;
    const T t2 = t * t;
    const T t3 = t2 * t;
    const T h0 = T{2} * t3 - T{3} * t2 + T{1};
    const T h1 = T{-2} * t3 + T{3} * t2;
    const T g0 = t3 - T{2} * t2 + t;
    const T g1 = t3 - t2;
    return detail::componentwise<T>(
        [=](const T start, const T startTangent, const T end, const T endTangent)
    {
        return h0 * start + h1 * end + g0 * startTangent + g1 * endTangent;
    }, p0, m0, p1, m1);
}

/**
 * @brief A cubic polynomial in Horner form, GLM `cubic`:
 *        `a t^3 + b t^2 + c t + d`.
 * @tparam G A scalar or vector-like type of floating-point elements
 * @tparam B The type of @p b, like @p G
 * @tparam C The type of @p c, like @p G
 * @tparam D The type of @p d, like @p G
 * @param[in] a The coefficient of t^3
 * @param[in] b The coefficient of t^2
 * @param[in] c The coefficient of t
 * @param[in] d The constant term, the value at 0
 * @param[in] t The parameter
 * @return `((a t + b) t + c) t + d`.
 */
template <GenFloat G, SameGenType<G> B, SameGenType<G> C, SameGenType<G> D>
constexpr GenTypeOf<G> cubic(const G& a,
                             const B& b,
                             const C& c,
                             const D& d,
                             const ElementTypeOf<G> t)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>(
        [t](const T cubed, const T squared, const T linear, const T constant)
    {
        return ((cubed * t + squared) * t + linear) * t + constant;
    }, a, b, c, d);
}

/**
 * @brief The cubic Bézier curve: from @p p0 toward @p p1 and @p p2, to
 *        @p p3.
 * @tparam G A scalar or vector-like type of floating-point elements
 * @tparam P1 The type of @p p1, like @p G
 * @tparam P2 The type of @p p2, like @p G
 * @tparam P3 The type of @p p3, like @p G
 * @param[in] p0 The start, at 0
 * @param[in] p1 The first control point, along the tangent at the start
 * @param[in] p2 The second control point, along the tangent at the end
 * @param[in] p3 The end, at 1
 * @param[in] t The position along the curve, 0 to 1
 * @return The point of the curve at @p t, by the Bernstein polynomials.
 */
template <GenFloat G, SameGenType<G> P1, SameGenType<G> P2, SameGenType<G> P3>
constexpr GenTypeOf<G> bezier(const G& p0,
                              const P1& p1,
                              const P2& p2,
                              const P3& p3,
                              const ElementTypeOf<G> t)
{
    using T    = ElementTypeOf<G>;
    const T s  = T{1} - t;
    const T b0 = s * s * s;
    const T b1 = T{3} * s * s * t;
    const T b2 = T{3} * s * t * t;
    const T b3 = t * t * t;
    return detail::componentwise<T>([=](const T a, const T b, const T c, const T d)
    {
        return b0 * a + b1 * b + b2 * c + b3 * d;
    }, p0, p1, p2, p3);
}
/// @}

/// @name Curves
/// @{

/**
 * @brief A Catmull-Rom segment with its control points:
 *        `CatmullRom{p0, p1, p2, p3}(t)` is `catmull_rom(p0, p1, p2, p3, t)`.
 * @tparam G The type of the points, a aest::math::CurveValue
 */
template <CurveValue G>
struct CatmullRom
{
    G p0; ///< The point before the segment.
    G p1; ///< The start of the segment, at 0.
    G p2; ///< The end of the segment, at 1.
    G p3; ///< The point after the segment.

    /**
     * @brief The point at a position. @param[in] t The position, 0 to 1
     * @return catmull_rom() of the control points.
     */
    [[nodiscard]] constexpr G operator()(const ElementTypeOf<G> t) const noexcept
    {
        return catmull_rom(p0, p1, p2, p3, t);
    }
};

/**
 * @brief A cubic Hermite curve with its points and tangents:
 *        `Hermite{p0, m0, p1, m1}(t)` is `hermite(p0, m0, p1, m1, t)`.
 * @tparam G The type of the points, a aest::math::CurveValue
 */
template <CurveValue G>
struct Hermite
{
    G p0; ///< The start, at 0.
    G m0; ///< The tangent at the start.
    G p1; ///< The end, at 1.
    G m1; ///< The tangent at the end.

    /**
     * @brief The point at a position. @param[in] t The position, 0 to 1
     * @return hermite() of the points and tangents.
     */
    [[nodiscard]] constexpr G operator()(const ElementTypeOf<G> t) const noexcept
    {
        return hermite(p0, m0, p1, m1, t);
    }
};

/**
 * @brief A cubic polynomial with its coefficients:
 *        `Cubic{a, b, c, d}(t)` is `cubic(a, b, c, d, t)`.
 * @tparam G The type of the coefficients, a aest::math::CurveValue
 */
template <CurveValue G>
struct Cubic
{
    G a; ///< The coefficient of t^3.
    G b; ///< The coefficient of t^2.
    G c; ///< The coefficient of t.
    G d; ///< The constant term, the value at 0.

    /**
     * @brief The value at a parameter. @param[in] t The parameter
     * @return cubic() of the coefficients.
     */
    [[nodiscard]] constexpr G operator()(const ElementTypeOf<G> t) const noexcept
    {
        return cubic(a, b, c, d, t);
    }
};

/**
 * @brief A cubic Bézier curve with its control points:
 *        `Bezier{p0, p1, p2, p3}(t)` is `bezier(p0, p1, p2, p3, t)`.
 * @tparam G The type of the points, a aest::math::CurveValue
 */
template <CurveValue G>
struct Bezier
{
    G p0; ///< The start, at 0.
    G p1; ///< The first control point.
    G p2; ///< The second control point.
    G p3; ///< The end, at 1.

    /**
     * @brief The point at a position. @param[in] t The position, 0 to 1
     * @return bezier() of the control points.
     */
    [[nodiscard]] constexpr G operator()(const ElementTypeOf<G> t) const noexcept
    {
        return bezier(p0, p1, p2, p3, t);
    }
};
/// @}
} // namespace aest::math
