/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Decompose.cppm
 * @brief Partition `aest.math:decompose`: a 4x4 transform taken apart into
 *        translation, rotation, scale, skew and perspective, and put back
 *        together, after GLM's `gtx/matrix_decompose`.
 *
 * decompose() needs square roots and runs at run time;
 * Decomposition::matrix() is `constexpr`.
 */
export module aest.math:decompose;

import std;
import :constants;
import :geometric;
import :matrix;
import :matrix_functions;
import :quaternion;
import :vector;

export namespace aest::math
{
/**
 * @brief The parts of a 4x4 transform, as decompose() takes it apart:
 *        `perspective * translation * rotation * skew * scale`, applied
 *        right to left. A value-initialized one is the identity.
 * @tparam T The element type, a floating-point type
 */
template <std::floating_point T>
struct Decomposition
{
    Vec3<T> translation;                                ///< The translation.
    Quaternion<T> rotation = Quaternion<T>::identity(); ///< The rotation, unit length.
    Vec3<T> scale{T{1}}; ///< The scale along each axis, negative for a mirror image.
    Vec3<T> skew;        ///< The shear factors: y into z, x into z, x into y.
    Vec4<T> perspective{T{0}, T{0}, T{0}, T{1}}; ///< The last row of the perspective part.

    /**
     * @brief The transform the parts make, GLM `recompose`.
     * @return The matrix; decompose() of a matrix gives it back divided by
     *         its element (3, 3).
     */
    [[nodiscard]] constexpr Mat4<T> matrix() const noexcept
    {
        // The linear part rotation * skew * scale, column by column; skew
        // is the unit upper triangular matrix of the Gram-Schmidt steps
        const Mat3<T> basis = rotation.basis();
        const Vec3<T> x     = basis[0] * scale.x();
        const Vec3<T> y     = (basis[1] + basis[0] * skew.z()) * scale.y();
        const Vec3<T> z     = (basis[2] + basis[0] * skew.y() + basis[1] * skew.x()) * scale.z();
        const Vec3<T> p{perspective};

        // The perspective part is the identity with its last row replaced,
        // so the product changes only the last row
        return {Vec4<T>{x, dot(p, x)}, Vec4<T>{y, dot(p, y)}, Vec4<T>{z, dot(p, z)},
                Vec4<T>{translation, dot(p, translation) + perspective.w()}};
    }
};

using Decompositionf = Decomposition<float>;  ///< A decomposition of `float`.
using Decompositiond = Decomposition<double>; ///< A decomposition of `double`.

/**
 * @brief Takes a 4x4 transform apart, GLM `decompose`.
 *
 * The matrix is divided by its element (3, 3) first. The perspective part
 * makes its last row; translation, the Gram-Schmidt steps on the columns of
 * the upper-left 3x3 block give the scale and skew, and what remains is the
 * rotation.
 *
 * @note GLM fails when the determinant of the upper-left block is below
 *       `epsilon`, which rejects small scales; here the test is relative to
 *       the lengths of its columns.
 *
 * @tparam T The element type
 * @param[in] matrix The transform
 * @return Its parts, which Decomposition::matrix() puts back together, or
 *         nothing if its element (3, 3) is zero or its upper-left 3x3
 *         block is singular.
 */
template <std::floating_point T>
inline std::optional<Decomposition<T>> decompose(const Mat4<T>& matrix)
{
    if (matrix(3, 3) == T{0})
        return std::nullopt;
    const Mat4<T> local = matrix * (T{1} / matrix(3, 3));

    Vec3<T> x{local[0]};
    Vec3<T> y{local[1]};
    Vec3<T> z{local[2]};
    const T volume = std::abs(dot(x, cross(y, z)));
    if (!(volume > EPSILON<T> * length(x) * length(y) * length(z)))
        return std::nullopt;

    Decomposition<T> parts;
    const Vec4<T> lastRow = row(local, 3);
    if (lastRow.x() != T{0} || lastRow.y() != T{0} || lastRow.z() != T{0})
    {
        // lastRow = perspective^T * affine, so perspective solves it
        const Mat4<T> affine = row(local, 3, Vec4<T>{T{0}, T{0}, T{0}, T{1}});
        parts.perspective    = transpose(inverse(affine)) * lastRow;
    }
    parts.translation = Vec3<T>{local[3]};

    // Gram-Schmidt: each column's length is its scale, and what it shares
    // with the columns before it is the skew
    parts.scale.x() = length(x);
    x               = x / parts.scale.x();
    parts.skew.z()  = dot(x, y);
    y               = y - x * parts.skew.z();
    parts.scale.y() = length(y);
    y               = y / parts.scale.y();
    parts.skew.z() /= parts.scale.y();
    parts.skew.y()  = dot(x, z);
    z               = z - x * parts.skew.y();
    parts.skew.x()  = dot(y, z);
    z               = z - y * parts.skew.x();
    parts.scale.z() = length(z);
    z               = z / parts.scale.z();
    parts.skew.y() /= parts.scale.z();
    parts.skew.x() /= parts.scale.z();

    // A mirror image: flip the axes and scales, so the rest is a rotation
    if (dot(x, cross(y, z)) < T{0})
    {
        parts.scale = -parts.scale;
        x           = -x;
        y           = -y;
        z           = -z;
    }
    parts.rotation = Quaternion<T>::from_matrix(Mat3<T>{x, y, z});
    return parts;
}
} // namespace aest::math
