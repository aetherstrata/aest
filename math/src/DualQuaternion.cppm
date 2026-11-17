/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file DualQuaternion.cppm
 * @brief Partition `aest.math:dual_quaternion`: dual quaternions, after
 *        GLM's `gtx/dual_quaternion`, as rigid transforms, a rotation then a
 *        translation, that join the transform pipeline: `point(p) | dq`.
 *
 * They blend without the shrinking of blended matrices, which makes them the
 * transform of dual quaternion skinning: dlb() blends the bones of a vertex.
 * Everything is `constexpr` but normalize() and the blends, which need
 * `<cmath>`.
 */
export module aest.math:dual_quaternion;

import std;
import :geometric;
import :matrix;
import :quaternion;
import :transform;
import :vector;

export namespace aest::math
{
/**
 * @brief A dual quaternion `real + dual ε`, with `ε² = 0`; a unit one is a
 *        rigid transform, a rotation followed by a translation.
 *
 * It is a transform stage: `point(p) | dq` turns and moves `p`,
 * `direction(d) | dq` only turns `d`. As for quaternions, the product
 * `a * b` applies `b` first and the pipe `a | b` applies `a` first.
 *
 * @tparam T The element type, a floating-point type
 */
template <std::floating_point T>
struct DualQuaternion
{
    using ValueType                        = T; ///< The element type.
    static constexpr std::size_t DIMENSION = 3; ///< The dimension it moves in.

    Quaternion<T> real; ///< The real part: the rotation.
    Quaternion<T> dual; ///< The dual part: half the translation times the rotation.

    /** @brief Builds the zero dual quaternion; identity() is the transform that does nothing. */
    constexpr DualQuaternion() noexcept = default;

    /**
     * @brief Builds a dual quaternion from its parts.
     * @param[in] realPart The real part
     * @param[in] dualPart The dual part
     */
    constexpr DualQuaternion(const Quaternion<T>& realPart, const Quaternion<T>& dualPart) noexcept
        : real(realPart)
        , dual(dualPart)
    {}

    /**
     * @brief Builds the rigid transform that turns by a rotation, then moves
     *        by a translation: `point(p) | DualQuatf{q, t}` is
     *        `point(p) | q | translate(t)`.
     * @param[in] rotation The rotation, unit length
     * @param[in] translation The translation, applied after @p rotation
     */
    constexpr DualQuaternion(const Quaternion<T>& rotation, const Vec3<T>& translation) noexcept
        : real(rotation)
        , dual(Quaternion<T>{T{0}, translation} * rotation * T{0.5})
    {}

    /**
     * @brief Copies the parts from a 2x4 matrix, GLM `dualquat_cast`: the
     *        layout skinning shaders take, the real part in the first column.
     * @param[in] columns The parts, each column in memory order `x, y, z, w`
     */
    explicit constexpr DualQuaternion(const Mat2x4<T>& columns) noexcept
        : real(columns[0].w(), columns[0].x(), columns[0].y(), columns[0].z())
        , dual(columns[1].w(), columns[1].x(), columns[1].y(), columns[1].z())
    {}

    /**
     * @brief Converts a dual quaternion of another element type.
     * @tparam U The element type of @p other
     * @param[in] other The dual quaternion to convert
     */
    template <std::floating_point U>
    explicit constexpr DualQuaternion(const DualQuaternion<U>& other) noexcept
        : real(Quaternion<T>{other.real})
        , dual(Quaternion<T>{other.dual})
    {}

    /**
     * @brief The identity transform, GLM `dual_quat_identity`.
     * @return The identity rotation and no translation.
     */
    [[nodiscard]] static constexpr DualQuaternion identity() noexcept
    {
        return {Quaternion<T>::identity(), Quaternion<T>{}};
    }

    /**
     * @brief The rigid transform of a matrix, GLM `dualquat_cast` of a 3x4
     *        matrix.
     * @param[in] m The transform: a rotation in the upper-left block and a
     *              translation in the last column
     * @return The dual quaternion of the same transform.
     */
    [[nodiscard]] static inline DualQuaternion from_matrix(const Mat4<T>& m) noexcept
    {
        return {Quaternion<T>::from_matrix(m), Vec3<T>{m[3]}};
    }

    /**
     * @brief The parts as a 2x4 matrix, GLM `mat2x4_cast`, for skinning
     *        shaders.
     * @return The real part in the first column, the dual one in the second,
     *         each in memory order `x, y, z, w`.
     */
    [[nodiscard]] constexpr Mat2x4<T> columns() const noexcept
    {
        return {Vec4<T>{real.x(), real.y(), real.z(), real.w()},
                Vec4<T>{dual.x(), dual.y(), dual.z(), dual.w()}};
    }

    /**
     * @brief The translation of a unit dual quaternion.
     * @return `2 dual conjugate(real)`, its vector part.
     */
    [[nodiscard]] constexpr Vec3<T> translation() const noexcept
    {
        const auto [rx, ry, rz, rw] = real;
        const auto [dx, dy, dz, dw] = dual;
        return Vec3<T>{rw * dx - dw * rx + ry * dz - rz * dy, rw * dy - dw * ry + rz * dx - rx * dz,
                       rw * dz - dw * rz + rx * dy - ry * dx}
             * T{2};
    }

    /**
     * @brief Unit dual quaternion, GLM `normalize`.
     * @return Both parts divided by the length of the real part.
     */
    [[nodiscard]] inline DualQuaternion normalize() const noexcept
    {
        const T inverseLength = T{1} / real.length();
        return {real * inverseLength, dual * inverseLength};
    }

    /// @name As a transform stage, for a unit dual quaternion
    /// @{

    /**
     * @brief Turns and moves a point, as GLM's `dq * v`.
     * @param[in] p The point
     * @return @p p turned by the rotation, then moved by the translation.
     */
    [[nodiscard]] constexpr Vec3<T> point(const Vec3<T>& p) const noexcept
    {
        const auto [rx, ry, rz, rw] = real;
        const auto [dx, dy, dz, dw] = dual;
        const Vec3<T> realPart{rx, ry, rz};
        const Vec3<T> dualPart{dx, dy, dz};
        return (cross(realPart, cross(realPart, p) + p * rw + dualPart) + dualPart * rw
                - realPart * dw)
                 * T{2}
             + p;
    }
    /** @brief Turns a direction. @param[in] d The direction @return @p d turned. */
    [[nodiscard]] constexpr Vec3<T> direction(const Vec3<T>& d) const noexcept
    {
        return real.rotate_vector(d);
    }
    /** @brief Turns a normal. @param[in] n The normal @return @p n turned. */
    [[nodiscard]] constexpr Vec3<T> normal(const Vec3<T>& n) const noexcept
    {
        return real.rotate_vector(n);
    }
    /**
     * @brief Moves homogeneous coordinates. @param[in] v The coordinates
     * @return The first 3 components turned, plus the translation times `w`.
     */
    [[nodiscard]] constexpr Vec4<T> homogeneous(const Vec4<T>& v) const noexcept
    {
        return {real.rotate_vector(Vec3<T>{v}) + translation() * v.w(), v.w()};
    }
    /** @brief The stage as an affine transform. @return The rotation matrix and the translation. */
    [[nodiscard]] constexpr Affine<T, 3> affine() const noexcept
    {
        return {real.basis(), translation()};
    }
    /**
     * @brief This transform applied after an affine one.
     * @param[in] before The transform applied first
     * @return @p before, turned, then moved.
     */
    [[nodiscard]] constexpr Affine<T, 3> after(const Affine<T, 3>& before) const noexcept
    {
        const Mat3<T> rotation = real.basis();
        return {rotation * before.linear, rotation * before.offset + translation()};
    }
    /** @brief The homogeneous matrix, GLM `mat4_cast` of `mat3x4_cast`. @return The 4x4 matrix. */
    [[nodiscard]] constexpr Mat4<T> matrix() const noexcept { return affine().matrix(); }
    /** @brief The matrix for normals. @return The rotation matrix, its own inverse transpose. */
    [[nodiscard]] constexpr Mat3<T> normal_matrix() const noexcept { return real.basis(); }
    /**
     * @brief The inverse transform, GLM `inverse`.
     * @return The dual quaternion that undoes this one in a product.
     */
    [[nodiscard]] constexpr DualQuaternion inverse() const noexcept
    {
        const Quaternion<T> realPart = real.conjugate();
        const Quaternion<T> dualPart = dual.conjugate();
        return {realPart, dualPart + realPart * (T{-2} * dot(realPart, dualPart))};
    }
    /// @}
};

/**
 * @brief A dual quaternion, GLM `dualquat`.
 * @tparam T The element type, `float` by default
 */
template <std::floating_point T = float>
using DualQuat = DualQuaternion<T>;

/** @brief A `float` dual quaternion, GLM `dualquat`. */
using DualQuatf = DualQuat<float>;
/** @brief A `double` dual quaternion, GLM `ddualquat`. */
using DualQuatd = DualQuat<double>;

/// @name Operators
/// @{

/**
 * @brief Compares two dual quaternions exactly.
 * @tparam T The element type
 * @param[in] lhs The first dual quaternion
 * @param[in] rhs The second dual quaternion
 * @return Whether both parts are equal. `dq` and `-dq` are the same
 *         transform but compare different.
 */
template <std::floating_point T>
constexpr bool operator==(const DualQuaternion<T>& lhs, const DualQuaternion<T>& rhs)
{
    return lhs.real == rhs.real && lhs.dual == rhs.dual;
}

/**
 * @brief Unary plus. @tparam T The element type
 * @param[in] dq The dual quaternion
 * @return @p dq.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator+(const DualQuaternion<T>& dq)
{
    return dq;
}

/**
 * @brief Negation; the same transform. @tparam T The element type
 * @param[in] dq The dual quaternion
 * @return `-dq`.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator-(const DualQuaternion<T>& dq)
{
    return {-dq.real, -dq.dual};
}

/**
 * @brief Part-wise sum. @tparam T The element type
 * @param[in] lhs The first dual quaternion
 * @param[in] rhs The second dual quaternion
 * @return `lhs + rhs`.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator+(const DualQuaternion<T>& lhs, const DualQuaternion<T>& rhs)
{
    return {lhs.real + rhs.real, lhs.dual + rhs.dual};
}

/**
 * @brief Part-wise difference. @tparam T The element type
 * @param[in] lhs The first dual quaternion
 * @param[in] rhs The second dual quaternion
 * @return `lhs - rhs`.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator-(const DualQuaternion<T>& lhs, const DualQuaternion<T>& rhs)
{
    return {lhs.real - rhs.real, lhs.dual - rhs.dual};
}

/**
 * @brief The product: as transforms, @p rhs then @p lhs.
 * @tparam T The element type
 * @param[in] lhs The transform applied second
 * @param[in] rhs The transform applied first
 * @return `lhs * rhs`, the same as `rhs | lhs`.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator*(const DualQuaternion<T>& lhs, const DualQuaternion<T>& rhs)
{
    return {lhs.real * rhs.real, lhs.real * rhs.dual + lhs.dual * rhs.real};
}

/**
 * @brief Turns and moves a point by a unit dual quaternion, GLM `dq * v`;
 *        the pipeline spells it `point(p) | dq`.
 * @tparam T The element type
 * @tparam V The type of @p p, vector-like of 3 elements of type @p T
 * @param[in] dq The transform
 * @param[in] p The point
 * @return @p p transformed by @p dq.
 */
template <std::floating_point T, VectorLike V>
    requires SameShape<V, Vec3<T>>
constexpr Vec3<T> operator*(const DualQuaternion<T>& dq, const V& p)
{
    return dq.point(VectorOf<V>{p});
}

/**
 * @brief Scales both parts. @tparam T The element type
 * @param[in] dq The dual quaternion
 * @param[in] scalar The factor
 * @return `dq * scalar`.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator*(const DualQuaternion<T>& dq,
                                      const std::type_identity_t<T> scalar)
{
    return {dq.real * scalar, dq.dual * scalar};
}

/**
 * @brief Scales both parts. @tparam T The element type
 * @param[in] scalar The factor
 * @param[in] dq The dual quaternion
 * @return `scalar * dq`.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator*(const std::type_identity_t<T> scalar,
                                      const DualQuaternion<T>& dq)
{
    return dq * scalar;
}

/**
 * @brief Divides both parts. @tparam T The element type
 * @param[in] dq The dual quaternion
 * @param[in] scalar The divisor
 * @return `dq / scalar`.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator/(const DualQuaternion<T>& dq,
                                      const std::type_identity_t<T> scalar)
{
    return {dq.real / scalar, dq.dual / scalar};
}

/**
 * @brief Adds in place. @tparam T The element type
 * @param[in,out] lhs The dual quaternion to add to
 * @param[in] rhs The dual quaternion to add
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr DualQuaternion<T>& operator+=(DualQuaternion<T>& lhs, const DualQuaternion<T>& rhs)
{
    return lhs = lhs + rhs;
}

/**
 * @brief Subtracts in place. @tparam T The element type
 * @param[in,out] lhs The dual quaternion to subtract from
 * @param[in] rhs The dual quaternion to subtract
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr DualQuaternion<T>& operator-=(DualQuaternion<T>& lhs, const DualQuaternion<T>& rhs)
{
    return lhs = lhs - rhs;
}

/**
 * @brief Multiplies in place: `lhs = lhs * rhs`, so @p rhs applies first.
 * @tparam T The element type
 * @param[in,out] lhs The dual quaternion to multiply
 * @param[in] rhs The dual quaternion to multiply by, on the right
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr DualQuaternion<T>& operator*=(DualQuaternion<T>& lhs, const DualQuaternion<T>& rhs)
{
    return lhs = lhs * rhs;
}

/**
 * @brief Scales in place. @tparam T The element type
 * @param[in,out] lhs The dual quaternion to scale
 * @param[in] scalar The factor
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr DualQuaternion<T>& operator*=(DualQuaternion<T>& lhs,
                                        const std::type_identity_t<T> scalar)
{
    return lhs = lhs * scalar;
}

/**
 * @brief Divides in place. @tparam T The element type
 * @param[in,out] lhs The dual quaternion to divide
 * @param[in] scalar The divisor
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr DualQuaternion<T>& operator/=(DualQuaternion<T>& lhs,
                                        const std::type_identity_t<T> scalar)
{
    return lhs = lhs / scalar;
}

/**
 * @brief Chains two rigid transforms into one dual quaternion: @p first,
 *        then @p second.
 * @tparam T The element type
 * @param[in] first The transform applied first
 * @param[in] second The transform applied second
 * @return `second * first`, still a dual quaternion rather than a chain.
 */
template <std::floating_point T>
constexpr DualQuaternion<T> operator|(const DualQuaternion<T>& first,
                                      const DualQuaternion<T>& second)
{
    return second * first;
}
/// @}

/// @name Functions
/// @{

/**
 * @brief Unit dual quaternion, GLM `normalize`. @tparam T The element type
 * @param[in] dq The dual quaternion
 * @return Both parts divided by the length of the real part.
 */
template <std::floating_point T>
inline DualQuaternion<T> normalize(const DualQuaternion<T>& dq)
{
    return dq.normalize();
}

/**
 * @brief Normalized linear blend of two rigid transforms along the shorter
 *        arc: dual quaternion linear blending (DLB) of two.
 *
 * GLM's `lerp` is the same blend, unnormalized.
 *
 * @tparam T The element type
 * @param[in] from The transform at 0, unit length
 * @param[in] to The transform at 1, unit length
 * @param[in] t The blend, 0 to 1
 * @return The normalized blend, a rigid transform.
 */
template <std::floating_point T>
inline DualQuaternion<T> nlerp(const DualQuaternion<T>& from,
                               const DualQuaternion<T>& to,
                               const std::type_identity_t<T> t)
{
    const T weight = dot(from.real, to.real) < T{0} ? -t : t;
    return normalize(from * (T{1} - t) + to * weight);
}

/**
 * @brief Dual quaternion linear blending (DLB), the blend of skinning: the
 *        weighted sum of the bones' transforms, normalized.
 *
 * Each transform joins on the side of the first one, so `dq` and `-dq`
 * blend as the same transform.
 *
 * @tparam T The element type
 * @param[in] transforms The transforms, unit length, such as the bones that
 *                       move a vertex
 * @param[in] weights The weight of each transform, as many as @p transforms
 * @return The blended rigid transform; the identity when @p transforms is
 *         empty.
 * @pre `transforms.size() == weights.size()`, and the weights do not sum to 0.
 */
template <std::floating_point T>
inline DualQuaternion<T> dlb(const std::span<const DualQuaternion<T>> transforms,
                             const std::span<const std::type_identity_t<T>> weights)
{
    if (transforms.empty())
        return DualQuaternion<T>::identity();
    const Quaternion<T>& pivot = transforms.front().real;
    DualQuaternion<T> sum{Quaternion<T>{}, Quaternion<T>{}};
    for (const auto [transform, weight] : std::views::zip(transforms, weights))
        sum += transform * (dot(pivot, transform.real) < T{0} ? -weight : weight);
    return normalize(sum);
}
/// @}
} // namespace aest::math
