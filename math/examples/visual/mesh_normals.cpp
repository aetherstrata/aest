/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file mesh_normals.cpp
 * @brief Smooth vertex normals of a pyramid, weighted by area or by angle,
 *        and carried through a non-uniform scale as normals or, wrongly, as
 *        directions.
 *
 * Split the base along its other diagonal: the area-weighted normals of the
 * corners swap, the angle-weighted ones stay. Stretch the pyramid: the
 * normals turned as directions lean off the faces, those turned as normals
 * stay perpendicular.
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
using aest::examples::line;
using aest::examples::OrbitCamera;
using math::Vec2;
using math::Vec3;

/** @brief The corners of a triangle, as indices into the positions. */
using Corners = std::array<std::size_t, 3>;

/** @brief A square pyramid: the four corners of its base, then the apex. */
constexpr std::array POSITIONS{Vec3{-1.F, 0.F, -1.F}, Vec3{1.F, 0.F, -1.F}, Vec3{1.F, 0.F, 1.F},
                               Vec3{-1.F, 0.F, 1.F}, Vec3{0.F, 2.F, 0.F}};

/** @brief The sides, counterclockwise seen from outside so their normals face out. */
constexpr std::array<Corners, 4> SIDES{{{0, 3, 4}, {3, 2, 4}, {2, 1, 4}, {1, 0, 4}}};

/** @brief The base, split along the diagonal from corner 0 to 2, facing down. */
constexpr std::array<Corners, 2> BASE_02{{{0, 1, 2}, {0, 2, 3}}};

/** @brief The base, split along the diagonal from corner 1 to 3, facing down. */
constexpr std::array<Corners, 2> BASE_13{{{0, 1, 3}, {1, 2, 3}}};

/** @brief How the faces around a vertex add up to its normal. */
enum class Weighting : std::uint8_t
{
    Area,  ///< By area: the cross product of two edges, unnormalized.
    Angle, ///< By the angle each face spans at the vertex.
};

/** @brief What the panel controls. */
struct Settings
{
    Weighting weighting = Weighting::Area;      ///< How the vertex normals are weighted.
    bool otherDiagonal  = false;                ///< Whether the base splits from corner 1 to 3.
    Vec3<float> stretch = Vec3{2.5F, 1.F, 1.F}; ///< The scale applied to the pyramid.
    bool faceNormals    = true;                 ///< Whether to draw the normals of the faces.
    bool asDirections   = true;                 ///< Whether to also draw them turned as directions.
    bool orbiting       = false;                ///< Whether a drag is orbiting the camera.
};

/**
 * @brief The triangles of the pyramid.
 * @param[in] otherDiagonal Whether the base splits from corner 1 to 3
 * @return The six triangles: the four sides, then the base.
 */
inline std::array<Corners, 6> triangles(const bool otherDiagonal)
{
    const std::array<Corners, 2>& base = otherDiagonal ? BASE_13 : BASE_02;
    return {SIDES[0], SIDES[1], SIDES[2], SIDES[3], base[0], base[1]};
}

/**
 * @brief The smooth normal of each vertex, in the pyramid's own space.
 * @param[in] faces The triangles
 * @param[in] weighting How the faces around a vertex add up
 * @return The unit normals, one per position.
 */
inline std::array<Vec3<float>, POSITIONS.size()> vertex_normals(const std::array<Corners, 6>& faces,
                                                                const Weighting weighting)
{
    std::array<Vec3<float>, POSITIONS.size()> sums{};
    for (const Corners& corners : faces)
    {
        const math::Triangle<float> face{POSITIONS[corners[0]], POSITIONS[corners[1]],
                                         POSITIONS[corners[2]]};
        // The cross product is twice the area long
        const Vec3 twiceArea = math::cross(face.b - face.a, face.c - face.a);
        const Vec3 unit      = math::triangle_normal(face);
        for (std::size_t corner = 0; corner < 3; ++corner)
        {
            const Vec3 at   = POSITIONS[corners[corner]];
            const Vec3 next = POSITIONS[corners[(corner + 1) % 3]];
            const Vec3 prev = POSITIONS[corners[(corner + 2) % 3]];
            sums[corners[corner]] +=
                weighting == Weighting::Area ? twiceArea : unit * math::angle(next - at, prev - at);
        }
    }
    for (Vec3<float>& sum : sums)
        sum = math::normalize(sum);
    return sums;
}

/**
 * @brief Draws the panel.
 * @param[in,out] settings The settings it edits
 * @param[in] normals The vertex normals of the frame, in the pyramid's space
 * @param[in] worstAsNormal The largest angle in degrees between a face normal
 *            turned as a normal and the normal of the stretched face
 * @param[in] worstAsDirection The same, turned as a direction
 */
inline void panel(Settings& settings,
                  const std::array<Vec3<float>, POSITIONS.size()>& normals,
                  const float worstAsNormal,
                  const float worstAsDirection)
{
    ImGui::SetNextWindowPos(ImVec2{12, 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2{400, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Mesh normals");
    ImGui::TextWrapped("Drag to orbit, scroll to zoom. Cyan: vertex normals, yellow: face "
                       "normals, red: the same turned as directions.");

    ImGui::SeparatorText("Vertex normals");
    std::int32_t weighting = settings.weighting == Weighting::Area ? 0 : 1;
    ImGui::RadioButton("by area", &weighting, 0);
    ImGui::SameLine();
    ImGui::RadioButton("by angle", &weighting, 1);
    settings.weighting = weighting == 0 ? Weighting::Area : Weighting::Angle;
    ImGui::Checkbox("split the base from corner 1 to 3", &settings.otherDiagonal);
    for (std::size_t vertex = 0; vertex < normals.size(); ++vertex)
    {
        ImGui::TextUnformatted(
            std::format("{} {:6.3f}", vertex == 4 ? "apex    " : std::format("corner {}", vertex),
                        normals[vertex])
                .c_str());
    }
    ImGui::TextWrapped(settings.weighting == Weighting::Area
                           ? "By area, a corner on the diagonal counts both halves of the base "
                             "and tilts down; the other diagonal swaps which ones do."
                           : "By angle, the two halves of the base add up to the square's "
                             "right angle at every corner, however it is split.");

    ImGui::SeparatorText("Non-uniform scale");
    ImGui::DragFloat3("stretch", settings.stretch.data(), 0.01F, 0.2F, 4, "%.2f");
    ImGui::Checkbox("face normals", &settings.faceNormals);
    ImGui::Checkbox("also turned as directions", &settings.asDirections);
    ImGui::TextUnformatted("Worst angle off the stretched faces:");
    ImGui::TextUnformatted(std::format("  as normals    {:6.2f} deg", worstAsNormal).c_str());
    ImGui::TextUnformatted(std::format("  as directions {:6.2f} deg", worstAsDirection).c_str());
    if (ImGui::Button("Reset"))
        settings = Settings{};
    ImGui::End();
}
} // namespace

int main(const int argc, char** argv)
{
    OrbitCamera camera;
    camera.distance = 10;
    Settings settings;
    return aest::examples::run_window("aest.math: mesh normals",
                                      std::span<char* const>{argv, static_cast<std::size_t>(argc)},
                                      [&](const Vec2<float>& size)
    {
        // Orbit with a drag that starts outside the panel
        const ImGuiIO& io = ImGui::GetIO();
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
            settings.orbiting = false;
        else if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.WantCaptureMouse)
            settings.orbiting = true;
        if (settings.orbiting)
            camera.orbit(io.MouseDelta);
        if (!io.WantCaptureMouse)
            camera.zoom(io.MouseWheel);
        camera.update(size);

        const std::array<Corners, 6> faces = triangles(settings.otherDiagonal);
        const auto normals                 = vertex_normals(faces, settings.weighting);
        const auto stretch                 = math::scale(settings.stretch);
        std::array<Vec3<float>, POSITIONS.size()> placed;
        for (std::size_t vertex = 0; vertex < POSITIONS.size(); ++vertex)
            placed[vertex] = math::point(POSITIONS[vertex]) | stretch;

        ImDrawList& draw = *ImGui::GetBackgroundDrawList();
        aest::examples::ground(draw, camera);

        // The edges, and the base's diagonal fainter
        for (const Corners& corners : faces)
        {
            for (std::size_t corner = 0; corner < 3; ++corner)
            {
                const std::size_t from = corners[corner];
                const std::size_t to   = corners[(corner + 1) % 3];
                const bool diagonal    = from < 4 && to < 4 && (from + to) % 2 == 0;
                line(draw, camera, placed[from], placed[to],
                     diagonal ? IM_COL32(150, 150, 160, 150) : IM_COL32(230, 230, 235, 255),
                     diagonal ? 1.F : 2.F);
            }
        }

        // The vertex normals, turned as normals: by the inverse transpose
        constexpr ImU32 CYAN = IM_COL32(80, 220, 230, 255);
        constexpr ImU32 RED  = IM_COL32(235, 90, 80, 255);
        for (std::size_t vertex = 0; vertex < POSITIONS.size(); ++vertex)
        {
            // The wrong one first, so the right one shows where they agree
            if (settings.asDirections)
            {
                const Vec3 leaned = math::normalize(math::direction(normals[vertex]) | stretch);
                arrow(draw, camera, placed[vertex], placed[vertex] + leaned * 0.8F, RED, 1.5F);
            }
            const Vec3 kept = math::normalize(math::normal(normals[vertex]) | stretch);
            arrow(draw, camera, placed[vertex], placed[vertex] + kept * 0.8F, CYAN);
        }

        // The face normals, against the normal of each stretched face
        float worstAsNormal    = 0;
        float worstAsDirection = 0;
        for (const Corners& corners : faces)
        {
            const math::Triangle<float> face{POSITIONS[corners[0]], POSITIONS[corners[1]],
                                             POSITIONS[corners[2]]};
            // The normal of the face, and the truth: that of the stretched face,
            // its corners moved as points
            const Vec3 normal = math::triangle_normal(face);
            const Vec3 truth  = math::triangle_normal(face | stretch);
            const Vec3 kept   = math::normalize(math::normal(normal) | stretch);
            const Vec3 leaned = math::normalize(math::direction(normal) | stretch);
            worstAsNormal     = std::max(worstAsNormal, math::degrees(math::angle(kept, truth)));
            worstAsDirection =
                std::max(worstAsDirection, math::degrees(math::angle(leaned, truth)));

            if (!settings.faceNormals)
                continue;
            const Vec3 center =
                (placed[corners[0]] + placed[corners[1]] + placed[corners[2]]) / 3.F;
            if (settings.asDirections)
                arrow(draw, camera, center, center + leaned * 0.6F, RED, 1.5F);
            arrow(draw, camera, center, center + kept * 0.6F, IM_COL32(240, 210, 80, 255));
        }

        // The corners' numbers, to match the panel
        for (std::size_t vertex = 0; vertex < 4; ++vertex)
            if (const auto at = camera.to_screen(placed[vertex]))
                draw.AddText(ImVec2{at->x + 6, at->y + 4}, IM_COL32(200, 200, 210, 255),
                             std::format("{}", vertex).c_str());

        panel(settings, normals, worstAsNormal, worstAsDirection);
    });
}
