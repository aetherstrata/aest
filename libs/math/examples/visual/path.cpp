/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file path.cpp
 * @brief A camera flying a Catmull-Rom spline through waypoints, facing where
 *        it heads: drag the waypoints, ride along, and compare stepping t
 *        uniformly with moving at a constant speed.
 *
 * Stepping each segment's t at the same rate crosses short segments slowly
 * and long ones fast: the ticks, laid at equal times, bunch up. Measuring the
 * path's length and stepping by distance spaces them evenly.
 */

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

import std;
import aest.math;

#include "OrbitCamera.hpp"
#include "Window.hpp"

namespace
{
namespace math = aest::math;
using aest::examples::arrow;
using aest::examples::AXIS_COLORS;
using aest::examples::line;
using aest::examples::OrbitCamera;

/// The up direction of the world, which the flying camera keeps
constexpr math::Vec3 UP{0.F, 1.F, 0.F};

/// The samples per segment of the table that measures the path
constexpr std::size_t SAMPLES = 32;

/// The color of the path
constexpr ImU32 PATH_COLOR = IM_COL32(240, 210, 80, 255);

/// How the flying camera's progress maps to a place on the path
enum class Pacing : std::uint8_t
{
    Uniform,  ///< Each segment takes the same time, whatever its length
    Constant, ///< Equal distances take equal times
};

/// A place on the path: a segment and the position along it
struct Place
{
    std::size_t segment = 0; ///< The segment, from waypoint segment to segment + 1
    float t             = 0; ///< The position along it, 0 to 1
};

/// The waypoints, the flight and what the panel controls
struct Scene
{
    /// What the path passes through
    std::vector<math::Vec3<float>> waypoints{{-4.F, 1.F, -2.F},
                                             {0.F, 2.F, -4.F},
                                             {4.F, 1.5F, -2.F},
                                             {4.F, 3.F, 3.F},
                                             {-1.F, 1.F, 4.F}};
    Pacing pacing  = Pacing::Uniform;        ///< How progress maps to a place
    float progress = 0;                      ///< How far the flight is, 0 to 1
    float duration = 12;                     ///< The seconds the flight takes
    bool playing   = true;                   ///< Whether the flight advances
    bool riding    = false;                  ///< Whether the view is the camera's own
    bool ticks     = true;                   ///< Whether to draw the equal-time ticks
    math::Vec3<float> facing{1.F, 0.F, 0.F}; ///< The last heading, kept when undefined
    std::optional<std::size_t> dragged;      ///< The waypoint being dragged
    math::Vec3<float> grabOffset;            ///< From where it was grabbed to its center
    bool orbiting = false;                   ///< Whether a drag orbits the camera
};

/**
 * @brief The curve of a segment
 * @param[in] waypoints The waypoints, at least two
 * @param[in] segment The segment, from waypoint @p segment to the next
 * @return The Catmull-Rom curve, whose neighbors past the ends repeat the end.
 */
inline math::CatmullRom<math::Vec3<float>> segment_curve(
    const std::vector<math::Vec3<float>>& waypoints,
    const std::size_t segment)
{
    const std::size_t last = waypoints.size() - 1;
    return {waypoints[segment == 0 ? 0 : segment - 1], waypoints[segment], waypoints[segment + 1],
            waypoints[std::min(segment + 2, last)]};
}

/**
 * @brief The point at a place
 * @param[in] waypoints The waypoints, at least two
 * @param[in] place The place
 * @return The point.
 */
inline math::Vec3<float> point_at(const std::vector<math::Vec3<float>>& waypoints,
                                  const Place& place)
{
    return segment_curve(waypoints, place.segment)(place.t);
}

/**
 * @brief Measures the path: the length up to each sample
 * @param[in] waypoints The waypoints, at least two
 * @return SAMPLES lengths per segment and one more, the first 0 and the last the whole length.
 */
inline std::vector<float> arc_lengths(const std::vector<math::Vec3<float>>& waypoints)
{
    const std::size_t segments = waypoints.size() - 1;
    std::vector lengths{0.F};
    lengths.reserve(segments * SAMPLES + 1);
    math::Vec3<float> previous = waypoints.front();
    for (std::size_t segment = 0; segment < segments; ++segment)
    {
        const auto curve = segment_curve(waypoints, segment);
        for (std::size_t sample = 1; sample <= SAMPLES; ++sample)
        {
            const math::Vec3 next = curve(static_cast<float>(sample) / SAMPLES);
            lengths.push_back(lengths.back() + math::length(next - previous));
            previous = next;
        }
    }
    return lengths;
}

/**
 * @brief The place a progress of the flight reaches
 * @param[in] lengths The table of arc_lengths()
 * @param[in] pacing How progress maps to a place
 * @param[in] progress The progress, 0 to 1
 * @return The place.
 */
inline Place place_at(const std::vector<float>& lengths, const Pacing pacing, const float progress)
{
    const std::size_t segments = (lengths.size() - 1) / SAMPLES;
    const auto lastSample      = lengths.size() - 2;

    // Uniform: the progress splits evenly among the segments
    if (pacing == Pacing::Uniform)
    {
        const float along         = progress * static_cast<float>(segments);
        const std::size_t segment = std::min(static_cast<std::size_t>(along), segments - 1);
        return {segment, along - static_cast<float>(segment)};
    }

    // Constant: find the sample the distance falls in, then interpolate in it
    const float distance = progress * lengths.back();
    const auto after     = std::ranges::upper_bound(lengths, distance);
    const std::size_t sample =
        std::min(static_cast<std::size_t>(std::max(after - lengths.begin() - 1, std::ptrdiff_t{0})),
                 lastSample);
    const float span = lengths[sample + 1] - lengths[sample];
    const float fraction =
        span > 0 ? std::clamp((distance - lengths[sample]) / span, 0.F, 1.F) : 0.F;
    return {sample / SAMPLES,
            (static_cast<float>(sample % SAMPLES) + fraction) / static_cast<float>(SAMPLES)};
}

/**
 * @brief The direction the path heads in at a place
 * @param[in] waypoints The waypoints, at least two
 * @param[in] place The place
 * @param[in] fallback What to return where the path stands still
 * @return The unit tangent, by a central difference.
 */
inline math::Vec3<float> heading_at(const std::vector<math::Vec3<float>>& waypoints,
                                    const Place& place,
                                    const math::Vec3<float>& fallback)
{
    const auto curve        = segment_curve(waypoints, place.segment);
    const math::Vec3 change = curve(place.t + 0.001F) - curve(place.t - 0.001F);
    return math::length2(change) > 1e-12F ? math::normalize(change) : fallback;
}

/**
 * @brief Follows the mouse: drags a waypoint across its height, or orbits
 * @param[in,out] scene The scene, whose waypoints and drag it updates
 * @param[in,out] camera The camera, which it orbits and zooms
 * @return The waypoint under the mouse or being dragged, to highlight.
 */
inline std::optional<std::size_t> handle_mouse(Scene& scene, OrbitCamera& camera)
{
    const ImGuiIO& io = ImGui::GetIO();
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        scene.dragged  = std::nullopt;
        scene.orbiting = false;
    }
    if (io.WantCaptureMouse && !scene.dragged && !scene.orbiting)
        return std::nullopt;

    // The waypoint nearest the mouse on screen, within a few points of it
    std::optional<std::size_t> hovered;
    float closest = 12;
    for (std::size_t index = 0; index < scene.waypoints.size() && !scene.riding; ++index)
    {
        if (const auto at = camera.to_screen(scene.waypoints[index]))
        {
            const float off = std::hypotf(at->x - io.MousePos.x, at->y - io.MousePos.y);
            if (off < closest)
            {
                closest = off;
                hovered = index;
            }
        }
    }

    // A waypoint moves on the level plane through it, so it keeps its height
    const math::Ray<float> ray = camera.ray_at(io.MousePos);
    const auto on_level = [&](const math::Vec3<float>& through) -> std::optional<math::Vec3<float>>
    {
        const auto t = math::intersect(ray, math::Plane<float>::through(through, UP));
        if (!t)
            return std::nullopt;
        return ray.at(*t);
    };

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        const auto grabbed = hovered ? on_level(scene.waypoints[*hovered]) : std::nullopt;
        if (grabbed)
        {
            scene.dragged    = hovered;
            scene.grabOffset = scene.waypoints[*hovered] - *grabbed;
        }
        else
            scene.orbiting = true;
    }

    if (scene.dragged)
    {
        math::Vec3<float>& waypoint = scene.waypoints[*scene.dragged];
        if (const auto now = on_level(waypoint))
            waypoint = *now + scene.grabOffset;
    }
    else if (scene.orbiting && !scene.riding)
        camera.orbit(io.MouseDelta);
    if (!io.WantCaptureMouse)
        camera.zoom(io.MouseWheel);
    return scene.dragged ? scene.dragged : hovered;
}

/**
 * @brief Draws the flying camera: a frustum, turned to face where it heads
 * @param[in,out] draw The list to draw into
 * @param[in] camera The camera that views the scene
 * @param[in] position Where the flying camera is
 * @param[in] orientation How it is turned, from looking down -z with +y up
 */
inline void draw_flyer(ImDrawList& draw,
                       const OrbitCamera& camera,
                       const math::Vec3<float>& position,
                       const math::Quat<float>& orientation)
{
    // Its own space: the eye at the origin, looking down -z, the frame ahead
    const auto placing = orientation | math::translate(position);
    std::array corners{math::Vec3{-0.5F, -0.32F, -0.9F}, math::Vec3{0.5F, -0.32F, -0.9F},
                       math::Vec3{0.5F, 0.32F, -0.9F}, math::Vec3{-0.5F, 0.32F, -0.9F}};
    std::array<math::Vec3<float>, 4> frame;
    std::ranges::transform(corners, frame.begin(), [&](const math::Vec3<float>& corner)
    {
        return math::point(corner) | placing;
    });

    constexpr ImU32 WHITE = IM_COL32(235, 235, 240, 255);
    for (std::size_t corner = 0; corner < frame.size(); ++corner)
    {
        line(draw, camera, position, frame[corner], WHITE, 1.5F);
        line(draw, camera, frame[corner], frame[(corner + 1) % frame.size()], WHITE, 2);
    }

    // A notch on the top edge shows which way is up for it
    const math::Vec3 notch = math::point(math::Vec3{0.F, 0.5F, -0.9F}) | placing;
    line(draw, camera, frame[2], notch, WHITE, 2);
    line(draw, camera, frame[3], notch, WHITE, 2);

    // Its axes: right, up, and forward along the path
    const std::array axes{math::Vec3{0.4F, 0.F, 0.F}, math::Vec3{0.F, 0.4F, 0.F},
                          math::Vec3{0.F, 0.F, -1.4F}};
    for (std::size_t axis = 0; axis < axes.size(); ++axis)
        arrow(draw, camera, position, position + (math::direction(axes[axis]) | orientation),
              AXIS_COLORS[axis]);
}

/**
 * @brief Draws the world: the ground, the path, its waypoints and ticks
 * @param[in] scene The scene
 * @param[in] camera The camera that views it
 * @param[in] lengths The table of arc_lengths()
 * @param[in] highlighted The waypoint to draw brighter, if any
 */
inline void draw_world(const Scene& scene,
                       const OrbitCamera& camera,
                       const std::vector<float>& lengths,
                       const std::optional<std::size_t> highlighted)
{
    ImDrawList& draw = *ImGui::GetBackgroundDrawList();
    aest::examples::ground(draw, camera, 6);

    // The path, and its shadow on the ground for depth
    const std::size_t segments = scene.waypoints.size() - 1;
    for (std::size_t segment = 0; segment < segments; ++segment)
    {
        const auto curve    = segment_curve(scene.waypoints, segment);
        math::Vec3 previous = curve(0.F);
        for (std::size_t sample = 1; sample <= SAMPLES; ++sample)
        {
            const math::Vec3 next = curve(static_cast<float>(sample) / SAMPLES);
            line(draw, camera, previous * math::Vec3{1.F, 0.F, 1.F},
                 next * math::Vec3{1.F, 0.F, 1.F}, IM_COL32(90, 85, 60, 255), 1.5F);
            line(draw, camera, previous, next, PATH_COLOR, 2.5F);
            previous = next;
        }
    }

    // Ticks at equal steps of progress: where the flyer is at equal times
    if (scene.ticks)
    {
        constexpr std::int32_t TICKS = 48;
        for (std::int32_t tick = 0; tick <= TICKS; ++tick)
        {
            const float progress = static_cast<float>(tick) / TICKS;
            const math::Vec3 at =
                point_at(scene.waypoints, place_at(lengths, scene.pacing, progress));
            if (const auto dot = camera.to_screen(at))
                draw.AddCircleFilled(*dot, 3, IM_COL32(80, 220, 230, 255));
        }
    }

    // The waypoints, each with a drop line to the ground and its number
    for (std::size_t index = 0; index < scene.waypoints.size(); ++index)
    {
        const math::Vec3<float>& waypoint = scene.waypoints[index];
        const bool bright                 = highlighted == index;
        line(draw, camera, waypoint, waypoint * math::Vec3{1.F, 0.F, 1.F},
             IM_COL32(150, 150, 160, 150), 1);
        if (const auto at = camera.to_screen(waypoint))
        {
            draw.AddCircleFilled(*at, bright ? 9.F : 6.F,
                                 bright ? IM_COL32(255, 255, 255, 255)
                                        : IM_COL32(235, 120, 60, 255));
            draw.AddText(ImVec2{at->x + 10, at->y - 18}, IM_COL32(220, 220, 230, 255),
                         std::format("{}", index).c_str());
        }
    }
}

/**
 * @brief Draws the panel
 * @param[in,out] scene The scene the controls edit
 * @param[in] place Where the flyer is
 * @param[in] position The point there
 * @param[in] forward The direction the flyer faces
 * @param[in] speed How fast the flyer moved over the last frame, in units a second
 * @param[in] length The length of the whole path
 */
inline void panel(Scene& scene,
                  const Place& place,
                  const math::Vec3<float>& position,
                  const math::Vec3<float>& forward,
                  const float speed,
                  const float length)
{
    ImGui::SetNextWindowPos(ImVec2{12, 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2{390, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Camera path");
    ImGui::TextWrapped("Drag a waypoint to move it across its height. Drag elsewhere to "
                       "orbit, scroll to zoom. Cyan ticks: where the camera is at equal times.");

    ImGui::SeparatorText("Flight");
    if (ImGui::Button(scene.playing ? "Pause" : "Play", ImVec2{60, 0}))
        scene.playing = !scene.playing;
    ImGui::SameLine();
    ImGui::SliderFloat("progress", &scene.progress, 0, 1, "%.3f");
    ImGui::SliderFloat("duration", &scene.duration, 2, 40, "%.1f s");
    ImGui::Checkbox("ride along: view through the flying camera", &scene.riding);
    ImGui::Checkbox("equal-time ticks", &scene.ticks);

    ImGui::SeparatorText("Pacing");
    std::int32_t pacing = scene.pacing == Pacing::Uniform ? 0 : 1;
    ImGui::RadioButton("uniform t per segment", &pacing, 0);
    ImGui::SameLine();
    ImGui::RadioButton("constant speed", &pacing, 1);
    scene.pacing = pacing == 0 ? Pacing::Uniform : Pacing::Constant;
    ImGui::TextWrapped(scene.pacing == Pacing::Uniform
                           ? "Every segment takes the same time, so the camera rushes along "
                             "long segments and crawls along short ones."
                           : "The progress is a distance along the path, measured by sampling "
                             "it, so the speed stays the same.");
    ImGui::TextUnformatted(std::format("speed  {:5.2f} units/s", speed).c_str());
    ImGui::TextUnformatted(std::format("length {:5.2f} units", length).c_str());

    ImGui::SeparatorText("Where it is");
    ImGui::TextUnformatted(std::format("segment {}  t {:.2f}", place.segment, place.t).c_str());
    ImGui::TextUnformatted(std::format("at     {:5.2f}", position).c_str());
    ImGui::TextUnformatted(std::format("facing {:5.2f}", forward).c_str());

    ImGui::SeparatorText("Waypoints");
    for (std::size_t index = 0; index < scene.waypoints.size(); ++index)
    {
        ImGui::PushID(static_cast<int>(index)); // ImGui's C++ interface takes int
        ImGui::DragFloat3(std::format("{}", index).c_str(), scene.waypoints[index].data(), 0.02F,
                          -6, 6, "%.2f");
        ImGui::PopID();
    }
    if (ImGui::Button("Add"))
    {
        // Past the end, on along the way the path left it
        const math::Vec3<float>& last   = scene.waypoints.back();
        const math::Vec3<float>& before = scene.waypoints[scene.waypoints.size() - 2];
        scene.waypoints.push_back(last + math::normalize(last - before) * 2.F);
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(scene.waypoints.size() <= 2);
    if (ImGui::Button("Remove last"))
        scene.waypoints.pop_back();
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Reset"))
        scene = Scene{};
    ImGui::End();
}
} // namespace

int main(const int argc, char** argv)
{
    OrbitCamera camera;
    camera.distance = 14;
    camera.yaw      = 0.15F;
    Scene scene;
    return aest::examples::run_window("aest.math: camera path",
                                      std::span<char* const>{argv, static_cast<std::size_t>(argc)},
                                      [&](const math::Vec2<float>& size)
    {
        camera.update(size);
        const std::vector<float> lengths = arc_lengths(scene.waypoints);

        // Advance the flight, and measure how far one frame took it
        const float delta = ImGui::GetIO().DeltaTime;
        const math::Vec3 previously =
            point_at(scene.waypoints, place_at(lengths, scene.pacing, scene.progress));
        if (scene.playing)
            scene.progress = std::fmod(scene.progress + delta / scene.duration, 1.F);
        const Place place         = place_at(lengths, scene.pacing, scene.progress);
        const math::Vec3 position = point_at(scene.waypoints, place);
        const float speed =
            scene.playing && delta > 0 ? math::length(position - previously) / delta : 0;

        // Turn the camera's forward, -z, along the path, keeping the world's up
        scene.facing                        = heading_at(scene.waypoints, place, scene.facing);
        const math::Quat<float> orientation = math::Quat<float>::look_toward(scene.facing, UP);
        const math::Vec3 forward = math::direction(math::Vec3{0.F, 0.F, -1.F}) | orientation;

        // Riding along, the view is the flying camera's: the inverse of its placing
        if (scene.riding)
            camera.view = math::look_at(position, position + forward, UP);

        const auto highlighted = handle_mouse(scene, camera);
        draw_world(scene, camera, lengths, highlighted);
        if (!scene.riding)
            draw_flyer(*ImGui::GetBackgroundDrawList(), camera, position, orientation);
        panel(scene, place, position, forward, speed, lengths.back());
    });
}
