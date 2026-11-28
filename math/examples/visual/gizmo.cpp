/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file gizmo.cpp
 * @brief An editor's rotation gizmo: drag a ring to turn a box about a world
 *        axis, edit its transform in the panel, and watch decompose() take
 *        the model matrix apart as it changes.
 *
 * Everything on screen is lines that aest.math projects: the camera, the
 * picking ray that grabs a ring and the angle it turns by are the library's,
 * and ImGui only draws the result.
 */

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

import std;
import aest.math;

#include "Window.hpp"

namespace
{
namespace math = aest::math;
using math::Mat4;
using math::Quat;
using math::Vec2;
using math::Vec3;
using math::Vec4;
using math::letters::X;
using math::letters::Y;
using math::letters::Z;

/** @brief The world axes, about which the rings turn. */
constexpr std::array AXES{Vec3{1.F, 0.F, 0.F}, Vec3{0.F, 1.F, 0.F}, Vec3{0.F, 0.F, 1.F}};

/** @brief The colors of the x, y and z axes: red, green and blue. */
constexpr std::array<ImU32, 3> AXIS_COLORS{IM_COL32(225, 80, 80, 255), IM_COL32(110, 200, 90, 255),
                                           IM_COL32(80, 140, 240, 255)};

/** @brief The radius of the rings, in world units. */
constexpr float RING_RADIUS = 1.6F;

/** @brief An orbiting camera, and the window it draws into. */
struct Camera
{
    float yaw      = 0.7F;  ///< Its turn about the world y axis, in radians.
    float pitch    = 0.45F; ///< Its height above the ground, as an angle in radians.
    float distance = 9;     ///< Its distance from the origin, which it looks at.

    Mat4<float> view;       ///< The view matrix of the frame.
    Mat4<float> projection; ///< The projection matrix of the frame.
    Vec4<float> viewport;   ///< The window: x, y, width and height, in points.

    /**
     * @brief Sets up the matrices of a frame.
     * @param[in] size The size of the window, in points
     */
    inline void update(const Vec2<float>& size)
    {
        // Out along +z, raised by the pitch, then swung round by the yaw
        const Vec3 eye = math::point(Vec3{0.F, 0.F, distance}) | math::rotate<X, Y>(-pitch, yaw);
        view           = math::look_at(eye, Vec3{0.F}, Vec3{0.F, 1.F, 0.F});
        projection     = math::perspective(math::radians(50.F), size.x() / size.y(), 0.1F, 100);
        viewport       = Vec4<float>{0, 0, size.x(), size.y()};
    }

    /**
     * @brief Where a point of the world lands in the window.
     * @param[in] world The point
     * @return The position in ImGui's coordinates, or nothing behind the eye.
     */
    [[nodiscard]] inline std::optional<ImVec2> to_screen(const Vec3<float>& world) const
    {
        if ((projection * (view * Vec4{world, 1.F})).w() <= 0.1F)
            return std::nullopt;

        // project() measures y up from the bottom, as OpenGL does; ImGui down from the top
        const Vec3 window = math::project(world, view, projection, viewport);
        return ImVec2{window.x(), viewport.w() - window.y()};
    }

    /**
     * @brief The ray from the eye through a position in the window.
     * @param[in] mouse The position, in ImGui's coordinates
     * @return The ray, of unit direction.
     */
    [[nodiscard]] inline math::Ray<float> ray_at(const ImVec2& mouse) const
    {
        const Vec2 pixel{mouse.x, viewport.w() - mouse.y};
        const Vec3 near = math::unproject(Vec3{pixel, 0.F}, view, projection, viewport);
        const Vec3 far  = math::unproject(Vec3{pixel, 1.F}, view, projection, viewport);
        return {near, math::normalize(far - near)};
    }
};

/** @brief The box being edited, and the drag in progress. */
struct Scene
{
    Vec3<float> translation{0.F, 1.F, 0.F}; ///< Where the box is.
    Vec3<float> scale{1.6F, 1.F, 0.7F};     ///< Its size along its own axes.
    Quat<float> rotation = initial();       ///< How it is turned.
    std::optional<std::size_t> ring;        ///< The ring being dragged, by axis.
    Vec3<float> grabbed;                    ///< Where the drag started, from the box's center.
    Quat<float> before;                     ///< The rotation when the drag started.
    float turned  = 0;                      ///< The angle dragged so far, in radians.
    bool orbiting = false;                  ///< Whether the drag orbits the camera instead.

    /**
     * @brief The rotation the box starts with.
     * @return Yaw 30 degrees, pitch -15, roll 10.
     */
    [[nodiscard]] static inline Quat<float> initial()
    {
        return Quat<float>::from_euler<Y, X, Z>(math::radians(30.F), math::radians(-15.F),
                                                math::radians(10.F));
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
                 const Camera& camera,
                 const Vec3<float>& from,
                 const Vec3<float>& to,
                 const ImU32 color,
                 const float thickness = 1.5F)
{
    const auto start = camera.to_screen(from);
    const auto end   = camera.to_screen(to);
    if (start && end)
        draw.AddLine(*start, *end, color, thickness);
}

/**
 * @brief A point of a ring.
 * @param[in] center The center of the ring
 * @param[in] axis The index of the axis it turns about
 * @param[in] angle The angle around it, in radians
 * @return The point.
 */
inline Vec3<float> on_ring(const Vec3<float>& center, const std::size_t axis, const float angle)
{
    // The other two axes span the ring's plane, in the order that turns
    // counterclockwise about this one
    return center
         + (AXES[(axis + 1) % 3] * std::cos(angle) + AXES[(axis + 2) % 3] * std::sin(angle))
               * RING_RADIUS;
}

/**
 * @brief Where a ray meets the plane of a ring.
 * @param[in] ray The ray
 * @param[in] center The center of the ring
 * @param[in] axis The index of the axis it turns about
 * @return The point, from the ring's center, or nothing if the ray misses the plane.
 */
inline std::optional<Vec3<float>> on_plane(const math::Ray<float>& ray,
                                           const Vec3<float>& center,
                                           const std::size_t axis)
{
    const auto t = math::intersect(ray, math::Plane<float>::through(center, AXES[axis]));
    if (!t)
        return std::nullopt;
    return ray.at(*t) - center;
}

/**
 * @brief The ring under the mouse.
 * @param[in] ray The ray through the mouse
 * @param[in] center The center of the rings
 * @return The axis of the nearest ring the ray passes close to, if any.
 */
inline std::optional<std::size_t> hovered_ring(const math::Ray<float>& ray,
                                               const Vec3<float>& center)
{
    std::optional<std::size_t> best;
    float closest = RING_RADIUS * 0.08F;
    for (std::size_t axis = 0; axis < 3; ++axis)
    {
        if (const auto hit = on_plane(ray, center, axis))
        {
            const float off = std::abs(math::length(*hit) - RING_RADIUS);
            if (off < closest)
            {
                closest = off;
                best    = axis;
            }
        }
    }
    return best;
}

/**
 * @brief Writes a labeled line of text in the panel.
 * @param[in] label The label
 * @param[in] value The value, formatted
 */
inline void row(const std::string_view label, const std::string& value)
{
    ImGui::TextUnformatted(std::format("{:<13}{}", label, value).c_str());
}

/**
 * @brief Draws the panel: the controls, and the parts decompose() finds.
 * @param[in,out] scene The scene the controls edit
 * @param[in] model The model matrix of the frame
 */
inline void panel(Scene& scene, const Mat4<float>& model)
{
    ImGui::SetNextWindowPos(ImVec2{12, 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2{380, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Transform");
    ImGui::TextWrapped("Drag a ring to turn the box about a world axis. Drag elsewhere to "
                       "orbit, scroll to zoom.");

    // The sliders show euler_angles() of the rotation, and set it with
    // from_euler(): turn the box with a ring and they follow
    ImGui::SeparatorText("Edit");
    Vec3 angles  = math::degrees(math::euler_angles<Y, X, Z>(scene.rotation));
    bool changed = ImGui::SliderFloat("yaw (y)", angles.data(), -180, 180, "%.1f deg");
    changed |= ImGui::SliderFloat("pitch (x)", angles.data() + 1, -90, 90, "%.1f deg");
    changed |= ImGui::SliderFloat("roll (z)", angles.data() + 2, -180, 180, "%.1f deg");
    if (changed)
    {
        const Vec3 turn = math::radians(angles);
        scene.rotation  = Quat<float>::from_euler<Y, X, Z>(turn.x(), turn.y(), turn.z());
    }
    ImGui::DragFloat3("scale", scene.scale.data(), 0.01F, 0.1F, 3, "%.2f");
    ImGui::DragFloat3("translation", scene.translation.data(), 0.02F, -4, 4, "%.2f");
    if (ImGui::Button("Reset"))
        scene = Scene{};

    // What an inspector reads back from the matrix alone
    ImGui::SeparatorText("decompose(model)");
    if (const auto parts = math::decompose(model))
    {
        const auto [axis, angle] = math::axis_angle(parts->rotation);
        row("translation", std::format("{:.2f}", parts->translation));
        row("scale", std::format("{:.2f}", parts->scale));
        row("rotation", std::format("{:.3f}", parts->rotation));
        row("euler YXZ",
            std::format("{:.1f}", math::degrees(math::euler_angles<Y, X, Z>(parts->rotation))));
        row("axis_angle", std::format("{:.1f} deg about {:.2f}", math::degrees(angle), axis));
    }
    else
        ImGui::TextUnformatted("singular: no parts");

    ImGui::SeparatorText("model matrix");
    for (std::size_t r = 0; r < 4; ++r)
        ImGui::TextUnformatted(std::format("{:7.3f} {:7.3f} {:7.3f} {:7.3f}", model(r, 0),
                                           model(r, 1), model(r, 2), model(r, 3))
                                   .c_str());
    ImGui::End();
}

/**
 * @brief Follows the mouse: grabs and turns a ring, or orbits the camera.
 * @param[in,out] scene The scene, whose drag it updates
 * @param[in,out] camera The camera, which it orbits and zooms
 * @return The ring under the mouse, to highlight.
 */
inline std::optional<std::size_t> handle_mouse(Scene& scene, Camera& camera)
{
    const ImGuiIO& io = ImGui::GetIO();
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        scene.ring     = std::nullopt;
        scene.orbiting = false;
    }
    if (io.WantCaptureMouse && !scene.ring && !scene.orbiting)
        return std::nullopt;

    const math::Ray<float> ray = camera.ray_at(io.MousePos);
    const auto hovered         = hovered_ring(ray, scene.translation);
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        if (hovered)
        {
            scene.ring    = hovered;
            scene.grabbed = *on_plane(ray, scene.translation, *hovered);
            scene.before  = scene.rotation;
            scene.turned  = 0;
        }
        else
            scene.orbiting = true;
    }

    if (scene.ring)
    {
        // The turn is the signed angle between where the drag started and
        // where the mouse is now, both on the ring's plane, about its axis.
        // Applied after the rotation it had, it turns about the world axis.
        if (const auto now = on_plane(ray, scene.translation, *scene.ring))
        {
            const Vec3<float>& axis = AXES[*scene.ring];
            scene.turned            = math::signed_angle(scene.grabbed, *now, axis);
            scene.rotation =
                math::normalize(Quat<float>::from_axis_angle(scene.turned, axis) * scene.before);
        }
    }
    else if (scene.orbiting)
    {
        camera.yaw -= io.MouseDelta.x * 0.01F;
        camera.pitch = std::clamp(camera.pitch + io.MouseDelta.y * 0.01F, -1.4F, 1.4F);
    }
    camera.distance = std::clamp(camera.distance * (1 - io.MouseWheel * 0.1F), 3.F, 30.F);
    return scene.ring ? scene.ring : hovered;
}

/**
 * @brief Draws the world: the ground, the box, its axes and the rings.
 * @param[in] scene The scene
 * @param[in] camera The camera
 * @param[in] highlighted The ring to draw brighter, if any
 */
inline void draw_world(const Scene& scene,
                       const Camera& camera,
                       const std::optional<std::size_t> highlighted)
{
    ImDrawList& draw = *ImGui::GetBackgroundDrawList();
    const auto placing =
        math::scale(scene.scale) | scene.rotation | math::translate(scene.translation);
    const Vec3 center = scene.translation;

    // The ground grid
    for (float at = -5; at <= 5; ++at)
    {
        const ImU32 color = at == 0 ? IM_COL32(120, 120, 130, 255) : IM_COL32(60, 62, 70, 255);
        line(draw, camera, Vec3{at, 0.F, -5.F}, Vec3{at, 0.F, 5.F}, color, 1);
        line(draw, camera, Vec3{-5.F, 0.F, at}, Vec3{5.F, 0.F, at}, color, 1);
    }

    // The box: the corners of the unit cube, placed; an edge joins two
    // corners that differ in one coordinate
    std::array<Vec3<float>, 8> corners;
    for (std::uint32_t index = 0; index < 8; ++index)
    {
        const Vec3 corner{(index & 1U) != 0 ? 0.5F : -0.5F, (index & 2U) != 0 ? 0.5F : -0.5F,
                          (index & 4U) != 0 ? 0.5F : -0.5F};
        corners[index] = math::point(corner) | placing;
    }
    for (std::uint32_t from = 0; from < 8; ++from)
        for (std::uint32_t to = from + 1; to < 8; ++to)
            if (std::has_single_bit(from ^ to))
                line(draw, camera, corners[from], corners[to], IM_COL32(230, 230, 235, 255), 2);

    // The box's own axes, turned and scaled with it
    for (std::size_t axis = 0; axis < 3; ++axis)
        line(draw, camera, center, center + (math::direction(AXES[axis]) | placing) * 0.8F,
             AXIS_COLORS[axis], 3);

    // The rings, one per world axis
    for (std::size_t axis = 0; axis < 3; ++axis)
    {
        const bool bright               = highlighted == axis;
        const ImU32 color               = bright ? IM_COL32(255, 220, 90, 255) : AXIS_COLORS[axis];
        constexpr std::int32_t SEGMENTS = 96;
        for (std::int32_t step = 0; step < SEGMENTS; ++step)
        {
            const float from = math::TWO_PI<float> * static_cast<float>(step) / SEGMENTS;
            const float to   = math::TWO_PI<float> * static_cast<float>(step + 1) / SEGMENTS;
            line(draw, camera, on_ring(center, axis, from), on_ring(center, axis, to), color,
                 bright ? 4.F : 2.F);
        }
    }

    // The single axis the whole rotation turns about, axis_angle()'s
    const auto [axis, angle] = math::axis_angle(scene.rotation);
    const ImU32 axisColor    = IM_COL32(240, 170, 60, 200);
    line(draw, camera, center - axis * 2.2F, center + axis * 2.2F, axisColor, 1.5F);
    if (const auto tip = camera.to_screen(center + axis * 2.3F))
        draw.AddText(*tip, axisColor,
                     std::format("axis_angle: {:.1f} deg", math::degrees(angle)).c_str());

    // The drag: from where it started to where the mouse is, and by how much
    if (scene.ring)
    {
        const Vec3<float>& ringAxis = AXES[*scene.ring];
        const Vec3 start            = center + math::normalize(scene.grabbed) * RING_RADIUS;
        const Vec3 now              = center
                                    + (math::direction(math::normalize(scene.grabbed))
                                       | math::rotate(scene.turned, ringAxis))
                                          * RING_RADIUS;
        line(draw, camera, center, start, IM_COL32(255, 255, 255, 160), 1.5F);
        line(draw, camera, center, now, IM_COL32(255, 220, 90, 255), 2);
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        draw.AddText(ImVec2{mouse.x + 16, mouse.y}, IM_COL32(255, 220, 90, 255),
                     std::format("{:+.1f} deg", math::degrees(scene.turned)).c_str());
    }
}
} // namespace

int main(const int argc, char** argv)
{
    Camera camera;
    Scene scene;
    return aest::examples::run_window("aest.math: gizmo",
                                      std::span<char* const>{argv, static_cast<std::size_t>(argc)},
                                      [&](const Vec2<float>& size)
    {
        camera.update(size);
        const auto highlighted = handle_mouse(scene, camera);
        const auto model =
            math::scale(scene.scale) | scene.rotation | math::translate(scene.translation);

        draw_world(scene, camera, highlighted);
        panel(scene, model.matrix());
    });
}
