/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Transform.cppm
 * @brief Partition `aest.math:transform`: the transform pipeline,
 *        `point(p) | translate(t) | rotate(a, up) | scale(s)`, and look_at().
 *
 * `x | a | b` applies `a`, then `b`. translate(), scale(), rotate() and
 * shear() build typed stages; `|` chains them lazily, so each applies,
 * inverts and folds by its own rule, and `.matrix()` folds a chain into one
 * matrix. Vectors say what they stand for: point(), direction() or normal().
 * Everything is `constexpr` but rotate() and look_at(), which need
 * `<cmath>`.
 */
export module aest.math:transform;

import std;
import :constants;
import :conventions;
import :geometric;
import :intersect;
import :kinds;
import :matrix;
import :stages;
import :vector;
import :shape;

namespace aest::math::detail
{
/**
 * @brief The element type of a value built from components
 *
 * @p T when the caller names it, otherwise the common type of the components
 * and `float`, so integers give `float` and a `double` gives `double`.
 *
 * @tparam T The element type the caller chose, or `void` to deduce it
 * @tparam A The types of the components
 */
template <typename T, typename... A>
using DeducedType = std::conditional_t<std::is_void_v<T>, std::common_type_t<float, A...>, T>;
} // namespace aest::math::detail

export namespace aest::math
{
/// @name Building stages
/// @{

/**
 * @brief The translation stage: `point(p) | translate(t)`.
 * @tparam V The type of @p offset, vector-like of 2 components for 2D or 3 for 3D
 * @param[in] offset How far to move points
 * @return The stage.
 */
template <VectorOfSize<2, 3> V>
requires Arithmetic<ValueTypeOf<V>>
constexpr Translation<ValueTypeOf<V>, SIZE_OF<V>> translate(const V& offset)
{
    return {offset};
}

/**
 * @brief The translation stage from its components: `translate(0, 0, radius)`
 *        is `translate(Vec3<float>{0, 0, radius})`.
 *
 * The element type is @p T when named, `translate<std::int32_t>(1, 2, 3)`
 * for an integer stage, otherwise the common type of the components and
 * `float`: `float` for integers and `float`, `double` when one is `double`.
 *
 * @tparam T The element type, or `void`, the default, to deduce it
 * @tparam X The type of @p x, an integer or floating-point type
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise: none for 2D, one for 3D
 * @param[in] x How far to move along x
 * @param[in] y How far to move along y
 * @param[in] z How far to move along z, in 3D
 * @return The stage, 2D or 3D.
 */
template <typename T = void, Arithmetic X, Arithmetic Y, Arithmetic... Z>
requires((std::is_void_v<T> || Arithmetic<T>) && sizeof...(Z) <= 1)
constexpr Translation<detail::DeducedType<T, X, Y, Z...>, 2 + sizeof...(Z)> translate(const X x,
                                                                                      const Y y,
                                                                                      const Z... z)
{
    using E = detail::DeducedType<T, X, Y, Z...>;
    return {
        Vector<E, 2 + sizeof...(Z)>{static_cast<E>(x), static_cast<E>(y), static_cast<E>(z)...}};
}

/**
 * @brief The scale stage: `point(p) | scale(s)`.
 * @tparam V The type of @p factors, vector-like of 2 components for 2D or 3 for 3D
 * @param[in] factors The scale factor of each axis
 * @return The stage.
 */
template <VectorOfSize<2, 3> V>
requires Arithmetic<ValueTypeOf<V>>
constexpr Scaling<ValueTypeOf<V>, SIZE_OF<V>> scale(const V& factors)
{
    return {factors};
}

/**
 * @brief The scale stage from its factors: `scale(2, 1, 1)` is
 *        `scale(Vec3<float>{2, 1, 1})`, with the element type @p T or deduced as
 *        for translate().
 * @tparam T The element type, or `void`, the default, to deduce it
 * @tparam X The type of @p x, an integer or floating-point type
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise: none for 2D, one for 3D
 * @param[in] x The scale factor of x
 * @param[in] y The scale factor of y
 * @param[in] z The scale factor of z, in 3D
 * @return The stage, 2D or 3D.
 */
template <typename T = void, Arithmetic X, Arithmetic Y, Arithmetic... Z>
requires((std::is_void_v<T> || Arithmetic<T>) && sizeof...(Z) <= 1)
constexpr Scaling<detail::DeducedType<T, X, Y, Z...>, 2 + sizeof...(Z)> scale(const X x,
                                                                              const Y y,
                                                                              const Z... z)
{
    using E = detail::DeducedType<T, X, Y, Z...>;
    return {
        Vector<E, 2 + sizeof...(Z)>{static_cast<E>(x), static_cast<E>(y), static_cast<E>(z)...}};
}

/**
 * @brief The 2D rotation stage
 * @tparam T The element type, a floating-point type
 * @param[in] angle The angle in radians, counterclockwise about the origin
 * @return The stage.
 */
template <std::floating_point T>
inline Rotation<T, 2> rotate(const T angle)
{
    const T cosine = std::cos(angle);
    const T sine   = std::sin(angle);
    return {Mat2<T>{Vec2<T>{cosine, sine}, Vec2<T>{-sine, cosine}}};
}

/**
 * @brief The 3D rotation stage
 * @tparam V The type of @p axis, vector-like of 3 floating-point elements
 * @param[in] angle The angle in radians, counterclockwise looking down
 *                  @p axis toward the origin
 * @param[in] axis The axis of rotation, of any non-zero length
 * @return The stage.
 */
template <VectorOfSize<3> V>
requires std::floating_point<ValueTypeOf<V>>
inline Rotation<ValueTypeOf<V>, 3> rotate(const ValueTypeOf<V> angle, const V& axis)
{
    using T            = ValueTypeOf<V>;
    const T cosine     = std::cos(angle);
    const T sine       = std::sin(angle);
    const Vec3<T> unit = normalize(axis);
    const Vec3<T> temp = (T{1} - cosine) * unit;

    const auto [x, y, z]    = unit;
    const auto [tx, ty, tz] = temp;

    // Columns of the rotation matrix, by Rodrigues' formula
    return {Mat3<T>{Vec3<T>{cosine + tx * x, tx * y + sine * z, tx * z - sine * y},
                    Vec3<T>{ty * x - sine * z, cosine + ty * y, ty * z + sine * x},
                    Vec3<T>{tz * x + sine * y, tz * y - sine * x, cosine + tz * z}}};
}

/**
 * @brief The 3D rotation stage about an axis given by its components:
 *        `rotate(angle, 0, 1, 0)` is `rotate(angle, Vec3<float>{0, 1, 0})`.
 * @tparam T The element type, the floating-point type of @p angle
 * @tparam X The type of @p x, an integer or floating-point type
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise
 * @param[in] angle The angle in radians, counterclockwise looking down the
 *                  axis toward the origin
 * @param[in] x The x of the axis
 * @param[in] y The y of the axis
 * @param[in] z The z of the axis; the axis may have any non-zero length
 * @return The stage.
 */
template <std::floating_point T, Arithmetic X, Arithmetic Y, Arithmetic Z>
inline Rotation<T, 3> rotate(const T angle, const X x, const Y y, const Z z)
{
    return rotate(angle, Vec3<T>{static_cast<T>(x), static_cast<T>(y), static_cast<T>(z)});
}

/**
 * @brief The 3D rotation stage that turns one direction onto another, the
 *        shortest way: about their cross product, by the angle between them.
 *
 * It takes no angle, so it needs no `sin`, `cos` or `acos`: the dot and the
 * cross product of the directions already hold the cosine and sine of the
 * angle. `rotate(modelUp, normal) | translate(hit)` stands a model built
 * along `modelUp` on a surface. For opposite directions, every axis
 * perpendicular to them is as short; it turns a half turn about one.
 *
 * @tparam V The type of @p from, vector-like of 3 floating-point elements
 * @tparam U The type of @p to, of the same shape
 * @param[in] from The direction to turn from, of any non-zero length
 * @param[in] to The direction to turn onto, of any non-zero length
 * @return The stage, turning @p from onto @p to and keeping its length.
 */
template <VectorOfSize<3> V, SameShape<V> U>
requires std::floating_point<ValueTypeOf<V>>
inline Rotation<ValueTypeOf<V>, 3> rotate(const V& from, const U& to)
{
    using T = ValueTypeOf<V>;
    const Vec3<T> f{from};
    const Vec3<T> g{to};

    // The cosine and sine of the angle, scaled by the product of the lengths
    const Vec3<T> axis  = cross(f, g);
    const T cosine      = dot(f, g);
    const T sineSquared = length2(axis);
    const T lengths     = std::sqrt(cosine * cosine + sineSquared);
    const T tolerance   = lengths * EPSILON<T> * T{4};

    if (cosine < T{0} && sineSquared <= tolerance * tolerance)
    {
        // Opposite: 2 n n^T - I, a half turn about n, perpendicular to `f`
        // through the coordinate axis least aligned with it
        const T mx           = std::abs(f.x());
        const T my           = std::abs(f.y());
        const T mz           = std::abs(f.z());
        const Vec3<T> other  = mx <= my && mx <= mz ? Vec3<T>{T{1}, T{0}, T{0}}
                                                    : (my <= mz ? Vec3<T>{T{0}, T{1}, T{0}}
                                                                : Vec3<T>{T{0}, T{0}, T{1}});
        const Vec3<T> half   = normalize(cross(f, other));
        const auto [a, b, c] = half * T{2};
        return {Mat3<T>{Vec3<T>{a * half.x() - T{1}, a * half.y(), a * half.z()},
                        Vec3<T>{b * half.x(), b * half.y() - T{1}, b * half.z()},
                        Vec3<T>{c * half.x(), c * half.y(), c * half.z() - T{1}}}};
    }

    // The weight of v v^T is (1 - c) / s^2. Up to a quarter turn it is
    // 1 / (1 + c); past it, 1 + c cancels and (1 - c) / s^2 does not. One
    // division serves both the weight and the scaling to unit length.
    const bool near      = cosine >= T{0};
    const T denominator  = near ? lengths + cosine : sineSquared;
    const T numerator    = near ? T{1} : lengths - cosine;
    const T reciprocal   = T{1} / (lengths * denominator);
    const T inverse      = denominator * reciprocal;
    const T weight       = numerator * reciprocal;
    const T unitCosine   = cosine * inverse;
    const auto [x, y, z] = axis * inverse;

    // Columns of c I + [v]x + (1 - c) / s^2 v v^T, by Rodrigues' formula
    // with the unit axis times the sine as v
    const T wx = weight * axis.x();
    const T wy = weight * axis.y();
    const T wz = weight * axis.z();
    return {Mat3<T>{Vec3<T>{unitCosine + wx * axis.x(), wx * axis.y() + z, wx * axis.z() - y},
                    Vec3<T>{wx * axis.y() - z, unitCosine + wy * axis.y(), wy * axis.z() + x},
                    Vec3<T>{wx * axis.z() + y, wy * axis.z() - x, unitCosine + wz * axis.z()}}};
}

/**
 * @brief The 3D shear stage about a point
 *
 * Each coordinate moves by the others' distances from @p point, scaled:
 * `x' = x + lambdaX[0] (y - point.y) + lambdaX[1] (z - point.z)`, and so on,
 * so @p point stays in place.
 *
 * @note GLM translates by `-(lambdaX[0] + lambdaX[1]) * point.x` and the
 *       like, which moves @p point unless its coordinates are equal; here
 *       it stays.
 *
 * @tparam P The type of @p point, vector-like of 3 elements
 * @tparam X The type of @p lambdaX, vector-like of 2 elements of the same type
 * @tparam Y The type of @p lambdaY, like @p X
 * @tparam Z The type of @p lambdaZ, like @p X
 * @param[in] point The point that stays in place
 * @param[in] lambdaX The factors of y and z added to x
 * @param[in] lambdaY The factors of x and z added to y
 * @param[in] lambdaZ The factors of x and y added to z
 * @return The stage, an aest::math::Affine.
 */
template <VectorOfSize<3> P, VectorOfSize<2> X, SameShape<X> Y, SameShape<X> Z>
requires(Arithmetic<ValueTypeOf<P>> && std::same_as<ValueTypeOf<X>, ValueTypeOf<P>>)
constexpr Affine<ValueTypeOf<P>, 3> shear(const P& point,
                                          const X& lambdaX,
                                          const Y& lambdaY,
                                          const Z& lambdaZ)
{
    using T                 = ValueTypeOf<P>;
    const auto [xy, xz]     = lambdaX;
    const auto [yx, yz]     = lambdaY;
    const auto [zx, zy]     = lambdaZ;
    const auto [px, py, pz] = point;

    return {Mat3<T>::from_rows({T{1}, xy, xz}, {yx, T{1}, yz}, {zx, zy, T{1}}),
            Vec3<T>{static_cast<T>(-(xy * py + xz * pz)), static_cast<T>(-(yx * px + yz * pz)),
                    static_cast<T>(-(zx * px + zy * py))}};
}

/**
 * @brief The 2D shear stage about a point
 *
 * `x' = x + lambdaX (y - point.y)` and `y' = y + lambdaY (x - point.x)`, so
 * @p point stays in place.
 *
 * @tparam P The type of @p point, vector-like of 2 elements
 * @param[in] point The point that stays in place
 * @param[in] lambdaX The factor of y added to x
 * @param[in] lambdaY The factor of x added to y
 * @return The stage, an aest::math::Affine.
 */
template <VectorOfSize<2> P>
requires Arithmetic<ValueTypeOf<P>>
constexpr Affine<ValueTypeOf<P>, 2> shear(const P& point,
                                          const ValueTypeOf<P> lambdaX,
                                          const ValueTypeOf<P> lambdaY)
{
    using T             = ValueTypeOf<P>;
    const auto [px, py] = point;
    return {Mat2<T>::from_rows({T{1}, lambdaX}, {lambdaY, T{1}}),
            Vec2<T>{static_cast<T>(-(lambdaX * py)), static_cast<T>(-(lambdaY * px))}};
}

/**
 * @brief The 2D shear stage from components: `shear(px, py, lambdaX,
 *        lambdaY)` is `shear(Vec2<float>{px, py}, lambdaX, lambdaY)`.
 *
 * The element type is @p T when named, otherwise deduced as for
 * translate().
 *
 * @tparam T The element type, or `void`, the default, to deduce it
 * @tparam X The type of @p pointX, an integer or floating-point type
 * @tparam Y The type of @p pointY, likewise
 * @tparam LX The type of @p lambdaX, likewise
 * @tparam LY The type of @p lambdaY, likewise
 * @param[in] pointX The x of the point that stays in place
 * @param[in] pointY The y of the point that stays in place
 * @param[in] lambdaX The factor of y added to x
 * @param[in] lambdaY The factor of x added to y
 * @return The stage, an aest::math::Affine.
 */
template <typename T = void, Arithmetic X, Arithmetic Y, Arithmetic LX, Arithmetic LY>
requires(std::is_void_v<T> || Arithmetic<T>)
constexpr Affine<detail::DeducedType<T, X, Y, LX, LY>, 2> shear(const X pointX,
                                                                const Y pointY,
                                                                const LX lambdaX,
                                                                const LY lambdaY)
{
    using E = detail::DeducedType<T, X, Y, LX, LY>;
    return shear(Vec2<E>{static_cast<E>(pointX), static_cast<E>(pointY)}, static_cast<E>(lambdaX),
                 static_cast<E>(lambdaY));
}

/**
 * @brief The stage that projects onto the line (2D) or plane (3D) through
 *        the origin perpendicular to a normal.
 *
 * @remarks Unlike GLM, the normal needs no normalizing. The stage is singular:
 *          its inverse() is not finite.
 *
 * @tparam V The type of @p normal, vector-like of 2 or 3 floating-point
 *           elements
 * @param[in] normal The normal of the line or plane, of any non-zero length
 * @return The stage, an aest::math::Affine of linear part `I - n n^T`.
 */
template <VectorOfSize<2, 3> V>
requires std::floating_point<ValueTypeOf<V>>
inline Affine<ValueTypeOf<V>, SIZE_OF<V>> flatten(const V& normal)
{
    using T                 = ValueTypeOf<V>;
    constexpr std::size_t N = SIZE_OF<V>;
    const Vector<T, N> unit = normalize(normal);
    return {Matrix<T, N, N>::identity() - outer_product(unit, unit), Vector<T, N>{}};
}

/**
 * @brief The flatten() stage from the components of the normal:
 *        `flatten(0, 0, 1)` is `flatten(Vec3<float>{0, 0, 1})`.
 *
 * The element type is @p T when named, otherwise deduced as for translate().
 *
 * @tparam T The element type, a floating-point type, or `void`, the
 *           default, to deduce it
 * @tparam X The type of @p x, an integer or floating-point type
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise: none for 2D, one for 3D
 * @param[in] x The x of the normal
 * @param[in] y The y of the normal
 * @param[in] z The z of the normal, in 3D; the normal may have any non-zero
 *              length
 * @return The stage, 2D or 3D, that projects onto the line or plane across it.
 */
template <typename T = void, Arithmetic X, Arithmetic Y, Arithmetic... Z>
requires((std::is_void_v<T> || std::floating_point<T>) && sizeof...(Z) <= 1)
inline Affine<detail::DeducedType<T, X, Y, Z...>, 2 + sizeof...(Z)> flatten(const X x,
                                                                            const Y y,
                                                                            const Z... z)
{
    using E = detail::DeducedType<T, X, Y, Z...>;
    return flatten(
        Vector<E, 2 + sizeof...(Z)>{static_cast<E>(x), static_cast<E>(y), static_cast<E>(z)...});
}

/**
 * @brief The stage that mirrors across the line (2D) or plane (3D) through
 *        the origin perpendicular to a normal.
 *
 * @remarks Unlike GLM, the normal needs no normalizing. The stage is its own inverse.
 *
 * @tparam V The type of @p normal, vector-like of 2 or 3 floating-point
 *           elements
 * @param[in] normal The normal of the mirror, of any non-zero length
 * @return The stage, an aest::math::Affine of linear part `I - 2 n n^T`.
 */
template <VectorOfSize<2, 3> V>
requires std::floating_point<ValueTypeOf<V>>
inline Affine<ValueTypeOf<V>, SIZE_OF<V>> mirror(const V& normal)
{
    using T                 = ValueTypeOf<V>;
    constexpr std::size_t N = SIZE_OF<V>;
    const Vector<T, N> unit = normalize(normal);
    return {Matrix<T, N, N>::identity() - outer_product(unit, unit * T{2}), Vector<T, N>{}};
}

/**
 * @brief The mirror() stage from the components of the normal:
 *        `mirror(0, 0, 1)` is `mirror(Vec3<float>{0, 0, 1})`.
 *
 * @remarks The element type is @p T when named, otherwise deduced as for
 *          translate().
 *
 * @tparam T The element type, a floating-point type, or `void`, the
 *           default, to deduce it
 * @tparam X The type of @p x, an integer or floating-point type
 * @tparam Y The type of @p y, likewise
 * @tparam Z The type of @p z, likewise: none for 2D, one for 3D
 * @param[in] x The x of the normal
 * @param[in] y The y of the normal
 * @param[in] z The z of the normal, in 3D; the normal may have any non-zero
 *              length
 * @return The stage, 2D or 3D, that mirrors across the line or plane across it.
 */
template <typename T = void, Arithmetic X, Arithmetic Y, Arithmetic... Z>
requires((std::is_void_v<T> || std::floating_point<T>) && sizeof...(Z) <= 1)
inline Affine<detail::DeducedType<T, X, Y, Z...>, 2 + sizeof...(Z)> mirror(const X x,
                                                                           const Y y,
                                                                           const Z... z)
{
    using E = detail::DeducedType<T, X, Y, Z...>;
    return mirror(
        Vector<E, 2 + sizeof...(Z)>{static_cast<E>(x), static_cast<E>(y), static_cast<E>(z)...});
}

/**
 * @brief A matrix known to be affine, as a stage: it skips the division by
 *        `w` that a plain matrix in a chain makes.
 * @tparam T The element type
 * @tparam Size The size of the matrix: 3 for 2D, 4 for 3D
 * @param[in] transform The matrix, whose last row is (0, ..., 0, 1)
 * @return The stage, an aest::math::Affine.
 */
template <typename T, std::size_t Size>
requires(Size == 3 || Size == 4)
constexpr Affine<T, Size - 1> affine(const Matrix<T, Size, Size>& transform)
{
    return {Matrix<T, Size - 1, Size - 1>{transform}, Vector<T, Size - 1>{transform[Size - 1]}};
}

/**
 * @brief The inverse stage, undoing each step exactly in reverse order:
 *        `point(p) | model | inverse(model)` gives `p` back.
 *
 * Use it as the other factories, translate() or rotate(); a stage provides
 * the `.inverse()` member this calls, which a custom stage implements to be
 * invertible.
 * @tparam S The stage type
 * @param[in] stage The stage
 * @return `stage.inverse()`.
 */
template <TransformStage S>
constexpr auto inverse(const S& stage)
{
    return stage.inverse();
}
/// @}
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief Moves a value of a kind through a stage, by the kind's rule.
 * @tparam K The kind template
 * @tparam T The element type
 * @tparam N The dimension
 * @tparam S The stage type
 * @param[in] value The value
 * @param[in] stage The stage
 * @return The moved value, of the same kind.
 */
template <template <typename, std::size_t> typename K, typename T, std::size_t N, typename S>
constexpr K<T, N> apply(const K<T, N>& value, const S& stage)
{
    if constexpr (std::same_as<K<T, N>, Point<T, N>>)
        return K<T, N>{stage.point(value)};
    else if constexpr (std::same_as<K<T, N>, Direction<T, N>>)
        return K<T, N>{stage.direction(value)};
    else if constexpr (std::same_as<K<T, N>, Normal<T, N>>)
        return K<T, N>{stage.normal(value)};
    else
        static_assert(false, "unknown kind: use Point, Direction or Normal");
}
} // namespace aest::math::detail

export namespace aest::math
{
/// @name The pipe: `x | a | b` applies @p a, then @p b
/// @{

/**
 * @brief Moves a point, a direction or a normal through a stage, keeping
 *        its kind: `point(p) | translate(t) | rotate(a, up)`.
 *
 * A plain `Vec3` does not compile here: mark it with point(), direction()
 * or normal(), or pass a `Vec4` with its `w`.
 *
 * @tparam K The kind: aest::math::Point, aest::math::Direction or
 *           aest::math::Normal
 * @tparam T The element type
 * @tparam N The dimension
 * @tparam S The stage type, of the same element type and dimension
 * @param[in] value The value
 * @param[in] stage The stage
 * @return The moved value, of the same kind.
 */
template <template <typename, std::size_t> typename K, typename T, std::size_t N, TransformStage S>
requires(detail::IS_KIND<K<T, N>> && std::same_as<typename S::ValueType, T> && S::DIMENSION == N)
constexpr K<T, N> operator|(const K<T, N>& value, const S& stage)
{
    return detail::apply(value, stage);
}

/**
 * @brief Moves homogeneous coordinates through a stage, as a matrix would:
 *        `w = 1` for a point, `w = 0` for a direction.
 * @tparam V The type of @p value: exactly an aest::math::Vector, of one
 *           more component than the dimension of @p stage, so that a 3D
 *           point is not taken for 2D homogeneous coordinates
 * @tparam S The stage type
 * @param[in] value The homogeneous coordinates
 * @param[in] stage The stage
 * @return The moved coordinates, not divided by `w`.
 */
template <typename V, TransformStage S>
requires(std::same_as<V, VectorOf<V>> && std::same_as<typename S::ValueType, ValueTypeOf<V>>
         && S::DIMENSION + 1 == SIZE_OF<V>)
constexpr V operator|(const V& value, const S& stage)
{
    return stage.homogeneous(value);
}

/**
 * @brief Chains two stages: `translate(t) | rotate(a, up)` applies the
 *        translation, then the rotation.
 * @tparam A The first stage type
 * @tparam B The second stage type, of the same element type and dimension
 * @param[in] first The stage applied first
 * @param[in] second The stage applied second
 * @return The chain of both.
 */
template <TransformStage A, TransformStage B>
requires(std::same_as<typename A::ValueType, typename B::ValueType> && A::DIMENSION == B::DIMENSION)
constexpr Chain<A, B> operator|(const A& first, const B& second)
{
    return {first, second};
}

/**
 * @brief Chains a matrix, such as a projection, before a stage.
 * @tparam T The element type
 * @tparam Size The size of the matrix: 3 for 2D, 4 for 3D
 * @tparam S The stage type
 * @param[in] first The matrix, applied first
 * @param[in] second The stage, applied second
 * @return The chain of both.
 */
template <std::floating_point T, std::size_t Size, TransformStage S>
requires((Size == 3 || Size == 4)
         && std::same_as<typename S::ValueType, T> && S::DIMENSION + 1 == Size)
constexpr Chain<Homogeneous<T, Size - 1>, S> operator|(const Matrix<T, Size, Size>& first,
                                                       const S& second)
{
    return {{first}, second};
}

/**
 * @brief Chains a matrix, such as a projection, after a stage: `model | view | projection`.
 * @tparam S The stage type
 * @tparam T The element type
 * @tparam Size The size of the matrix: 3 for 2D, 4 for 3D
 * @param[in] first The stage, applied first
 * @param[in] second The matrix, applied second
 * @return The chain of both.
 */
template <TransformStage S, std::floating_point T, std::size_t Size>
requires((Size == 3 || Size == 4)
         && std::same_as<typename S::ValueType, T> && S::DIMENSION + 1 == Size)
constexpr Chain<S, Homogeneous<T, Size - 1>> operator|(const S& first,
                                                       const Matrix<T, Size, Size>& second)
{
    return {first, {second}};
}

/**
 * @brief Moves a point, a direction or a normal through a matrix; a point
 *        divides by `w`, so a projection gives normalized device coordinates.
 * @tparam K The kind
 * @tparam T The element type
 * @tparam N The dimension
 * @tparam Size The size of the matrix, `N + 1`
 * @param[in] value The value
 * @param[in] transform The matrix
 * @return The moved value, of the same kind.
 */
template <template <typename, std::size_t> typename K,
          std::floating_point T,
          std::size_t N,
          std::size_t Size>
requires(detail::IS_KIND<K<T, N>> && Size == N + 1)
constexpr K<T, N> operator|(const K<T, N>& value, const Matrix<T, Size, Size>& transform)
{
    return detail::apply(value, Homogeneous<T, N>{transform});
}

/**
 * @brief Moves homogeneous coordinates through a matrix: `transform * value`.
 * @tparam V The type of @p value: exactly `Vector<T, Size>`, so that a 3D
 *           point is not taken for 2D homogeneous coordinates
 * @tparam T The element type
 * @tparam Size The size of the vector and the matrix
 * @param[in] value The homogeneous coordinates
 * @param[in] transform The matrix
 * @return `transform * value`.
 */
template <typename V, Arithmetic T, std::size_t Size>
requires(std::same_as<V, Vector<T, Size>> && (Size == 3 || Size == 4))
constexpr Vector<T, Size> operator|(const V& value, const Matrix<T, Size, Size>& transform)
{
    return transform * value;
}

/**
 * @brief Chains two matrices: `view | projection` is `projection * view`.
 * @tparam T The element type
 * @tparam Size The size of the matrices
 * @param[in] first The matrix applied first
 * @param[in] second The matrix applied second
 * @return `second * first`.
 */
template <Arithmetic T, std::size_t Size>
requires(Size == 3 || Size == 4)
constexpr Matrix<T, Size, Size> operator|(const Matrix<T, Size, Size>& first,
                                          const Matrix<T, Size, Size>& second)
{
    return second * first;
}

/// @}
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The dimension of a shape that moves through the pipe by the kinds
 *        of its parts, aest::math::Ray, aest::math::Line,
 *        aest::math::Segment, aest::math::Plane or aest::math::Triangle,
 *        when its elements are of type @p T; 0 for any other type.
 * @tparam G The type
 * @tparam T The element type it must have
 */
template <typename G, typename T>
inline constexpr std::size_t PIPED_DIMENSION = 0;

/**
 * @brief A ray pipes in its dimension.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr std::size_t PIPED_DIMENSION<Ray<T, N>, T> = N;

/**
 * @brief A line pipes in its dimension.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr std::size_t PIPED_DIMENSION<Line<T, N>, T> = N;

/**
 * @brief A segment pipes in its dimension.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr std::size_t PIPED_DIMENSION<Segment<T, N>, T> = N;

/**
 * @brief A plane pipes in its dimension.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr std::size_t PIPED_DIMENSION<Plane<T, N>, T> = N;

/**
 * @brief A triangle pipes in 3D.
 * @tparam T The element type
 */
template <typename T>
inline constexpr std::size_t PIPED_DIMENSION<Triangle<T>, T> = 3;

/**
 * @brief A stage that works on the elements and in the dimension of a shape.
 * @tparam S The stage type
 * @tparam T The element type of the shape
 * @tparam N The dimension of the shape
 */
template <typename S, typename T, std::size_t N>
concept StageFor = TransformStage<S> && std::same_as<typename S::ValueType, T> && S::DIMENSION == N;
} // namespace aest::math::detail

export namespace aest::math
{
/// @name Shapes through the pipe
/// Each part of a shape moves by its kind: `ray | model` moves the origin
/// as a point and the direction as a direction. A sphere has no pipe: a
/// scale that differs along the axes makes it an ellipsoid.
/// @{

/**
 * @brief Moves a ray through a stage: its origin as a point, its direction
 *        as a direction.
 * @tparam T The element type
 * @tparam N The dimension
 * @tparam S The stage type, of the same element type and dimension
 * @param[in] ray The ray
 * @param[in] stage The stage
 * @return The moved ray, whose points are the moved points of @p ray at
 *         the same parameters.
 */
template <std::floating_point T, std::size_t N, detail::StageFor<T, N> S>
constexpr Ray<T, N> operator|(const Ray<T, N>& ray, const S& stage)
{
    return {stage.point(ray.origin), stage.direction(ray.direction)};
}

/**
 * @brief Moves a line through a stage: its origin as a point, its direction
 *        as a direction.
 * @tparam T The element type
 * @tparam N The dimension
 * @tparam S The stage type, of the same element type and dimension
 * @param[in] line The line
 * @param[in] stage The stage
 * @return The moved line, whose points are the moved points of @p line at
 *         the same parameters.
 */
template <std::floating_point T, std::size_t N, detail::StageFor<T, N> S>
constexpr Line<T, N> operator|(const Line<T, N>& line, const S& stage)
{
    return {stage.point(line.origin), stage.direction(line.direction)};
}

/**
 * @brief Moves a segment through a stage: both ends as points.
 * @tparam T The element type
 * @tparam N The dimension
 * @tparam S The stage type, of the same element type and dimension
 * @param[in] segment The segment
 * @param[in] stage The stage
 * @return The segment between the moved ends.
 */
template <std::floating_point T, std::size_t N, detail::StageFor<T, N> S>
constexpr Segment<T, N> operator|(const Segment<T, N>& segment, const S& stage)
{
    return {stage.point(segment.start), stage.point(segment.end)};
}

/**
 * @brief Moves a plane through a stage: its normal as a normal, and its
 *        distance so that the moved plane holds the moved points of @p plane.
 *
 * The normal is not renormalized; the distance stays in units of its length.
 *
 * @tparam T The element type
 * @tparam N The dimension
 * @tparam S The stage type, of the same element type and dimension
 * @param[in] plane The plane
 * @param[in] stage The stage
 * @return The moved plane.
 */
template <std::floating_point T, std::size_t N, detail::StageFor<T, N> S>
constexpr Plane<T, N> operator|(const Plane<T, N>& plane, const S& stage)
{
    // The point of the plane nearest the origin stays on it, moved as a point
    const Vector<T, N> onPlane = plane.normal * (plane.distance / dot(plane.normal, plane.normal));
    return Plane<T, N>::through(stage.point(onPlane), stage.normal(plane.normal));
}

/**
 * @brief Moves a triangle through a stage: its corners as points.
 *
 * A mirror image reverses the winding: Triangle::normal() of the moved
 * triangle then points opposite to its normal moved as a normal.
 *
 * @tparam T The element type
 * @tparam S The stage type, 3D and of the same element type
 * @param[in] triangle The triangle
 * @param[in] stage The stage
 * @return The triangle of the moved corners.
 */
template <std::floating_point T, detail::StageFor<T, 3> S>
constexpr Triangle<T> operator|(const Triangle<T>& triangle, const S& stage)
{
    return {stage.point(triangle.a), stage.point(triangle.b), stage.point(triangle.c)};
}

/**
 * @brief Moves a ray, line, segment, plane or triangle through a matrix, as
 *        through a stage.
 *
 * The matrix must be affine: a projection divides points by `w`, but not
 * the directions and normals of a shape, which then no longer fit its points.
 *
 * @tparam G The shape type
 * @tparam T The element type
 * @tparam Size The size of the matrix, one more than the dimension
 * @param[in] shape The shape
 * @param[in] transform The affine matrix
 * @return The moved shape.
 */
template <typename G, std::floating_point T, std::size_t Size>
requires((Size == 3 || Size == 4) && detail::PIPED_DIMENSION<G, T> + 1 == Size)
constexpr G operator|(const G& shape, const Matrix<T, Size, Size>& transform)
{
    return shape | Homogeneous<T, Size - 1>{transform};
}

/// @}
/// @name Views
/// @{

/**
 * @brief The view matrix of a camera: it moves the camera to
 *        the origin looking down -z (right-handed) or +z (left-handed).
 * @tparam Handedness aest::math::RightHanded, the default, or
 *                    aest::math::LeftHanded
 * @tparam E The type of @p eye, vector-like of 3 floating-point elements
 * @tparam C The type of @p center, of the same shape
 * @tparam U The type of @p up, of the same shape
 * @param[in] eye The position of the camera
 * @param[in] center The point the camera looks at, not @p eye
 * @param[in] up The up direction, not parallel to the view direction
 * @return The matrix from world space to view space.
 */
template <HandednessTag Handedness = RightHanded, VectorOfSize<3> E, SameShape<E> C, SameShape<E> U>
requires std::floating_point<ValueTypeOf<E>>
inline Mat4<ValueTypeOf<E>> look_at(const E& eye, const C& center, const U& up)
{
    using T               = ValueTypeOf<E>;
    constexpr bool right  = std::same_as<Handedness, RightHanded>;
    const Vec3<T> forward = normalize(center - eye);
    const Vec3<T> side    = right ? normalize(cross(forward, up)) : normalize(cross(up, forward));
    const Vec3<T> upward  = right ? cross(side, forward) : cross(forward, side);
    const Vec3<T> back    = right ? -forward : forward;

    return Mat4<T>::from_rows({side.x(), side.y(), side.z(), -dot(side, eye)},
                              {upward.x(), upward.y(), upward.z(), -dot(upward, eye)},
                              {back.x(), back.y(), back.z(), -dot(back, eye)},
                              {T{0}, T{0}, T{0}, T{1}});
}

/// @}
} // namespace aest::math
