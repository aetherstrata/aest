/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Quaternion.cppm
 * @brief Partition `aest.math:quaternion`: quaternions, after GLM's
 *        `gtc/quaternion` and `ext/quaternion_*`, as rotations that join the
 *        transform pipeline: `point(p) | q`, `translate(t) | q | scale(s)`.
 *
 * Arithmetic, the product, conjugate(), inverse(), dot(), the conversion to a
 * matrix and the rotation of vectors are `constexpr`; what needs `<cmath>`,
 * such as normalize(), slerp(), angle_axis() and the Euler angles, runs at
 * run time.
 */
export module aest.math:quaternion;

import std;
import :constants;
import :euler_angles;
import :geometric;
import :storage;
import :matrix;
import :matrix_functions;
import :transform;
import :vector;
import :vector_like;

export namespace aest::math
{
template <std::floating_point T>
struct Quaternion;
} // namespace aest::math

/**
 * @brief The number of components of aest::math::Quaternion, 4, for
 *        structured bindings in memory order.
 * @tparam T The element type
 */
template <typename T>
struct std::tuple_size<aest::math::Quaternion<T>> : std::integral_constant<std::size_t, 4>
{};

/**
 * @brief The type of a component of aest::math::Quaternion, for
 *        structured bindings.
 * @tparam I The index of the component, in memory order: `x`, `y`, `z`, `w`
 * @tparam T The element type
 */
template <std::size_t I, typename T>
struct std::tuple_element<I, aest::math::Quaternion<T>>
{
    /** @brief The element type. */
    using type = T;
};

export namespace aest::math
{
/**
 * @brief A quaternion `w + xi + yj + zk`; a unit one is a rotation in 3D.
 *
 * It is a transform stage: `point(p) | q` and `direction(d) | q` rotate, and
 * `q * v` rotates a vector too. The product `a * b` applies `b` first, the
 * pipe `a | b` applies `a` first, so `a | b == b * a`. The components are stored
 * `x, y, z, w`, as GLM and glTF store them; the constructor takes `w` first,
 * as the notation writes it.
 *
 * @tparam T The element type, a floating-point type
 */
template <std::floating_point T>
struct Quaternion : Storage<T, 4>
{
    static constexpr std::size_t DIMENSION = 3; ///< The dimension it rotates in.

    /** @brief Builds the zero quaternion; identity() is the rotation that does nothing. */
    constexpr Quaternion() noexcept = default;

    /**
     * @brief Builds a quaternion from its coefficients, real part first.
     * @param[in] valueW The real part
     * @param[in] valueX The coefficient of i
     * @param[in] valueY The coefficient of j
     * @param[in] valueZ The coefficient of k
     */
    constexpr Quaternion(const T valueW, const T valueX, const T valueY, const T valueZ) noexcept
        : Storage<T, 4>(valueX, valueY, valueZ, valueW)
    {}

    /**
     * @brief Builds a quaternion from its real and vector parts.
     * @param[in] valueW The real part
     * @param[in] xyz The coefficients of i, j and k
     */
    constexpr Quaternion(const T valueW, const Vec3<T>& xyz) noexcept
        : Storage<T, 4>(xyz.x(), xyz.y(), xyz.z(), valueW)
    {}

    /**
     * @brief Copies the components from memory, such as an array or a
     *        buffer, in the order a quaternion stores them: `x`, `y`, `z`,
     *        then `w`, as glTF lists rotations.
     *
     * Unlike the constructor from components, which takes `w` first.
     *
     * @param[in] values The components `x`, `y`, `z`, `w`, as stored
     */
    explicit constexpr Quaternion(const std::span<const T, 4> values) noexcept
        : Storage<T, 4>(values[0], values[1], values[2], values[3])
    {}

    /**
     * @brief Converts a quaternion of another element type.
     * @tparam U The element type of @p other
     * @param[in] other The quaternion to convert
     */
    template <std::floating_point U>
    explicit constexpr Quaternion(const Quaternion<U>& other) noexcept
        : Storage<T, 4>(static_cast<T>(other.x()),
                        static_cast<T>(other.y()),
                        static_cast<T>(other.z()),
                        static_cast<T>(other.w()))
    {}

    /**
     * @brief The identity rotation, GLM `quat_identity`.
     * @return The quaternion (w = 1, 0, 0, 0).
     */
    [[nodiscard]] static constexpr Quaternion identity() noexcept
    {
        return {T{1}, T{0}, T{0}, T{0}};
    }

    /**
     * @brief The rotation of Euler angles, GLM's `quat(vec3)` constructor:
     *        the quaternion of aest::math::rotate() with the same axes.
     *
     * `from_euler<Y, X, Z>(a, b, c)` turns by @p angle about the world y
     * axis, then by `b` about x, then by `c` about z.
     *
     * @tparam Axes The axes, in the order they apply; see
     *              aest::math::EulerOrder
     * @tparam U The types of @p angles, each @p T
     * @param[in] angle The angle about the first axis, in radians
     * @param[in] angles The angles about the other axes, in radians
     * @return The rotation, unit length.
     */
    template <std::size_t... Axes, std::same_as<T>... U>
        requires(EulerOrder<Axes...> && sizeof...(Axes) == sizeof...(U) + 1)
    [[nodiscard]] static inline Quaternion from_euler(const T angle, const U... angles) noexcept
    {
        constexpr std::array<std::size_t, sizeof...(Axes)> AXES{Axes...};
        const std::array<T, sizeof...(Axes)> values{angle, angles...};
        Quaternion result = identity();
        for (std::size_t index = 0; index < AXES.size(); ++index)
        {
            const T half = values[index] * T{0.5};
            const T sine = std::sin(half);
            const Quaternion turn{std::cos(half), AXES[index] == 0 ? sine : T{0},
                                  AXES[index] == 1 ? sine : T{0}, AXES[index] == 2 ? sine : T{0}};
            result = turn * result;
        }
        return result;
    }

    /**
     * @brief The rotation of a rotation matrix, GLM `quat_cast`.
     * @param[in] m The rotation matrix, orthonormal
     * @return The rotation, from the largest of its components for precision.
     */
    [[nodiscard]] static inline Quaternion from_matrix(const Mat3<T>& m) noexcept
    {
        const T fourXSquaredMinus1 = m[0][0] - m[1][1] - m[2][2];
        const T fourYSquaredMinus1 = m[1][1] - m[0][0] - m[2][2];
        const T fourZSquaredMinus1 = m[2][2] - m[0][0] - m[1][1];
        const T fourWSquaredMinus1 = m[0][0] + m[1][1] + m[2][2];

        std::int32_t biggestIndex  = 0;
        T fourBiggestSquaredMinus1 = fourWSquaredMinus1;
        if (fourXSquaredMinus1 > fourBiggestSquaredMinus1)
        {
            fourBiggestSquaredMinus1 = fourXSquaredMinus1;
            biggestIndex             = 1;
        }
        if (fourYSquaredMinus1 > fourBiggestSquaredMinus1)
        {
            fourBiggestSquaredMinus1 = fourYSquaredMinus1;
            biggestIndex             = 2;
        }
        if (fourZSquaredMinus1 > fourBiggestSquaredMinus1)
        {
            fourBiggestSquaredMinus1 = fourZSquaredMinus1;
            biggestIndex             = 3;
        }

        const T biggest = std::sqrt(fourBiggestSquaredMinus1 + T{1}) * T{0.5};
        const T mult    = T{0.25} / biggest;
        switch (biggestIndex)
        {
        case 0:
            return {biggest, (m[1][2] - m[2][1]) * mult, (m[2][0] - m[0][2]) * mult,
                    (m[0][1] - m[1][0]) * mult};
        case 1:
            return {(m[1][2] - m[2][1]) * mult, biggest, (m[0][1] + m[1][0]) * mult,
                    (m[2][0] + m[0][2]) * mult};
        case 2:
            return {(m[2][0] - m[0][2]) * mult, (m[0][1] + m[1][0]) * mult, biggest,
                    (m[1][2] + m[2][1]) * mult};
        default:
            return {(m[0][1] - m[1][0]) * mult, (m[2][0] + m[0][2]) * mult,
                    (m[1][2] + m[2][1]) * mult, biggest};
        }
    }

    /**
     * @brief The rotation of the upper-left block of a transform matrix.
     * @param[in] m The transform, whose upper-left 3x3 block is a rotation
     * @return The rotation.
     */
    [[nodiscard]] static inline Quaternion from_matrix(const Mat4<T>& m) noexcept
    {
        return from_matrix(Mat3<T>{m});
    }

    /// @name Chaining members, which call the free functions
    /// @{

    /** @brief Squared length. @return `dot(*this, *this)`. */
    [[nodiscard]] constexpr T length2() const noexcept
    {
        const auto [qx, qy, qz, qw] = *this;
        return (qw * qw + qx * qx) + (qy * qy + qz * qz);
    }

    /** @brief Length. @return The square root of length2(). */
    [[nodiscard]] inline T length() const noexcept { return std::sqrt(length2()); }

    /**
     * @brief Unit quaternion in the same direction, as aest::math::normalize().
     * @return This quaternion divided by its length; the identity for zero.
     */
    [[nodiscard]] inline Quaternion normalize() const noexcept
    {
        const T len = length();
        if (len <= T{0})
            return identity();
        const T inverseLength       = T{1} / len;
        const auto [qx, qy, qz, qw] = *this;
        return {qw * inverseLength, qx * inverseLength, qy * inverseLength, qz * inverseLength};
    }

    /** @brief Conjugate, GLM `conjugate`. @return `(w, -x, -y, -z)`: the inverse rotation of a unit
     * quaternion. */
    [[nodiscard]] constexpr Quaternion conjugate() const noexcept
    {
        const auto [qx, qy, qz, qw] = *this;
        return {qw, -qx, -qy, -qz};
    }

    /**
     * @brief Inverse, GLM `inverse`: what aest::math::inverse() returns.
     * @return `conjugate() / length2()`, which undoes this one in a product.
     */
    [[nodiscard]] constexpr Quaternion inverse() const noexcept
    {
        const T scale               = T{1} / length2();
        const auto [qx, qy, qz, qw] = *this;
        return {qw * scale, -qx * scale, -qy * scale, -qz * scale};
    }
    /// @}

    /// @name As a transform stage, for a unit quaternion
    /// @{

    /**
     * @brief Rotates a vector, as GLM's `q * v`.
     * @param[in] v The vector
     * @return @p v turned by this rotation.
     */
    [[nodiscard]] constexpr Vec3<T> rotate_vector(const Vec3<T>& v) const noexcept
    {
        const auto [qx, qy, qz, qw] = *this;
        const Vec3<T> axisPart{qx, qy, qz};
        const Vec3<T> uv  = cross(axisPart, v);
        const Vec3<T> uuv = cross(axisPart, uv);
        return v + ((uv * qw) + uuv) * T{2};
    }

    /** @brief Rotates a point. @param[in] p The point @return @p p turned. */
    [[nodiscard]] constexpr Vec3<T> point(const Vec3<T>& p) const noexcept
    {
        return rotate_vector(p);
    }
    /** @brief Rotates a direction. @param[in] d The direction @return @p d turned. */
    [[nodiscard]] constexpr Vec3<T> direction(const Vec3<T>& d) const noexcept
    {
        return rotate_vector(d);
    }
    /** @brief Rotates a normal. @param[in] n The normal @return @p n turned. */
    [[nodiscard]] constexpr Vec3<T> normal(const Vec3<T>& n) const noexcept
    {
        return rotate_vector(n);
    }

    /**
     * @brief Rotates homogeneous coordinates. @param[in] v The coordinates
     * @return @p v with its first 3 components turned.
     */
    [[nodiscard]] constexpr Vec4<T> homogeneous(const Vec4<T>& v) const noexcept
    {
        return {rotate_vector(Vec3<T>{v}), v.w()};
    }

    /**
     * @brief The rotation matrix, GLM `mat3_cast`.
     * @return The 3x3 matrix that rotates as this quaternion does.
     */
    [[nodiscard]] constexpr Mat3<T> basis() const noexcept
    {
        const auto [qx, qy, qz, qw] = *this;
        const T qxx                 = qx * qx;
        const T qyy                 = qy * qy;
        const T qzz                 = qz * qz;
        const T qxz                 = qx * qz;
        const T qxy                 = qx * qy;
        const T qyz                 = qy * qz;
        const T qwx                 = qw * qx;
        const T qwy                 = qw * qy;
        const T qwz                 = qw * qz;
        return {Vec3<T>{T{1} - T{2} * (qyy + qzz), T{2} * (qxy + qwz), T{2} * (qxz - qwy)},
                Vec3<T>{T{2} * (qxy - qwz), T{1} - T{2} * (qxx + qzz), T{2} * (qyz + qwx)},
                Vec3<T>{T{2} * (qxz + qwy), T{2} * (qyz - qwx), T{1} - T{2} * (qxx + qyy)}};
    }

    /** @brief The homogeneous matrix, GLM `mat4_cast`. @return The 4x4 rotation matrix. */
    [[nodiscard]] constexpr Mat4<T> matrix() const noexcept { return Mat4<T>{basis()}; }
    /** @brief The matrix for normals. @return basis(), its own inverse transpose. */
    [[nodiscard]] constexpr Mat3<T> normal_matrix() const noexcept { return basis(); }
    /** @brief The stage as an affine transform. @return basis() and no offset. */
    [[nodiscard]] constexpr Affine<T, 3> affine() const noexcept { return {basis(), Vec3<T>{}}; }
    /**
     * @brief This rotation applied after an affine transform.
     * @param[in] before The transform applied first
     * @return @p before, turned.
     */
    [[nodiscard]] constexpr Affine<T, 3> after(const Affine<T, 3>& before) const noexcept
    {
        const Mat3<T> rotation = basis();
        return {rotation * before.linear, rotation * before.offset};
    }
    /// @}
};

/**
 * @brief A quaternion, GLM `quat`.
 * @tparam T The element type, `float` by default
 */
template <std::floating_point T = float>
using Quat = Quaternion<T>;

/** @brief A `float` quaternion, GLM `quat`. */
using Quatf = Quat<float>;
/** @brief A `double` quaternion, GLM `dquat`. */
using Quatd = Quat<double>;

/// @name Operators
/// @{

/**
 * @brief Compares two quaternions exactly.
 * @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @return Whether every coefficient is equal. `q` and `-q` are the same
 *         rotation but compare different.
 */
template <std::floating_point T>
constexpr bool operator==(const Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return std::ranges::equal(lhs, rhs);
}

/**
 * @brief Unary plus. @tparam T The element type
 * @param[in] q The quaternion
 * @return @p q.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator+(const Quaternion<T>& q)
{
    return q;
}

/**
 * @brief Negation; the same rotation. @tparam T The element type
 * @param[in] q The quaternion
 * @return `-q`.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator-(const Quaternion<T>& q)
{
    return {-q.w(), -q.x(), -q.y(), -q.z()};
}

/**
 * @brief Coefficient-wise sum. @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @return `lhs + rhs`.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator+(const Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return {lhs.w() + rhs.w(), lhs.x() + rhs.x(), lhs.y() + rhs.y(), lhs.z() + rhs.z()};
}

/**
 * @brief Coefficient-wise difference. @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @return `lhs - rhs`.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator-(const Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return {lhs.w() - rhs.w(), lhs.x() - rhs.x(), lhs.y() - rhs.y(), lhs.z() - rhs.z()};
}

/**
 * @brief The Hamilton product: as rotations, @p rhs then @p lhs.
 * @tparam T The element type
 * @param[in] lhs The rotation applied second
 * @param[in] rhs The rotation applied first
 * @return `lhs * rhs`, the same as `rhs | lhs`.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator*(const Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    const auto [ax, ay, az, aw] = lhs;
    const auto [bx, by, bz, bw] = rhs;
    return {aw * bw - ax * bx - ay * by - az * bz, aw * bx + ax * bw + ay * bz - az * by,
            aw * by + ay * bw + az * bx - ax * bz, aw * bz + az * bw + ax * by - ay * bx};
}

/**
 * @brief Rotates a vector by a unit quaternion, GLM `q * v`; the pipeline
 *        spells it `direction(v) | q`.
 * @tparam T The element type
 * @tparam V The type of @p v, vector-like of 3 elements of type @p T
 * @param[in] q The rotation
 * @param[in] v The vector
 * @return @p v turned by @p q.
 */
template <std::floating_point T, VectorLike V>
    requires SameShape<V, Vec3<T>>
constexpr Vec3<T> operator*(const Quaternion<T>& q, const V& v)
{
    return q.rotate_vector(VectorOf<V>{v});
}

/**
 * @brief Scales each coefficient. @tparam T The element type
 * @param[in] q The quaternion
 * @param[in] scalar The factor
 * @return `q * scalar`.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator*(const Quaternion<T>& q, const std::type_identity_t<T> scalar)
{
    return {q.w() * scalar, q.x() * scalar, q.y() * scalar, q.z() * scalar};
}

/**
 * @brief Scales each coefficient. @tparam T The element type
 * @param[in] scalar The factor
 * @param[in] q The quaternion
 * @return `scalar * q`.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator*(const std::type_identity_t<T> scalar, const Quaternion<T>& q)
{
    return q * scalar;
}

/**
 * @brief Divides each coefficient. @tparam T The element type
 * @param[in] q The quaternion
 * @param[in] scalar The divisor
 * @return `q / scalar`.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator/(const Quaternion<T>& q, const std::type_identity_t<T> scalar)
{
    return {q.w() / scalar, q.x() / scalar, q.y() / scalar, q.z() / scalar};
}

/**
 * @brief Adds in place. @tparam T The element type
 * @param[in,out] lhs The quaternion to add to
 * @param[in] rhs The quaternion to add
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr Quaternion<T>& operator+=(Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return lhs = lhs + rhs;
}

/**
 * @brief Subtracts in place. @tparam T The element type
 * @param[in,out] lhs The quaternion to subtract from
 * @param[in] rhs The quaternion to subtract
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr Quaternion<T>& operator-=(Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return lhs = lhs - rhs;
}

/**
 * @brief Multiplies in place: `lhs = lhs * rhs`, so @p rhs applies first.
 * @tparam T The element type
 * @param[in,out] lhs The quaternion to multiply
 * @param[in] rhs The quaternion to multiply by, on the right
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr Quaternion<T>& operator*=(Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return lhs = lhs * rhs;
}

/**
 * @brief Scales in place. @tparam T The element type
 * @param[in,out] lhs The quaternion to scale
 * @param[in] scalar The factor
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr Quaternion<T>& operator*=(Quaternion<T>& lhs, const std::type_identity_t<T> scalar)
{
    return lhs = lhs * scalar;
}

/**
 * @brief Divides in place. @tparam T The element type
 * @param[in,out] lhs The quaternion to divide
 * @param[in] scalar The divisor
 * @return @p lhs.
 */
template <std::floating_point T>
constexpr Quaternion<T>& operator/=(Quaternion<T>& lhs, const std::type_identity_t<T> scalar)
{
    return lhs = lhs / scalar;
}

/**
 * @brief Chains two rotations into one quaternion: @p first, then @p second.
 * @tparam T The element type
 * @param[in] first The rotation applied first
 * @param[in] second The rotation applied second
 * @return `second * first`, still a quaternion rather than a chain.
 */
template <std::floating_point T>
constexpr Quaternion<T> operator|(const Quaternion<T>& first, const Quaternion<T>& second)
{
    return second * first;
}
/// @}

/// @name Functions
/// @{

/**
 * @brief Dot product summed in pairs.
 * @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @return The sum of the products of the coefficients: the cosine of half the
 *         angle between two unit rotations.
 */
template <std::floating_point T>
constexpr T dot(const Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    const auto [ax, ay, az, aw] = lhs;
    const auto [bx, by, bz, bw] = rhs;
    return (aw * bw + ax * bx) + (ay * by + az * bz);
}

/**
 * @brief Squared length. @tparam T The element type
 * @param[in] q The quaternion
 * @return `dot(q, q)`.
 */
template <std::floating_point T>
constexpr T length2(const Quaternion<T>& q)
{
    return q.length2();
}

/**
 * @brief Length, GLM `length`. @tparam T The element type
 * @param[in] q The quaternion
 * @return The square root of `dot(q, q)`.
 */
template <std::floating_point T>
inline T length(const Quaternion<T>& q)
{
    return q.length();
}

/**
 * @brief Unit quaternion, GLM `normalize`. @tparam T The element type
 * @param[in] q The quaternion
 * @return @p q divided by its length; the identity for zero, as in GLM.
 */
template <std::floating_point T>
inline Quaternion<T> normalize(const Quaternion<T>& q)
{
    return q.normalize();
}

/**
 * @brief Conjugate, GLM `conjugate`. @tparam T The element type
 * @param[in] q The quaternion
 * @return `(w, -x, -y, -z)`.
 */
template <std::floating_point T>
constexpr Quaternion<T> conjugate(const Quaternion<T>& q)
{
    return q.conjugate();
}

/**
 * @brief Spherical linear interpolation along the shorter arc, GLM `slerp`.
 *
 * Nearly equal rotations blend linearly, unnormalized, to avoid dividing by
 * a sine closer 0, as in GLM.
 *
 * @tparam T The element type
 * @param[in] from The rotation at 0, unit length
 * @param[in] to The rotation at 1, unit length
 * @param[in] t The blend, 0 to 1
 * @return The rotation a fraction @p t of the way, at constant angular speed.
 */
template <std::floating_point T>
inline Quaternion<T> slerp(const Quaternion<T>& from,
                           const Quaternion<T>& to,
                           const std::type_identity_t<T> t)
{
    T cosTheta           = dot(from, to);
    Quaternion<T> closer = to;
    if (cosTheta < T{0})
    {
        closer   = -to;
        cosTheta = -cosTheta;
    }
    if (cosTheta > T{1} - EPSILON<T>)
        return from + (closer - from) * t;

    const T angle = std::acos(cosTheta);
    return (std::sin((T{1} - t) * angle) * from + std::sin(t * angle) * closer) / std::sin(angle);
}

/**
 * @brief Spherical linear interpolation with extra half turns, GLM `slerp`
 *        with a spin count.
 * @tparam T The element type
 * @param[in] from The rotation at 0, unit length
 * @param[in] to The rotation at 1, unit length
 * @param[in] t The blend, 0 to 1
 * @param[in] spins How many extra half turns of the 4D sphere to make, so
 *                  each spin is a full extra turn in 3D
 * @return The rotation a fraction @p t of the way.
 */
template <std::floating_point T>
inline Quaternion<T> slerp(const Quaternion<T>& from,
                           const Quaternion<T>& to,
                           const std::type_identity_t<T> t,
                           const std::int32_t spins)
{
    T cosTheta           = dot(from, to);
    Quaternion<T> closer = to;
    if (cosTheta < T{0})
    {
        closer   = -to;
        cosTheta = -cosTheta;
    }
    if (cosTheta > T{1} - EPSILON<T>)
        return from + (closer - from) * t;

    const T angle = std::acos(cosTheta);
    const T phi   = angle + static_cast<T>(spins) * PI<T>;
    return (std::sin(angle - t * phi) * from + std::sin(t * phi) * closer) / std::sin(angle);
}

/**
 * @brief Normalized linear interpolation along the shorter arc: cheaper than
 *        slerp(), and as smooth, but faster in the middle of the arc.
 * @tparam T The element type
 * @param[in] from The rotation at 0, unit length
 * @param[in] to The rotation at 1, unit length
 * @param[in] t The blend, 0 to 1
 * @return The normalized linear blend of the two rotations.
 */
template <std::floating_point T>
inline Quaternion<T> nlerp(const Quaternion<T>& from,
                           const Quaternion<T>& to,
                           const std::type_identity_t<T> t)
{
    const Quaternion<T> closer = dot(from, to) < T{0} ? -to : to;
    return normalize(from + (closer - from) * t);
}

/**
 * @brief The rotation about an axis, GLM `angleAxis`; the rotate() of the
 *        pipeline as a quaternion.
 *
 * Unlike GLM, the axis needs no normalizing, as for rotate().
 *
 * @tparam V The type of @p axis, vector-like of 3 floating-point elements
 * @param[in] angle The angle in radians, counterclockwise looking down
 *                  @p axis toward the origin
 * @param[in] axis The axis of rotation, of any non-zero length
 * @return The rotation, unit length.
 */
template <VectorLike V>
    requires(std::floating_point<ValueTypeOf<V>> && SIZE_OF<V> == 3)
inline Quaternion<ValueTypeOf<V>> angle_axis(const ValueTypeOf<V> angle, const V& axis)
{
    using T      = ValueTypeOf<V>;
    const T half = angle * T{0.5};
    return {std::cos(half), normalize(axis) * std::sin(half)};
}

/**
 * @brief The rotation that turns the forward axis to a direction, GLM
 *        `quatLookAt`: -z right-handed, +z left-handed.
 * @tparam Handedness aest::math::RightHanded, the default, or
 *                    aest::math::LeftHanded
 * @tparam D The type of @p direction, vector-like of 3 floating-point elements
 * @tparam U The type of @p up, of the same shape
 * @param[in] direction The direction to look in, unit length
 * @param[in] up The up direction, not parallel to @p direction
 * @return The rotation.
 */
template <HandednessTag Handedness = RightHanded, VectorLike D, VectorLike U>
    requires(std::floating_point<ValueTypeOf<D>> && SIZE_OF<D> == 3 && SameShape<D, U>)
inline Quaternion<ValueTypeOf<D>> look_rotation(const D& direction, const U& up)
{
    using T = ValueTypeOf<D>;
    const Vec3<T> forward{direction};
    const Vec3<T> back     = std::same_as<Handedness, RightHanded> ? -forward : forward;
    const Vec3<T> right    = cross(up, back);
    const Vec3<T> unitSide = right * (T{1} / std::sqrt(std::max(T{0.00001}, dot(right, right))));
    return Quaternion<T>::from_matrix(Mat3<T>{unitSide, cross(back, unitSide), back});
}

/**
 * @brief The angle of a rotation, GLM `angle`.
 * @tparam T The element type
 * @param[in] q The rotation, unit length
 * @return The angle in radians, 0 to 2 pi.
 */
template <std::floating_point T>
inline T angle(const Quaternion<T>& q)
{
    const auto [x, y, z, w] = q;
    if (std::abs(w) > COS_ONE_OVER_TWO<T>)
    {
        const T a = std::asin(std::sqrt(x * x + y * y + z * z)) * T{2};
        return w < T{0} ? PI<T> * T{2} - a : a;
    }
    return std::acos(w) * T{2};
}

/**
 * @brief The axis of a rotation, GLM `axis`.
 * @tparam T The element type
 * @param[in] q The rotation, unit length
 * @return The unit axis; +z for the identity, which has none.
 */
template <std::floating_point T>
inline Vec3<T> axis(const Quaternion<T>& q)
{
    const auto [x, y, z, w] = q;
    const T sinSquared      = T{1} - w * w;
    if (sinSquared <= T{0})
        return {T{0}, T{0}, T{1}};
    const T scale = T{1} / std::sqrt(sinSquared);
    return {x * scale, y * scale, z * scale};
}

/**
 * @brief The pitch of a rotation, its angle about x, GLM `pitch`.
 * @tparam T The element type
 * @param[in] q The rotation, unit length
 * @return The pitch in radians.
 */
template <std::floating_point T>
inline T pitch(const Quaternion<T>& q)
{
    const auto [x, y, z, w] = q;
    const T sine            = T{2} * (y * z + w * x);
    const T cosine          = w * w - x * x - y * y + z * z;
    if (std::abs(cosine) <= EPSILON<T> && std::abs(sine) <= EPSILON<T>)
        return T{2} * std::atan2(x, w);
    return std::atan2(sine, cosine);
}

/**
 * @brief The yaw of a rotation, its angle about y, GLM `yaw`.
 * @tparam T The element type
 * @param[in] q The rotation, unit length
 * @return The yaw in radians, -pi/2 to pi/2.
 */
template <std::floating_point T>
inline T yaw(const Quaternion<T>& q)
{
    const auto [x, y, z, w] = q;
    return std::asin(std::clamp(T{-2} * (x * z - w * y), T{-1}, T{1}));
}

/**
 * @brief The roll of a rotation, its angle about z, GLM `roll`.
 * @tparam T The element type
 * @param[in] q The rotation, unit length
 * @return The roll in radians.
 */
template <std::floating_point T>
inline T roll(const Quaternion<T>& q)
{
    const auto [x, y, z, w] = q;
    const T sine            = T{2} * (x * y + w * z);
    const T cosine          = w * w + x * x - y * y - z * z;
    if (std::abs(cosine) <= EPSILON<T> && std::abs(sine) <= EPSILON<T>)
        return T{0};
    return std::atan2(sine, cosine);
}

/**
 * @brief The Euler angles of a rotation, GLM `eulerAngles`: what
 *        Quaternion::from_euler() turns back into it. GLM's `eulerAngles`
 *        is `euler_angles<X, Y, Z>`.
 * @tparam A The first axis to apply
 * @tparam B The second axis
 * @tparam C The third axis
 * @tparam T The element type
 * @param[in] q The rotation, unit length
 * @return The angles about @p A, @p B and @p C, in radians, in the ranges
 *         of euler_angles() for a matrix.
 */
template <std::size_t A, std::size_t B, std::size_t C, std::floating_point T>
    requires EulerOrder<A, B, C>
inline Vec3<T> euler_angles(const Quaternion<T>& q)
{
    return euler_angles<A, B, C>(q.basis());
}
/// @}

/// @name Comparisons (GLM `ext/quaternion_relational`)
/// @{

/**
 * @brief Compares two quaternions coefficient by coefficient, GLM `equal`.
 * @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @return The `bool` vector of the equality of x, y, z and w.
 */
template <std::floating_point T>
constexpr Vec4<bool> equal(const Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return {lhs.x() == rhs.x(), lhs.y() == rhs.y(), lhs.z() == rhs.z(), lhs.w() == rhs.w()};
}

/**
 * @brief Compares two quaternions within a tolerance, GLM `equal`.
 * @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @param[in] epsilon The tolerance
 * @return The `bool` vector of whether x, y, z and w differ by at most @p epsilon.
 */
template <std::floating_point T>
constexpr Vec4<bool> equal(const Quaternion<T>& lhs,
                           const Quaternion<T>& rhs,
                           const std::type_identity_t<T> epsilon)
{
    const auto closer = [epsilon](const T a, const T b)
    {
        const T difference = a - b;
        return (difference < T{0} ? -difference : difference) <= epsilon;
    };
    return {closer(lhs.x(), rhs.x()), closer(lhs.y(), rhs.y()), closer(lhs.z(), rhs.z()),
            closer(lhs.w(), rhs.w())};
}

/**
 * @brief Compares two quaternions coefficient by coefficient, GLM `notEqual`.
 * @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @return The `bool` vector of the inequality of x, y, z and w.
 */
template <std::floating_point T>
constexpr Vec4<bool> not_equal(const Quaternion<T>& lhs, const Quaternion<T>& rhs)
{
    return {lhs.x() != rhs.x(), lhs.y() != rhs.y(), lhs.z() != rhs.z(), lhs.w() != rhs.w()};
}

/**
 * @brief Compares two quaternions within a tolerance, GLM `notEqual`.
 * @tparam T The element type
 * @param[in] lhs The first quaternion
 * @param[in] rhs The second quaternion
 * @param[in] epsilon The tolerance
 * @return The `bool` vector of whether x, y, z and w differ by more than @p epsilon.
 */
template <std::floating_point T>
constexpr Vec4<bool> not_equal(const Quaternion<T>& lhs,
                               const Quaternion<T>& rhs,
                               const std::type_identity_t<T> epsilon)
{
    const Vec4<bool> close = equal(lhs, rhs, epsilon);
    return {!close.x(), !close.y(), !close.z(), !close.w()};
}
/// @}
} // namespace aest::math
