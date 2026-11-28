/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file OrbitCamera.hpp
 * @brief The camera and the drawing helpers the 3D visual examples share: a
 *        camera orbiting the origin, the mapping between the world and the
 *        window that aest.math computes, and lines of the world drawn with ImGui.
 *
 * Include it after Window.hpp, as that one says.
 */
#pragma once

namespace aest::examples
{
/** @brief The colors of the x, y and z axes: red, green and blue. */
constexpr std::array<ImU32, 3> AXIS_COLORS{IM_COL32(225, 80, 80, 255), IM_COL32(110, 200, 90, 255),
                                           IM_COL32(80, 140, 240, 255)};

/** @brief A camera orbiting the origin, and the window it draws into. */
struct OrbitCamera
{
    float yaw      = 0.7F;  ///< Its turn about the world y axis, in radians.
    float pitch    = 0.45F; ///< Its height above the ground, as an angle in radians.
    float distance = 9;     ///< Its distance from the origin, which it looks at.

    math::Mat4<float> view;       ///< The view matrix of the frame.
    math::Mat4<float> projection; ///< The projection matrix of the frame.
    math::Vec4<float> viewport;   ///< The window: x, y, width and height, in points.

    /**
     * @brief Sets up the matrices of a frame.
     * @param[in] size The size of the window, in points
     */
    inline void update(const math::Vec2<float>& size)
    {
        using math::letters::X;
        using math::letters::Y;

        // Out along +z, raised by the pitch, then swung round by the yaw
        const math::Vec3 eye =
            math::point(math::Vec3{0.F, 0.F, distance}) | math::rotate<X, Y>(-pitch, yaw);
        view       = math::look_at(eye, math::Vec3{0.F}, math::Vec3{0.F, 1.F, 0.F});
        projection = math::perspective(math::radians(50.F), size.x() / size.y(), 0.1F, 100);
        viewport   = math::Vec4<float>{0, 0, size.x(), size.y()};
    }

    /**
     * @brief Orbits by a mouse movement.
     * @param[in] delta The movement, in points
     */
    inline void orbit(const ImVec2& delta)
    {
        yaw -= delta.x * 0.01F;
        pitch = std::clamp(pitch + delta.y * 0.01F, -1.4F, 1.4F);
    }

    /**
     * @brief Moves closer or farther by a turn of the mouse wheel.
     * @param[in] wheel The turn, positive toward the scene
     */
    inline void zoom(const float wheel)
    {
        distance = std::clamp(distance * (1 - wheel * 0.1F), 2.F, 30.F);
    }

    /**
     * @brief Where a point of the world lands in the window.
     * @param[in] world The point
     * @return The position in ImGui's coordinates, or nothing behind the eye.
     */
    [[nodiscard]] inline std::optional<ImVec2> to_screen(const math::Vec3<float>& world) const
    {
        if ((projection * (view * math::Vec4{world, 1.F})).w() <= 0.1F)
            return std::nullopt;

        // project() measures y up from the bottom, as OpenGL does; ImGui down from the top
        const math::Vec3 window = math::project(world, view, projection, viewport);
        return ImVec2{window.x(), viewport.w() - window.y()};
    }

    /**
     * @brief The ray from the eye through a position in the window.
     * @param[in] mouse The position, in ImGui's coordinates
     * @return The ray, of unit direction.
     */
    [[nodiscard]] inline math::Ray<float> ray_at(const ImVec2& mouse) const
    {
        const math::Vec2 pixel{mouse.x, viewport.w() - mouse.y};
        const math::Vec3 near = math::unproject(math::Vec3{pixel, 0.F}, view, projection, viewport);
        const math::Vec3 far  = math::unproject(math::Vec3{pixel, 1.F}, view, projection, viewport);
        return {near, math::normalize(far - near)};
    }
};

/**
 * @brief Draws a segment of the world.
 * @param[in,out] draw The list to draw into
 * @param[in] camera The camera
 * @param[in] from One end
 * @param[in] to The other end
 * @param[in] color The color
 * @param[in] thickness The width, in points
 */
inline void line(ImDrawList& draw,
                 const OrbitCamera& camera,
                 const math::Vec3<float>& from,
                 const math::Vec3<float>& to,
                 const ImU32 color,
                 const float thickness = 1.5F)
{
    const auto start = camera.to_screen(from);
    const auto end   = camera.to_screen(to);
    if (start && end)
        draw.AddLine(*start, *end, color, thickness);
}

/**
 * @brief Draws an arrow of the world: a segment with a dot at its tip.
 * @param[in,out] draw The list to draw into
 * @param[in] camera The camera
 * @param[in] from Its foot
 * @param[in] to Its tip
 * @param[in] color The color
 * @param[in] thickness The width, in points
 */
inline void arrow(ImDrawList& draw,
                  const OrbitCamera& camera,
                  const math::Vec3<float>& from,
                  const math::Vec3<float>& to,
                  const ImU32 color,
                  const float thickness = 2)
{
    line(draw, camera, from, to, color, thickness);
    if (const auto tip = camera.to_screen(to))
        draw.AddCircleFilled(*tip, thickness * 1.8F, color);
}

/**
 * @brief Draws the ground: a grid on the plane y = 0.
 * @param[in,out] draw The list to draw into
 * @param[in] camera The camera
 * @param[in] half How far the grid reaches from the origin, in whole units
 */
inline void ground(ImDrawList& draw, const OrbitCamera& camera, const float half = 5)
{
    for (float at = -half; at <= half; ++at)
    {
        const ImU32 color = at == 0 ? IM_COL32(120, 120, 130, 255) : IM_COL32(60, 62, 70, 255);
        line(draw, camera, math::Vec3{at, 0.F, -half}, math::Vec3{at, 0.F, half}, color, 1);
        line(draw, camera, math::Vec3{-half, 0.F, at}, math::Vec3{half, 0.F, at}, color, 1);
    }
}
} // namespace aest::examples
