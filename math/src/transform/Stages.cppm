/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Stages.cppm
 * @brief Partition `aest.math:stages`: the typed stages of the transform
 *        pipeline, aest::math::Translation, aest::math::Rotation and the
 *        others, the concepts they satisfy and aest::math::Chain, which
 *        `|` builds.
 */
export module aest.math:stages;

import std;
import :matrix;
import :matrix_functions;
import :vector;
import :shape;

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
    using ValueType                        = T; ///< The element type
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in

    Matrix<T, N, N> linear; ///< The linear part: rotation, scale and shear
    Vector<T, N> offset;    ///< The translation, applied after the linear part

    /**
     * @brief Moves a point
     * @param[in] p The point
     * @return `linear * p + offset`
     */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return linear * p + offset;
    }

    /**
     * @brief Moves a direction
     * @param[in] d The direction
     * @return `linear * d`
     */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return linear * d;
    }

    /**
     * @brief Moves a normal, inverting the linear part on each call; for many
     *        normals, take normal_matrix() once.
     * @param[in] n The normal
     * @return `inverse_transpose(linear) * n`, not renormalized
     */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return inverse_transpose(linear) * n;
    }

    /**
     * @brief Moves homogeneous coordinates
     * @param[in] v The coordinates
     * @return The coordinates with `linear` applied and `offset` scaled by `w`
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        const T w = v[N];
        return {linear * Vector<T, N>{v} + offset * w, w};
    }

    /**
     * @brief The stage as an affine transform
     * @return This stage
     */
    [[nodiscard]] constexpr Affine affine() const noexcept { return *this; }

    /**
     * @brief This stage applied after another affine transform
     * @param[in] before The transform applied first
     * @return `x -> linear * (before.linear * x + before.offset) + offset`
     */
    [[nodiscard]] constexpr Affine after(const Affine& before) const noexcept
    {
        return {linear * before.linear, linear * before.offset + offset};
    }

    /**
     * @brief The homogeneous matrix
     * @return The 3x3 or 4x4 matrix
     */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        Matrix<T, N + 1, N + 1> result{linear};
        result[N] = Vector<T, N + 1>{offset, T{1}};
        return result;
    }

    /**
     * @brief The matrix for normals
     * @return `inverse_transpose(linear)`
     */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
    requires std::floating_point<T>
    {
        return inverse_transpose(linear);
    }

    /**
     * @brief The inverse transform
     * @return The transform that undoes this one
     */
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
    using ValueType                        = T; ///< The element type
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in

    Vector<T, N> offset; ///< How far it moves points

    /**
     * @brief Moves a point
     * @param[in] p The point
     * @return `p + offset`
     */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return p + offset;
    }

    /**
     * @brief Leaves a direction
     * @param[in] d The direction
     * @return @p d
     */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return d;
    }

    /**
     * @brief Leaves a normal
     * @param[in] n The normal
     * @return @p n
     */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept { return n; }

    /**
     * @brief Moves homogeneous coordinates
     * @param[in] v The coordinates
     * @return @p v with `offset * w` added
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return {Vector<T, N>{v} + offset * v[N], v[N]};
    }

    /**
     * @brief The stage as an affine transform
     * @return The identity and `offset`
     */
    [[nodiscard]] constexpr Affine<T, N> affine() const noexcept
    {
        return {Matrix<T, N, N>::identity(), offset};
    }

    /**
     * @brief This stage applied after an affine transform
     * @param[in] before The transform applied first
     * @return @p before with `offset` added to its offset
     */
    [[nodiscard]] constexpr Affine<T, N> after(const Affine<T, N>& before) const noexcept
    {
        return {before.linear, before.offset + offset};
    }

    /**
     * @brief The homogeneous matrix
     * @return The 3x3 or 4x4 matrix
     */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        return affine().matrix();
    }

    /**
     * @brief The matrix for normals
     * @return The identity
     */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
    {
        return Matrix<T, N, N>::identity();
    }

    /**
     * @brief The inverse transform
     * @return The translation by `-offset`
     */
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
    using ValueType                        = T; ///< The element type
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in

    Vector<T, N> factors; ///< The scale factor of each axis

    /**
     * @brief Scales a point
     * @param[in] p The point
     * @return `p * factors`
     */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return p * factors;
    }

    /**
     * @brief Scales a direction
     * @param[in] d The direction
     * @return `d * factors`
     */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return d * factors;
    }

    /**
     * @brief Moves a normal
     * @param[in] n The normal
     * @return `n / factors`, not renormalized
     */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return n / factors;
    }

    /**
     * @brief Scales homogeneous coordinates
     * @param[in] v The coordinates
     * @return @p v with its first @p N components scaled
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return {Vector<T, N>{v} * factors, v[N]};
    }

    /**
     * @brief The stage as an affine transform
     * @return The diagonal of `factors`
     */
    [[nodiscard]] constexpr Affine<T, N> affine() const noexcept
    {
        return {diagonal(factors), Vector<T, N>{}};
    }

    /**
     * @brief This stage applied after an affine transform
     * @param[in] before The transform applied first
     * @return @p before with each row scaled
     */
    [[nodiscard]] constexpr Affine<T, N> after(const Affine<T, N>& before) const noexcept
    {
        Affine<T, N> result = before;
        for (Vector<T, N>& column : result.linear)
            column *= factors;
        result.offset = before.offset * factors;
        return result;
    }

    /**
     * @brief The homogeneous matrix
     * @return The 3x3 or 4x4 matrix
     */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        return affine().matrix();
    }

    /**
     * @brief The matrix for normals
     * @return The diagonal of `1 / factors`
     */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
    requires std::floating_point<T>
    {
        return diagonal(T{1} / factors);
    }

    /**
     * @brief The inverse transform
     * @return The scale by `1 / factors`
     */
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
    using ValueType                        = T; ///< The element type
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in

    Matrix<T, N, N> basis; ///< The rotation matrix, orthonormal

    /**
     * @brief Turns a point
     * @param[in] p The point
     * @return `basis * p`
     */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        return basis * p;
    }

    /**
     * @brief Turns a direction
     * @param[in] d The direction
     * @return `basis * d`
     */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return basis * d;
    }

    /**
     * @brief Turns a normal
     * @param[in] n The normal
     * @return `basis * n`
     */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return basis * n;
    }

    /**
     * @brief Turns homogeneous coordinates
     * @param[in] v The coordinates
     * @return @p v with its first @p N components turned
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return {basis * Vector<T, N>{v}, v[N]};
    }

    /**
     * @brief The stage as an affine transform
     * @return `basis` and no offset
     */
    [[nodiscard]] constexpr Affine<T, N> affine() const noexcept { return {basis, Vector<T, N>{}}; }

    /**
     * @brief This stage applied after an affine transform
     * @param[in] before The transform applied first
     * @return @p before, turned
     */
    [[nodiscard]] constexpr Affine<T, N> after(const Affine<T, N>& before) const noexcept
    {
        return {basis * before.linear, basis * before.offset};
    }

    /**
     * @brief The homogeneous matrix
     * @return The 3x3 or 4x4 matrix
     */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept
    {
        return Matrix<T, N + 1, N + 1>{basis};
    }

    /**
     * @brief The matrix for normals
     * @return `basis`, its own inverse transpose
     */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept { return basis; }

    /**
     * @brief The inverse transform
     * @return The rotation by the transpose
     */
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
    using ValueType                        = T; ///< The element type
    static constexpr std::size_t DIMENSION = N; ///< The dimension it works in

    Matrix<T, N + 1, N + 1> transform; ///< The matrix

    /**
     * @brief Moves a point, with the perspective division
     * @param[in] p The point
     * @return The first @p N components of `transform * (p, 1)`, divided by its `w`
     */
    [[nodiscard]] constexpr Vector<T, N> point(const Vector<T, N>& p) const noexcept
    {
        const Vector<T, N + 1> moved = transform * Vector<T, N + 1>{p, T{1}};
        return Vector<T, N>{moved} * (T{1} / moved[N]);
    }

    /**
     * @brief Moves a direction
     * @param[in] d The direction
     * @return The first @p N components of `transform * (d, 0)`
     */
    [[nodiscard]] constexpr Vector<T, N> direction(const Vector<T, N>& d) const noexcept
    {
        return Vector<T, N>{transform * Vector<T, N + 1>{d, T{0}}};
    }

    /**
     * @brief Moves a normal by the inverse transpose of the upper-left block
     * @param[in] n The normal
     * @return The moved normal, not renormalized
     */
    [[nodiscard]] constexpr Vector<T, N> normal(const Vector<T, N>& n) const noexcept
    {
        return normal_matrix() * n;
    }

    /**
     * @brief Moves homogeneous coordinates
     * @param[in] v The coordinates
     * @return `transform * v`
     */
    [[nodiscard]] constexpr Vector<T, N + 1> homogeneous(const Vector<T, N + 1>& v) const noexcept
    {
        return transform * v;
    }

    /**
     * @brief The matrix
     * @return `transform`
     */
    [[nodiscard]] constexpr Matrix<T, N + 1, N + 1> matrix() const noexcept { return transform; }

    /**
     * @brief The matrix for normals
     * @return The inverse transpose of the upper-left block
     */
    [[nodiscard]] constexpr Matrix<T, N, N> normal_matrix() const noexcept
    {
        return inverse_transpose(Matrix<T, N, N>{transform});
    }

    /**
     * @brief The inverse transform
     * @return The stage of the inverse matrix
     */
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
 *        `affine()`, and composes after one with `after()`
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
    using ValueType                        = First::ValueType; ///< The element type.
    static constexpr std::size_t DIMENSION = First::DIMENSION; ///< The dimension it works in.

    First first;   ///< The stage applied first.
    Second second; ///< The stage applied second.

    /**
     * @brief Moves a point through both stages
     * @param[in] p The point
     * @return `second.point(first.point(p))`
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION> point(
        const Vector<ValueType, DIMENSION>& p) const noexcept
    {
        return second.point(first.point(p));
    }

    /**
     * @brief Moves a direction through both stages
     * @param[in] d The direction
     * @return `second.direction(first.direction(d))`
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION> direction(
        const Vector<ValueType, DIMENSION>& d) const noexcept
    {
        return second.direction(first.direction(d));
    }

    /**
     * @brief Moves a normal through both stages
     * @param[in] n The normal
     * @return `second.normal(first.normal(n))`
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION> normal(
        const Vector<ValueType, DIMENSION>& n) const noexcept
    {
        return second.normal(first.normal(n));
    }

    /**
     * @brief Moves homogeneous coordinates through both stages
     * @param[in] v The coordinates
     * @return `second.homogeneous(first.homogeneous(v))`
     */
    [[nodiscard]] constexpr Vector<ValueType, DIMENSION + 1> homogeneous(
        const Vector<ValueType, DIMENSION + 1>& v) const noexcept
    {
        return second.homogeneous(first.homogeneous(v));
    }

    /**
     * @brief The chain as one affine transform
     * @return Both stages folded into an aest::math::Affine
     */
    [[nodiscard]] constexpr Affine<ValueType, DIMENSION> affine() const noexcept
    requires(AffineStage<First> && AffineStage<Second>)
    {
        // After a translation or a scale, skip the product with their matrix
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
     * @brief The chain applied after an affine transform
     * @param[in] before The transform applied first
     * @return The three folded into an aest::math::Affine
     */
    [[nodiscard]] constexpr Affine<ValueType, DIMENSION> after(
        const Affine<ValueType, DIMENSION>& before) const noexcept
    requires(AffineStage<First> && AffineStage<Second>)
    {
        return second.after(first.after(before));
    }

    /**
     * @brief The homogeneous matrix: affine chains fold as a linear part
     *        and an offset, others multiply the stages' matrices
     * @return The 3x3 or 4x4 matrix that applies @p First then @p Second
     */
    [[nodiscard]] constexpr Matrix<ValueType, DIMENSION + 1, DIMENSION + 1> matrix() const noexcept
    {
        if constexpr (AffineStage<First> && AffineStage<Second>)
            return affine().matrix();
        else
            return second.matrix() * first.matrix();
    }

    /**
     * @brief The matrix for normals
     * @return `second.normal_matrix() * first.normal_matrix()`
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
     * @brief The inverse transform: each stage inverted, in reverse order
     * @return The chain that undoes this one
     */
    [[nodiscard]] constexpr auto inverse() const noexcept
    {
        return Chain<decltype(second.inverse()), decltype(first.inverse())>{second.inverse(),
                                                                            first.inverse()};
    }
};

/// @}
} // namespace aest::math
