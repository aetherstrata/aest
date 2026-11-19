/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Transform.cppm
 * @brief Partition `aest.math:transform`: the transform pipeline,
 *        `point(p) | translate(t) | rotate(a, up) | scale(s)`, look_at(),
 *        and the tags that choose the conventions of view and clip space.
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
import :geometric;
import :matrix;
import :matrix_functions;
import :vector;
import :vector_like;

export namespace aest::math
{
/// @name Conventions
/// @{

/**
 * @brief Right-handed view space, as OpenGL and GLM by default: the camera
 *        looks down -z, with +y up and +x to the right.
 */
struct RightHanded
{};

/**
 * @brief Left-handed view space, as Direct3D: the camera looks down +z,
 *        with +y up and +x to the right.
 */
struct LeftHanded
{};

/**
 * @brief Depth from 0 at the near plane to 1 at the far one, as Vulkan,
 *        Direct3D, Metal and WebGPU: GLM's `ZO`.
 */
struct ZeroToOne
{};

/**
 * @brief Depth from -1 at the near plane to 1 at the far one, as OpenGL
 *        by default: GLM's `NO`.
 */
struct NegativeOneToOne
{};

/**
 * @brief Depth from 1 at the near plane to 0 at the far one: reversed Z.
 *
 * With a floating-point depth buffer and a greater-than depth test, it
 * spreads the precision of the depth buffer evenly over the distance,
 * where the other ranges crowd it near the camera. It is ZeroToOne with the
 * planes swapped, and with an infinite far plane maps infinity to 0.
 */
struct ReversedZ
{};

/**
 * @brief A tag choosing the handedness of view space: aest::math::RightHanded
 *        or aest::math::LeftHanded.
 * @tparam H The type to check
 */
template <typename H>
concept HandednessTag = std::same_as<H, RightHanded> || std::same_as<H, LeftHanded>;

/**
 * @brief A tag choosing the depth range of clip space:
 *        aest::math::ZeroToOne, aest::math::NegativeOneToOne or
 *        aest::math::ReversedZ.
 * @tparam D The type to check
 */
template <typename D>
concept DepthTag =
    std::same_as<D, ZeroToOne> || std::same_as<D, NegativeOneToOne> || std::same_as<D, ReversedZ>;
/// @}

/// @name What a vector stands for in a transform
/// @{

/**
 * @brief A position, which translations move: what point() returns.
 *
 * A plain vector does not say whether a transform should move it, so the
 * pipeline takes points, directions and normals marked as such, and keeps
 * the mark through a chain: `point(p) | model | view` is a point. Each kind
 * is an aest::math::Vector, with its members, `x()`, `y()`, `z()`, swizzles and
 * iteration, and works wherever a vector does; arithmetic on it gives a
 * plain vector.
 *
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Point : Vector<T, N>
{
    /** @brief The constructors of aest::math::Vector: `Point<float, 3>{1, 2, 3}`. */
    using Vector<T, N>::Vector;

    /** @brief The origin. */
    constexpr Point() noexcept = default;

    /**
     * @brief Marks a vector as a point, as point() does.
     * @param[in] vector The components
     */
    explicit constexpr Point(const Vector<T, N>& vector) noexcept
        : Vector<T, N>(vector)
    {}
};

/**
 * @brief A direction or displacement, such as a velocity, which
 *        translations leave alone: what direction() returns.
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Direction : Vector<T, N>
{
    /** @brief The constructors of aest::math::Vector: `Direction<float, 3>{1, 2, 3}`. */
    using Vector<T, N>::Vector;

    /** @brief The zero direction. */
    constexpr Direction() noexcept = default;

    /**
     * @brief Marks a vector as a direction, as direction() does.
     * @param[in] vector The components
     */
    explicit constexpr Direction(const Vector<T, N>& vector) noexcept
        : Vector<T, N>(vector)
    {}
};

/**
 * @brief A surface normal, which transforms by the inverse transpose so
 *        that it stays perpendicular to the surface: what normal() returns.
 *
 * Transforms do not renormalize it; call normalize() on the result when a
 * scale or shear took part.
 *
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Normal : Vector<T, N>
{
    /** @brief The constructors of aest::math::Vector: `Normal<float, 3>{1, 2, 3}`. */
    using Vector<T, N>::Vector;

    /** @brief The zero normal. */
    constexpr Normal() noexcept = default;

    /**
     * @brief Marks a vector as a normal, as normal() does.
     * @param[in] vector The components
     */
    explicit constexpr Normal(const Vector<T, N>& vector) noexcept
        : Vector<T, N>(vector)
    {}
};

/**
 * @brief Marks a vector-like value as a point, for the pipeline.
 * @tparam V The vector-like type, of 2 or 3 components
 * @param[in] value The coordinates
 * @return The point.
 */
template <VectorLike V>
    requires(SIZE_OF<V> == 2 || SIZE_OF<V> == 3)
constexpr Point<ValueTypeOf<V>, SIZE_OF<V>> point(const V& value)
{
    return Point<ValueTypeOf<V>, SIZE_OF<V>>{VectorOf<V>{value}};
}

/**
 * @brief Marks a vector-like value as a direction, for the pipeline.
 * @tparam V The vector-like type, of 2 or 3 components
 * @param[in] value The components
 * @return The direction.
 */
template <VectorLike V>
    requires(SIZE_OF<V> == 2 || SIZE_OF<V> == 3)
constexpr Direction<ValueTypeOf<V>, SIZE_OF<V>> direction(const V& value)
{
    return Direction<ValueTypeOf<V>, SIZE_OF<V>>{VectorOf<V>{value}};
}

/**
 * @brief Marks a vector-like value as a surface normal, for the pipeline.
 * @tparam V The vector-like type, of 2 or 3 components
 * @param[in] value The components
 * @return The normal.
 */
template <VectorLike V>
    requires(SIZE_OF<V> == 2 || SIZE_OF<V> == 3)
constexpr Normal<ValueTypeOf<V>, SIZE_OF<V>> normal(const V& value)
{
    return Normal<ValueTypeOf<V>, SIZE_OF<V>>{VectorOf<V>{value}};
}

/// @}
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The element type of a stage built from components: @p T when the
 *        caller names it, otherwise the common type of the components and
 *        `float`, so integers give `float` and a `double` gives `double`.
 * @tparam T The element type the caller chose, or `void` to deduce it
 * @tparam A The types of the components
 */
template <typename T, typename... A>
using DeducedType = std::conditional_t<std::is_void_v<T>, std::common_type_t<float, A...>, T>;

/**
 * @brief Whether a type is a kind of the pipeline: aest::math::Point,
 *        aest::math::Direction or aest::math::Normal.
 * @tparam K The type
 */
template <typename K>
inline constexpr bool IS_KIND = false;

/**
 * @brief A point is a kind. @tparam T The element type @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr bool IS_KIND<Point<T, N>> = true;

/**
 * @brief A direction is a kind. @tparam T The element type @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr bool IS_KIND<Direction<T, N>> = true;

/**
 * @brief A normal is a kind. @tparam T The element type @tparam N The dimension
 */
template <typename T, std::size_t N>
inline constexpr bool IS_KIND<Normal<T, N>> = true;

/**
 * @brief The element type and size of aest::math::Point,
 *        aest::math::Direction and aest::math::Normal, which read as
 *        vectors: those of the vector each one is.
 * @tparam K The kind
 */
template <typename K>
    requires IS_KIND<K>
struct VectorShape<K>
{
    /** @brief The element type. */
    using ValueType = typename K::ValueType;

    /** @brief The number of components. */
    static constexpr std::size_t SIZE = K::size();
};
} // namespace aest::math::detail

export namespace aest::math
{
/// @name Transform stages
/// @{

/**
 * @brief An affine transform as its linear part and an offset,
 *        `x -> linear * x + offset`: a shear, a matrix known to be affine,
 *        and what the other stages fold into.
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Affine
{
    using ValueType                        = T; ///< The element type.
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in.

    Matrix<T, N, N> linear; ///< The linear part: rotation, scale and shear.
    Vector<T, N> offset;    ///< The translation, applied after the linear part.

    /**
     * @brief Moves a point. @param[in] p The point
     * @return `linear * p + offset`.
     */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return linear * p + offset;
    }
    /**
     * @brief Moves a direction. @param[in] d The direction
     * @return `linear * d`.
     */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return linear * d;
    }
    /**
     * @brief Moves a normal, inverting the linear part on each call; for many
     *        normals, take normal_matrix() once.
     * @param[in] n The normal
     * @return `inverse_transpose(linear) * n`, not renormalized.
     */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return inverse_transpose(linear) * n;
    }
    /**
     * @brief Moves homogeneous coordinates. @param[in] v The coordinates
     * @return The coordinates with `linear` applied and `offset` scaled by `w`.
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        const T w = v[N];
        return {linear * Vector<T, N>{v} + offset * w, w};
    }
    /** @brief The stage as an affine transform. @return This stage. */
    [[nodiscard]] constexpr Affine affine() const noexcept { return *this; }
    /**
     * @brief This stage applied after another affine transform.
     * @param[in] before The transform applied first
     * @return `x -> linear * (before.linear * x + before.offset) + offset`.
     */
    [[nodiscard]] constexpr Affine after(const Affine& before) const noexcept
    {
        return {linear * before.linear, linear * before.offset + offset};
    }
    /** @brief The homogeneous matrix. @return The 3x3 or 4x4 matrix. */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        Matrix<T, N + 1, N + 1> result{linear};
        result[N] = Vector<T, N + 1>{offset, T{1}};
        return result;
    }
    /** @brief The matrix for normals. @return `inverse_transpose(linear)`. */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
        requires std::floating_point<T>
    {
        return inverse_transpose(linear);
    }
    /** @brief The inverse transform. @return The transform that undoes this one. */
    [[nodiscard]] constexpr Affine inverse() const noexcept
        requires std::floating_point<T>
    {
        const Matrix<T, N, N> inverted = math::inverse(linear);
        return {inverted, -(inverted * offset)};
    }
};

/**
 * @brief A translation: what translate() returns.
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Translation
{
    using ValueType                        = T; ///< The element type.
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in.

    Vector<T, N> offset; ///< How far it moves points.

    /** @brief Moves a point. @param[in] p The point @return `p + offset`. */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return p + offset;
    }
    /** @brief Leaves a direction. @param[in] d The direction @return @p d. */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return d;
    }
    /** @brief Leaves a normal. @param[in] n The normal @return @p n. */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept { return n; }
    /**
     * @brief Moves homogeneous coordinates. @param[in] v The coordinates
     * @return @p v with `offset * w` added.
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return {Vector<T, N>{v} + offset * v[N], v[N]};
    }
    /** @brief The stage as an affine transform. @return The identity and `offset`. */
    [[nodiscard]] constexpr Affine<T, N> affine() const noexcept
    {
        return {Matrix<T, N, N>::identity(), offset};
    }
    /**
     * @brief This stage applied after an affine transform.
     * @param[in] before The transform applied first
     * @return @p before with `offset` added to its offset.
     */
    [[nodiscard]] constexpr Affine<T, N> after(const Affine<T, N>& before) const noexcept
    {
        return {before.linear, before.offset + offset};
    }
    /** @brief The homogeneous matrix. @return The 3x3 or 4x4 matrix. */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        return affine().matrix();
    }
    /** @brief The matrix for normals. @return The identity. */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
    {
        return Matrix<T, N, N>::identity();
    }
    /** @brief The inverse transform. @return The translation by `-offset`. */
    [[nodiscard]] constexpr Translation inverse() const noexcept { return {-offset}; }
};

/**
 * @brief A scale along each axis: what scale() returns.
 * @tparam T The element type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Scaling
{
    using ValueType                        = T; ///< The element type.
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in.

    Vector<T, N> factors; ///< The scale factor of each axis.

    /** @brief Scales a point. @param[in] p The point @return `p * factors`. */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return p * factors;
    }
    /** @brief Scales a direction. @param[in] d The direction @return `d * factors`. */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return d * factors;
    }
    /** @brief Moves a normal. @param[in] n The normal @return `n / factors`, not renormalized. */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return n / factors;
    }
    /**
     * @brief Scales homogeneous coordinates. @param[in] v The coordinates
     * @return @p v with its first @p N components scaled.
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return {Vector<T, N>{v} * factors, v[N]};
    }
    /** @brief The stage as an affine transform. @return The diagonal of `factors`. */
    [[nodiscard]] constexpr Affine<T, N> affine() const noexcept
    {
        return {diagonal(factors), Vector<T, N>{}};
    }
    /**
     * @brief This stage applied after an affine transform.
     * @param[in] before The transform applied first
     * @return @p before with each row scaled.
     */
    [[nodiscard]] constexpr Affine<T, N> after(const Affine<T, N>& before) const noexcept
    {
        Affine<T, N> result = before;
        for (Vector<T, N>& column : result.linear)
            column *= factors;
        result.offset = before.offset * factors;
        return result;
    }
    /** @brief The homogeneous matrix. @return The 3x3 or 4x4 matrix. */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        return affine().matrix();
    }
    /** @brief The matrix for normals. @return The diagonal of `1 / factors`. */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
        requires std::floating_point<T>
    {
        return diagonal(T{1} / factors);
    }
    /** @brief The inverse transform. @return The scale by `1 / factors`. */
    [[nodiscard]] constexpr Scaling inverse() const noexcept
        requires std::floating_point<T>
    {
        return {T{1} / factors};
    }
};

/**
 * @brief A rotation: what rotate() returns. Its sine and cosine are paid
 *        once, when rotate() builds it, so build it outside a loop.
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Rotation
{
    using ValueType                        = T; ///< The element type.
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in.

    Matrix<T, N, N> basis; ///< The rotation matrix, orthonormal.

    /** @brief Turns a point. @param[in] p The point @return `basis * p`. */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return basis * p;
    }
    /** @brief Turns a direction. @param[in] d The direction @return `basis * d`. */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return basis * d;
    }
    /** @brief Turns a normal. @param[in] n The normal @return `basis * n`. */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return basis * n;
    }
    /**
     * @brief Turns homogeneous coordinates. @param[in] v The coordinates
     * @return @p v with its first @p N components turned.
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return {basis * Vector<T, N>{v}, v[N]};
    }
    /** @brief The stage as an affine transform. @return `basis` and no offset. */
    [[nodiscard]] constexpr Affine<T, N> affine() const noexcept { return {basis, Vector<T, N>{}}; }
    /**
     * @brief This stage applied after an affine transform.
     * @param[in] before The transform applied first
     * @return @p before, turned.
     */
    [[nodiscard]] constexpr Affine<T, N> after(const Affine<T, N>& before) const noexcept
    {
        return {basis * before.linear, basis * before.offset};
    }
    /** @brief The homogeneous matrix. @return The 3x3 or 4x4 matrix. */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        return Matrix<T, N + 1, N + 1>{basis};
    }
    /** @brief The matrix for normals. @return `basis`, its own inverse transpose. */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept { return basis; }
    /** @brief The inverse transform. @return The rotation by the transpose. */
    [[nodiscard]] constexpr Rotation inverse() const noexcept { return {transpose(basis)}; }
};

/**
 * @brief Any matrix in a chain, such as a projection: points divide by the
 *        resulting `w`. Wrap a matrix known to be affine with affine()
 *        instead, which skips the division.
 * @tparam T The element type, a floating-point type
 * @tparam N The dimension, 2 or 3
 */
template <typename T, std::size_t N>
    requires(N == 2 || N == 3)
struct Homogeneous
{
    using ValueType                        = T; ///< The element type.
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in.

    Matrix<T, N + 1, N + 1> transform; ///< The matrix.

    /**
     * @brief Moves a point, with the perspective division.
     * @param[in] p The point
     * @return The first @p N components of `transform * (p, 1)`, divided by its `w`.
     */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        const Vector<T, N + 1> moved = transform * Vector<T, N + 1>{p, T{1}};
        return Vector<T, N>{moved} * (T{1} / moved[N]);
    }
    /**
     * @brief Moves a direction. @param[in] d The direction
     * @return The first @p N components of `transform * (d, 0)`.
     */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return Vector<T, N>{transform * Vector<T, N + 1>{d, T{0}}};
    }
    /**
     * @brief Moves a normal by the inverse transpose of the upper-left block.
     * @param[in] n The normal
     * @return The moved normal, not renormalized.
     */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return normal_matrix() * n;
    }
    /** @brief Moves homogeneous coordinates. @param[in] v The coordinates @return `transform * v`.
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return transform * v;
    }
    /** @brief The matrix. @return `transform`. */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept { return transform; }
    /** @brief The matrix for normals. @return The inverse transpose of the upper-left block. */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
    {
        return inverse_transpose(Matrix<T, N, N>{transform});
    }
    /** @brief The inverse transform. @return The stage of the inverse matrix. */
    [[nodiscard]] constexpr Homogeneous inverse() const noexcept
    {
        return {math::inverse(transform)};
    }
};

/**
 * @brief A transform stage: anything a pipeline accepts, such as
 *        aest::math::Translation or a chain of them.
 *
 * A stage names its `ValueType` and `DIMENSION`, moves a point, a direction,
 * a normal and homogeneous coordinates, and gives its `matrix()`. The
 * floating-point stages also give `normal_matrix()` and `inverse()`.
 *
 * @tparam S The type to check
 */
template <typename S>
concept TransformStage = requires(const S& stage,
                                  const Vector<typename S::ValueType, S::DIMENSION>& v,
                                  const Vector<typename S::ValueType, S::DIMENSION + 1>& h) {
    { stage.point(v) } -> std::same_as<Vector<typename S::ValueType, S::DIMENSION>>;
    { stage.direction(v) } -> std::same_as<Vector<typename S::ValueType, S::DIMENSION>>;
    { stage.normal(v) } -> std::same_as<Vector<typename S::ValueType, S::DIMENSION>>;
    { stage.homogeneous(h) } -> std::same_as<Vector<typename S::ValueType, S::DIMENSION + 1>>;
    stage.matrix();
};

/**
 * @brief A stage that is affine: it folds into an aest::math::Affine with
 *        `affine()`, and composes after one with `after()`.
 * @tparam S The type to check
 */
template <typename S>
concept AffineStage = TransformStage<S> && requires(const S& stage) {
    { stage.affine() } -> std::same_as<Affine<typename S::ValueType, S::DIMENSION>>;
    stage.after(stage.affine());
};

/**
 * @brief Two stages applied in turn, @p First then @p Second: what
 *        `first | second` returns. It keeps both, so it applies, inverts
 *        and folds each stage by its own rule.
 * @tparam First The stage applied first
 * @tparam Second The stage applied second, of the same element type and
 *                dimension
 */
template <TransformStage First, TransformStage Second>
    requires(std::same_as<typename First::ValueType, typename Second::ValueType>
             && First::DIMENSION == Second::DIMENSION)
struct Chain
{
    using ValueType                        = typename First::ValueType; ///< The element type.
    static constexpr std::size_t DIMENSION = First::DIMENSION; ///< The dimension it works in.

    First first;   ///< The stage applied first.
    Second second; ///< The stage applied second.

    /**
     * @brief Moves a point through both stages. @param[in] p The point
     * @return `second.point(first.point(p))`.
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION> point(
        const Vector<ValueType, DIMENSION>& p) const noexcept
    {
        return second.point(first.point(p));
    }
    /**
     * @brief Moves a direction through both stages. @param[in] d The direction
     * @return `second.direction(first.direction(d))`.
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION> direction(
        const Vector<ValueType, DIMENSION>& d) const noexcept
    {
        return second.direction(first.direction(d));
    }
    /**
     * @brief Moves a normal through both stages. @param[in] n The normal
     * @return `second.normal(first.normal(n))`.
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION> normal(
        const Vector<ValueType, DIMENSION>& n) const noexcept
    {
        return second.normal(first.normal(n));
    }
    /**
     * @brief Moves homogeneous coordinates through both stages.
     * @param[in] v The coordinates
     * @return `second.homogeneous(first.homogeneous(v))`.
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION + 1> homogeneous(
        const Vector<ValueType, DIMENSION + 1>& v) const noexcept
    {
        return second.homogeneous(first.homogeneous(v));
    }
    /**
     * @brief The chain as one affine transform.
     * @return Both stages folded into an aest::math::Affine.
     */
    [[nodiscard]] constexpr Affine<ValueType, DIMENSION> affine() const noexcept
        requires(AffineStage<First> && AffineStage<Second>)
    {
        // After a translation or a scale, skip the product with their matrix:
        // its identity or diagonal would cost a full matrix product
        using T                 = ValueType;
        constexpr std::size_t N = DIMENSION;
        if constexpr (std::same_as<First, Translation<T, N>>)
        {
            const Affine<T, N> last = second.affine();
            return {last.linear, last.linear * first.offset + last.offset};
        }
        else if constexpr (std::same_as<First, Scaling<T, N>>)
        {
            Affine<T, N> last = second.affine();
            for (const auto [column, factor] : std::views::zip(last.linear, first.factors))
                column *= factor;
            return last;
        }
        else
        {
            return second.after(first.affine());
        }
    }
    /**
     * @brief The chain applied after an affine transform.
     * @param[in] before The transform applied first
     * @return The three folded into an aest::math::Affine.
     */
    [[nodiscard]] constexpr Affine<ValueType, DIMENSION> after(
        const Affine<ValueType, DIMENSION>& before) const noexcept
        requires(AffineStage<First> && AffineStage<Second>)
    {
        return second.after(first.after(before));
    }
    /**
     * @brief The homogeneous matrix: affine chains fold as a linear part
     *        and an offset, others multiply the stages' matrices.
     * @return The 3x3 or 4x4 matrix that applies @p First then @p Second.
     */
    [[nodiscard]] constexpr Matrix<ValueType, DIMENSION + 1, DIMENSION + 1> matrix() const noexcept
    {
        if constexpr (AffineStage<First> && AffineStage<Second>)
            return affine().matrix();
        else
            return second.matrix() * first.matrix();
    }
    /**
     * @brief The matrix for normals.
     * @return `second.normal_matrix() * first.normal_matrix()`.
     */
    [[nodiscard]] constexpr Matrix<ValueType, DIMENSION, DIMENSION> normal_matrix() const noexcept
    {
        // A translation leaves normals alone, and a scale's normal matrix is
        // diagonal: skip their products, as affine() does
        using T                 = ValueType;
        constexpr std::size_t N = DIMENSION;
        if constexpr (std::same_as<First, Translation<T, N>>)
        {
            return second.normal_matrix();
        }
        else if constexpr (std::same_as<First, Scaling<T, N>>)
        {
            Matrix<T, N, N> last = second.normal_matrix();
            for (const auto [column, factor] : std::views::zip(last, first.factors))
                column /= factor;
            return last;
        }
        else
        {
            return second.normal_matrix() * first.normal_matrix();
        }
    }
    /**
     * @brief The inverse transform: each stage inverted, in reverse order.
     * @return The chain that undoes this one.
     */
    [[nodiscard]] constexpr auto inverse() const noexcept
    {
        return Chain<decltype(second.inverse()), decltype(first.inverse())>{second.inverse(),
                                                                            first.inverse()};
    }
};
/// @}

/// @name Building stages
/// @{

/**
 * @brief The translation stage, GLM `translate`: `point(p) | translate(t)`.
 * @tparam V The type of @p offset, vector-like of 2 components for 2D or
 *           3 for 3D
 * @param[in] offset How far to move points
 * @return The stage.
 */
template <VectorLike V>
    requires((SIZE_OF<V> == 2 || SIZE_OF<V> == 3) && Arithmetic<ValueTypeOf<V>>)
constexpr Translation<ValueTypeOf<V>, SIZE_OF<V>> translate(const V& offset)
{
    return {VectorOf<V>{offset}};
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
 * @brief The scale stage, GLM `scale`: `point(p) | scale(s)`.
 * @tparam V The type of @p factors, vector-like of 2 components for 2D or
 *           3 for 3D
 * @param[in] factors The scale factor of each axis
 * @return The stage.
 */
template <VectorLike V>
    requires((SIZE_OF<V> == 2 || SIZE_OF<V> == 3) && Arithmetic<ValueTypeOf<V>>)
constexpr Scaling<ValueTypeOf<V>, SIZE_OF<V>> scale(const V& factors)
{
    return {VectorOf<V>{factors}};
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
 * @brief The 2D rotation stage, GLM `rotate` (GTX matrix_transform_2d).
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
 * @brief The 3D rotation stage, GLM `rotate`.
 * @tparam V The type of @p axis, vector-like of 3 floating-point elements
 * @param[in] angle The angle in radians, counterclockwise looking down
 *                  @p axis toward the origin
 * @param[in] axis The axis of rotation, of any non-zero length
 * @return The stage.
 */
template <VectorLike V>
    requires(std::floating_point<ValueTypeOf<V>> && SIZE_OF<V> == 3)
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
 * @brief The 3D shear stage about a point, GLM `shear`.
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
template <VectorLike P, VectorLike X, VectorLike Y, VectorLike Z>
    requires(SIZE_OF<P> == 3 && Arithmetic<ValueTypeOf<P>>
             && std::same_as<ValueTypeOf<X>, ValueTypeOf<P>> && SIZE_OF<X> == 2
             && SameShape<X, Y> && SameShape<X, Z>)
constexpr Affine<ValueTypeOf<P>, 3> shear(const P& point,
                                          const X& lambdaX,
                                          const Y& lambdaY,
                                          const Z& lambdaZ)
{
    using T                 = ValueTypeOf<P>;
    const auto [xy, xz]     = VectorOf<X>{lambdaX};
    const auto [yx, yz]     = VectorOf<Y>{lambdaY};
    const auto [zx, zy]     = VectorOf<Z>{lambdaZ};
    const auto [px, py, pz] = VectorOf<P>{point};

    return {Mat3<T>::from_rows({T{1}, xy, xz}, {yx, T{1}, yz}, {zx, zy, T{1}}),
            Vec3<T>{static_cast<T>(-(xy * py + xz * pz)), static_cast<T>(-(yx * px + yz * pz)),
                    static_cast<T>(-(zx * px + zy * py))}};
}

/**
 * @brief The 2D shear stage about a point, GLM `shearX2D` and `shearY2D`
 *        (GTX transform2) in one.
 *
 * `x' = x + lambdaX (y - point.y)` and `y' = y + lambdaY (x - point.x)`, so
 * @p point stays in place: GLM's `shearX2D(m, s)` is
 * `shear(Vec2<float>{}, s, 0.0f)`.
 *
 * @tparam P The type of @p point, vector-like of 2 elements
 * @param[in] point The point that stays in place
 * @param[in] lambdaX The factor of y added to x
 * @param[in] lambdaY The factor of x added to y
 * @return The stage, an aest::math::Affine.
 */
template <VectorLike P>
    requires(SIZE_OF<P> == 2 && Arithmetic<ValueTypeOf<P>>)
constexpr Affine<ValueTypeOf<P>, 2> shear(const P& point,
                                          const ValueTypeOf<P> lambdaX,
                                          const ValueTypeOf<P> lambdaY)
{
    using T             = ValueTypeOf<P>;
    const auto [px, py] = VectorOf<P>{point};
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
 *        the origin perpendicular to a normal, GLM `proj2D` and `proj3D`
 *        (GTX transform2).
 *
 * Unlike GLM, the normal needs no normalizing. The stage is singular: its
 * inverse() is not finite.
 *
 * @tparam V The type of @p normal, vector-like of 2 or 3 floating-point
 *           elements
 * @param[in] normal The normal of the line or plane, of any non-zero length
 * @return The stage, an aest::math::Affine of linear part `I - n n^T`.
 */
template <VectorLike V>
    requires((SIZE_OF<V> == 2 || SIZE_OF<V> == 3) && std::floating_point<ValueTypeOf<V>>)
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
 * The element type is @p T when named, otherwise deduced as for
 * translate().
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
 *        the origin perpendicular to a normal, GLM `reflect2D` and
 *        `reflect3D` (GTX transform2).
 *
 * Unlike GLM, the normal needs no normalizing. The stage is its own inverse.
 *
 * @tparam V The type of @p normal, vector-like of 2 or 3 floating-point
 *           elements
 * @param[in] normal The normal of the mirror, of any non-zero length
 * @return The stage, an aest::math::Affine of linear part `I - 2 n n^T`.
 */
template <VectorLike V>
    requires((SIZE_OF<V> == 2 || SIZE_OF<V> == 3) && std::floating_point<ValueTypeOf<V>>)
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
 * The element type is @p T when named, otherwise deduced as for
 * translate().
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
    requires(detail::IS_KIND<K<T, N>> && std::same_as<typename S::ValueType, T>
             && S::DIMENSION == N)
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
    requires(std::same_as<typename A::ValueType, typename B::ValueType>
             && A::DIMENSION == B::DIMENSION)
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
 * @brief Chains a matrix, such as a projection, after a stage:
 *        `model | view | projection`.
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
template <HandednessTag Handedness = RightHanded, VectorLike E, VectorLike C, VectorLike U>
    requires(SIZE_OF<E> == 3
             && std::floating_point<ValueTypeOf<E>> && SameShape<E, C> && SameShape<E, U>)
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

/**
 * @brief The number of components of aest::math::Point, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Point<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Point, for structured
 *        bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam N The number of components
 */
template <std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, aest::math::Point<T, N>>
{
    /** @brief The element type. */
    using type = T;
};

/**
 * @brief The number of components of aest::math::Direction, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Direction<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Direction, for structured
 *        bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam N The number of components
 */
template <std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, aest::math::Direction<T, N>>
{
    /** @brief The element type. */
    using type = T;
};

/**
 * @brief The number of components of aest::math::Normal, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct std::tuple_size<aest::math::Normal<T, N>> : std::integral_constant<std::size_t, N>
{};

/**
 * @brief The type of a component of aest::math::Normal, for structured
 *        bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam N The number of components
 */
template <std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, aest::math::Normal<T, N>>
{
    /** @brief The element type. */
    using type = T;
};
