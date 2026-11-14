/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file ClipSpace.cppm
 * @brief Partition `aest.math:clip_space`: the projections of GLM's
 *        `ext/matrix_clip_space` and `ext/matrix_projection`, ortho(),
 *        frustum(), perspective() and the others, for every convention.
 *
 * Each projection takes the conventions as template arguments, a
 * aest::math::HandednessTag then a aest::math::DepthTag, by default
 * aest::math::RightHanded and aest::math::ZeroToOne:
 * `perspective<LeftHanded, ReversedZ>(fovY, aspect, nearPlane, farPlane)`,
 * where GLM spells the convention in the name, `perspectiveLH_ZO`.
 *
 * The planes are `nearPlane` and `farPlane`, since `near` and `far` are
 * macros in `<windows.h>`. ortho(), frustum(), project(), un_project() and
 * pick_matrix() are `constexpr`; the projections from an angle need
 * `<cmath>` and run at run time.
 */
export module aest.math:clip_space;

import std;
import :constants;
import :matrix;
import :matrix_functions;
import :transform;
import :vector;
import :vector_traits;

namespace aest::math::detail
{
/**
 * @brief Writes the depth row and the `w` row of a perspective projection
 *        with a finite far plane, which frustum(), perspective() and
 *        perspective_fov() share.
 * @tparam Handedness The handedness of view space
 * @tparam Depth The depth range of clip space
 * @tparam T The element type
 * @param[in,out] result The projection, whose rows 2 and 3 are written
 * @param[in] nearPlane The distance to the near plane, positive
 * @param[in] farPlane The distance to the far plane, positive
 */
template <HandednessTag Handedness, DepthTag Depth, std::floating_point T>
constexpr void perspective_depth(Mat4<T>& result, const T nearPlane, const T farPlane)
{
    if constexpr (std::same_as<Depth, ReversedZ>)
    {
        perspective_depth<Handedness, ZeroToOne>(result, farPlane, nearPlane);
    }
    else
    {
        constexpr bool right = std::same_as<Handedness, RightHanded>;
        result(3, 2)         = right ? T{-1} : T{1};
        if constexpr (std::same_as<Depth, ZeroToOne>)
        {
            result(2, 2) =
                right ? farPlane / (nearPlane - farPlane) : farPlane / (farPlane - nearPlane);
            result(2, 3) = -(farPlane * nearPlane) / (farPlane - nearPlane);
        }
        else
        {
            const T depth = (farPlane + nearPlane) / (farPlane - nearPlane);
            result(2, 2)  = right ? -depth : depth;
            result(2, 3)  = -(T{2} * farPlane * nearPlane) / (farPlane - nearPlane);
        }
    }
}

/**
 * @brief Writes the depth row of an orthographic projection.
 * @tparam Handedness The handedness of view space
 * @tparam Depth The depth range of clip space
 * @tparam T The element type
 * @param[in,out] result The projection, whose row 2 is written
 * @param[in] nearPlane The distance to the near plane
 * @param[in] farPlane The distance to the far plane
 */
template <HandednessTag Handedness, DepthTag Depth, std::floating_point T>
constexpr void ortho_depth(Mat4<T>& result, const T nearPlane, const T farPlane)
{
    if constexpr (std::same_as<Depth, ReversedZ>)
    {
        ortho_depth<Handedness, ZeroToOne>(result, farPlane, nearPlane);
    }
    else
    {
        constexpr bool right = std::same_as<Handedness, RightHanded>;
        if constexpr (std::same_as<Depth, ZeroToOne>)
        {
            result(2, 2) = (right ? T{-1} : T{1}) / (farPlane - nearPlane);
            result(2, 3) = -nearPlane / (farPlane - nearPlane);
        }
        else
        {
            result(2, 2) = (right ? T{-2} : T{2}) / (farPlane - nearPlane);
            result(2, 3) = -(farPlane + nearPlane) / (farPlane - nearPlane);
        }
    }
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief Orthographic projection
 *
 * It maps the box from (@p left, @p bottom, -@p nearPlane) to (@p right,
 * @p top, -@p farPlane) in right-handed view space, or +z in left-handed,
 * onto clip space.
 *
 * @tparam Handedness aest::math::RightHanded (default) or
 *                    aest::math::LeftHanded
 * @tparam Depth aest::math::ZeroToOne (default),
 *               aest::math::NegativeOneToOne or aest::math::ReversedZ
 * @tparam T The element type, a floating-point type
 * @param[in] left The x of the left plane
 * @param[in] right The x of the right plane
 * @param[in] bottom The y of the bottom plane
 * @param[in] top The y of the top plane
 * @param[in] nearPlane The distance to the near plane
 * @param[in] farPlane The distance to the far plane
 * @return The projection matrix.
 */
template <HandednessTag Handedness = RightHanded, DepthTag Depth = ZeroToOne, std::floating_point T>
constexpr Mat4<T> ortho(const T left,
                        const std::type_identity_t<T> right,
                        const std::type_identity_t<T> bottom,
                        const std::type_identity_t<T> top,
                        const std::type_identity_t<T> nearPlane,
                        const std::type_identity_t<T> farPlane)
{
    Mat4<T> result{T{1}};
    result(0, 0) = T{2} / (right - left);
    result(1, 1) = T{2} / (top - bottom);
    result(0, 3) = -(right + left) / (right - left);
    result(1, 3) = -(top + bottom) / (top - bottom);
    detail::ortho_depth<Handedness, Depth>(result, nearPlane, farPlane);
    return result;
}

/**
 * @brief 2D orthographic projection: it keeps z between -1 and 1, flipped.
 *
 * @tparam T The element type, a floating-point type
 * @param[in] left The x of the left edge
 * @param[in] right The x of the right edge
 * @param[in] bottom The y of the bottom edge
 * @param[in] top The y of the top edge
 * @return The projection matrix.
 */
template <std::floating_point T>
constexpr Mat4<T> ortho(const T left,
                        const std::type_identity_t<T> right,
                        const std::type_identity_t<T> bottom,
                        const std::type_identity_t<T> top)
{
    Mat4<T> result{T{1}};
    result(0, 0) = T{2} / (right - left);
    result(1, 1) = T{2} / (top - bottom);
    result(2, 2) = T{-1};
    result(0, 3) = -(right + left) / (right - left);
    result(1, 3) = -(top + bottom) / (top - bottom);
    return result;
}

/**
 * @brief Perspective projection of a view frustum given by its near plane,
 *        as OpenGL's `glFrustum`.
 *
 * @tparam Handedness aest::math::RightHanded (default) or
 *                    aest::math::LeftHanded
 * @tparam Depth aest::math::ZeroToOne (default),
 *               aest::math::NegativeOneToOne or aest::math::ReversedZ
 * @tparam T The element type, a floating-point type
 * @param[in] left The x of the left edge of the near plane
 * @param[in] right The x of the right edge of the near plane
 * @param[in] bottom The y of the bottom edge of the near plane
 * @param[in] top The y of the top edge of the near plane
 * @param[in] nearPlane The distance to the near plane, positive
 * @param[in] farPlane The distance to the far plane, greater
 * @return The projection matrix.
 */
template <HandednessTag Handedness = RightHanded, DepthTag Depth = ZeroToOne, std::floating_point T>
constexpr Mat4<T> frustum(const T left,
                          const std::type_identity_t<T> right,
                          const std::type_identity_t<T> bottom,
                          const std::type_identity_t<T> top,
                          const std::type_identity_t<T> nearPlane,
                          const std::type_identity_t<T> farPlane)
{
    constexpr bool rightHanded = std::same_as<Handedness, RightHanded>;
    const T centerX            = (right + left) / (right - left);
    const T centerY            = (top + bottom) / (top - bottom);

    Mat4<T> result;
    result(0, 0) = (T{2} * nearPlane) / (right - left);
    result(1, 1) = (T{2} * nearPlane) / (top - bottom);
    result(0, 2) = rightHanded ? centerX : -centerX;
    result(1, 2) = rightHanded ? centerY : -centerY;
    detail::perspective_depth<Handedness, Depth>(result, nearPlane, farPlane);
    return result;
}

/**
 * @brief Symmetric perspective projection, GLM `perspective`.
 * @tparam Handedness aest::math::RightHanded (default), or
 *                    aest::math::LeftHanded
 * @tparam Depth aest::math::ZeroToOne (default),
 *               aest::math::NegativeOneToOne or aest::math::ReversedZ
 * @tparam T The element type, a floating-point type
 * @param[in] fovY The vertical field of view, in radians
 * @param[in] aspect The width over the height of the viewport, not 0
 * @param[in] nearPlane The distance to the near plane, positive
 * @param[in] farPlane The distance to the far plane, greater
 * @return The projection matrix.
 */
template <HandednessTag Handedness = RightHanded, DepthTag Depth = ZeroToOne, std::floating_point T>
inline Mat4<T> perspective(const T fovY,
                           const std::type_identity_t<T> aspect,
                           const std::type_identity_t<T> nearPlane,
                           const std::type_identity_t<T> farPlane)
{
    const T tanHalfFovY = std::tan(fovY / T{2});

    Mat4<T> result;
    result(0, 0) = T{1} / (aspect * tanHalfFovY);
    result(1, 1) = T{1} / tanHalfFovY;
    detail::perspective_depth<Handedness, Depth>(result, nearPlane, farPlane);
    return result;
}

/**
 * @brief Symmetric perspective projection from the size of the viewport,
 *        GLM `perspectiveFov`.
 * @tparam Handedness aest::math::RightHanded (default), or
 *                    aest::math::LeftHanded
 * @tparam Depth aest::math::ZeroToOne (default),
 *               aest::math::NegativeOneToOne or aest::math::ReversedZ
 * @tparam T The element type, a floating-point type
 * @param[in] fov The vertical field of view, in radians, positive
 * @param[in] width The width of the viewport, positive
 * @param[in] height The height of the viewport, positive
 * @param[in] nearPlane The distance to the near plane, positive
 * @param[in] farPlane The distance to the far plane, greater
 * @return The projection matrix.
 */
template <HandednessTag Handedness = RightHanded, DepthTag Depth = ZeroToOne, std::floating_point T>
inline Mat4<T> perspective_fov(const T fov,
                               const std::type_identity_t<T> width,
                               const std::type_identity_t<T> height,
                               const std::type_identity_t<T> nearPlane,
                               const std::type_identity_t<T> farPlane)
{
    const T scaleY = std::cos(T{0.5} * fov) / std::sin(T{0.5} * fov);

    Mat4<T> result;
    result(0, 0) = scaleY * height / width;
    result(1, 1) = scaleY;
    detail::perspective_depth<Handedness, Depth>(result, nearPlane, farPlane);
    return result;
}

/**
 * @brief Symmetric perspective projection with the far plane at infinity,
 *        GLM `infinitePerspective`.
 *
 * With aest::math::ReversedZ, the near plane maps to 1 and infinity to 0.
 *
 * @tparam Handedness aest::math::RightHanded (default), or
 *                    aest::math::LeftHanded
 * @tparam Depth aest::math::ZeroToOne (default),
 *               aest::math::NegativeOneToOne or aest::math::ReversedZ
 * @tparam T The element type, a floating-point type
 * @param[in] fovY The vertical field of view, in radians
 * @param[in] aspect The width over the height of the viewport, not 0
 * @param[in] nearPlane The distance to the near plane, positive
 * @return The projection matrix.
 */
template <HandednessTag Handedness = RightHanded, DepthTag Depth = ZeroToOne, std::floating_point T>
inline Mat4<T> infinite_perspective(const T fovY,
                                    const std::type_identity_t<T> aspect,
                                    const std::type_identity_t<T> nearPlane)
{
    constexpr bool right = std::same_as<Handedness, RightHanded>;
    const T range        = std::tan(fovY / T{2}) * nearPlane;
    const T leftEdge     = -range * aspect;
    const T rightEdge    = range * aspect;

    Mat4<T> result;
    result(0, 0) = (T{2} * nearPlane) / (rightEdge - leftEdge);
    result(1, 1) = (T{2} * nearPlane) / (range + range);
    result(3, 2) = right ? T{-1} : T{1};
    if constexpr (std::same_as<Depth, ReversedZ>)
    {
        result(2, 3) = nearPlane;
    }
    else
    {
        result(2, 2) = right ? T{-1} : T{1};
        result(2, 3) = std::same_as<Depth, ZeroToOne> ? -nearPlane : -T{2} * nearPlane;
    }
    return result;
}

/**
 * @brief Right-handed infinite perspective projection with depth -1 to 1,
 *        nudged so that points at infinity fall inside the clip volume,
 *        GLM `tweakedInfinitePerspective`.
 *
 * It follows Lengyel's "Projection Matrix Tricks" (GDC 2007), which
 * counters the rounding of clip-space z that would otherwise clip far
 * geometry; for depth 0 to 1 prefer infinite_perspective() with
 * aest::math::ReversedZ.
 *
 * @tparam T The element type, a floating-point type
 * @param[in] fovY The vertical field of view, in radians
 * @param[in] aspect The width over the height of the viewport, not 0
 * @param[in] nearPlane The distance to the near plane, positive
 * @param[in] epsilon How far to pull infinity in, aest::math::EPSILON by
 *                    default
 * @return The projection matrix.
 */
template <std::floating_point T>
inline Mat4<T> tweaked_infinite_perspective(const T fovY,
                                            const std::type_identity_t<T> aspect,
                                            const std::type_identity_t<T> nearPlane,
                                            const std::type_identity_t<T> epsilon = EPSILON<T>)
{
    Mat4<T> result = infinite_perspective<RightHanded, NegativeOneToOne>(fovY, aspect, nearPlane);
    result(2, 2)   = epsilon - T{1};
    result(2, 3)   = (epsilon - T{2}) * nearPlane;
    return result;
}

/**
 * @brief Maps a point to window coordinates, GLM `project`, as OpenGL's
 *        `gluProject`.
 * @tparam Depth The depth range of @p projection:
 * - aest::math::ZeroToOne (default) and aest::math::ReversedZ keep window z as clip z;
 * - aest::math::NegativeOneToOne maps it to 0 to 1
 * @tparam O The type of @p object, vector-like of 3 floating-point elements
 * @tparam T The element type of the matrices, that of @p object
 * @tparam V The type of @p viewport, vector-like of 4 arithmetic elements
 * @param[in] object The point, in object space
 * @param[in] model The model-view matrix
 * @param[in] projection The projection matrix
 * @param[in] viewport The viewport: x, y, width and height
 * @return The window coordinates of @p object: x and y in pixels, and its
 *         depth.
 */
template <DepthTag Depth = ZeroToOne, VectorLike O, std::floating_point T, VectorLike V>
    requires(SIZE_OF<O> == 3 && std::same_as<ValueTypeOf<O>, T> && SIZE_OF<V> == 4
             && Arithmetic<ValueTypeOf<V>>)
constexpr Vec3<T> project(const O& object,
                          const Mat4<T>& model,
                          const Mat4<T>& projection,
                          const V& viewport)
{
    Vec4<T> clip =
        projection
        * (model * Vec4<T>{element(object, 0), element(object, 1), element(object, 2), T{1}});
    clip /= clip.w;

    const T half = T{0.5};
    return {(clip.x * half + half) * static_cast<T>(element(viewport, 2))
                + static_cast<T>(element(viewport, 0)),
            (clip.y * half + half) * static_cast<T>(element(viewport, 3))
                + static_cast<T>(element(viewport, 1)),
            std::same_as<Depth, NegativeOneToOne> ? clip.z * half + half : clip.z};
}

/**
 * @brief Maps window coordinates back to a point, GLM `unProject`, as
 *        OpenGL's `gluUnProject`: the inverse of project().
 * @tparam Depth The depth range of @p projection, as for project()
 * @tparam W The type of @p window, vector-like of 3 floating-point elements
 * @tparam T The element type of the matrices, that of @p window
 * @tparam V The type of @p viewport, vector-like of 4 arithmetic elements
 * @param[in] window The window coordinates: x and y in pixels, and depth
 * @param[in] model The model-view matrix
 * @param[in] projection The projection matrix
 * @param[in] viewport The viewport: x, y, width and height
 * @return The point in object space.
 * @pre `projection * model` is invertible.
 */
template <DepthTag Depth = ZeroToOne, VectorLike W, std::floating_point T, VectorLike V>
    requires(SIZE_OF<W> == 3 && std::same_as<ValueTypeOf<W>, T> && SIZE_OF<V> == 4
             && Arithmetic<ValueTypeOf<V>>)
constexpr Vec3<T> un_project(const W& window,
                             const Mat4<T>& model,
                             const Mat4<T>& projection,
                             const V& viewport)
{
    const T x = (element(window, 0) - static_cast<T>(element(viewport, 0)))
              / static_cast<T>(element(viewport, 2));
    const T y = (element(window, 1) - static_cast<T>(element(viewport, 1)))
              / static_cast<T>(element(viewport, 3));
    const T z = element(window, 2);

    Vector<T, 4> object =
        inverse(projection * model)
        * Vector<T, 4>{x * T{2} - T{1}, y * T{2} - T{1},
                       std::same_as<Depth, NegativeOneToOne> ? z * T{2} - T{1} : z, T{1}};
    object /= object.w;
    return Vec3<T>{object};
}

/**
 * @brief The matrix that restricts drawing to a region of the viewport,
 *        GLM `pickMatrix`, as OpenGL's `gluPickMatrix`: multiply it before
 *        the projection.
 * @tparam C The type of @p center, vector-like of 2 floating-point elements
 * @tparam D The type of @p delta, of the same shape
 * @tparam V The type of @p viewport, vector-like of 4 arithmetic elements
 * @param[in] center The center of the region, in window coordinates
 * @param[in] delta The width and height of the region, in pixels, positive
 * @param[in] viewport The viewport: x, y, width and height
 * @return The matrix that maps the region to the whole clip volume; the
 *         identity if @p delta is not positive.
 */
template <VectorLike C, VectorLike D, VectorLike V>
    requires(SIZE_OF<C> == 2 && std::floating_point<ValueTypeOf<C>> && SameShape<C, D>
             && SIZE_OF<V> == 4 && Arithmetic<ValueTypeOf<V>>)
constexpr Matrix<ValueTypeOf<C>, 4, 4> pick_matrix(const C& center,
                                                   const D& delta,
                                                   const V& viewport)
{
    using T        = ValueTypeOf<C>;
    const T width  = element(delta, 0);
    const T height = element(delta, 1);
    if (!(width > T{0} && height > T{0}))
        return Mat4<T>::identity();

    const T viewportX      = static_cast<T>(element(viewport, 0));
    const T viewportY      = static_cast<T>(element(viewport, 1));
    const T viewportWidth  = static_cast<T>(element(viewport, 2));
    const T viewportHeight = static_cast<T>(element(viewport, 3));
    const Vec3<T> offset{(viewportWidth - T{2} * (element(center, 0) - viewportX)) / width,
                         (viewportHeight - T{2} * (element(center, 1) - viewportY)) / height, T{0}};
    // Scale the region up to the viewport, then move it to the center
    return (scale(Vec3<T>{viewportWidth / width, viewportHeight / height, T{1}})
            | translate(offset))
        .matrix();
}

} // namespace aest::math
