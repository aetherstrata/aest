/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file morton.cpp
 * @brief The Z-order curve that Morton codes trace, and what sorting by them
 *        does to memory: drag a box over the points and see how few
 *        contiguous runs of the sorted array hold them.
 *
 * The strip under the square is the array itself, first element at the
 * left: the points inside the box light up where they are stored.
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
using math::Vec2;

/** @brief A point with its Morton code, the key it sorts by. */
struct Keyed
{
    Vec2<float> point;    ///< The point, in the unit square, y down.
    std::uint32_t code{}; ///< The Morton code of its 16-bit cell.
};

/** @brief A box in the unit square. */
struct Box
{
    Vec2<float> min; ///< Its corner nearest the origin.
    Vec2<float> max; ///< Its opposite corner.

    /**
     * @brief Whether a point is inside.
     * @param[in] point The point
     * @return Whether it is within the box, edges included.
     */
    [[nodiscard]] inline bool contains(const Vec2<float>& point) const
    {
        return math::all(math::greater_than_equal(point, min))
            && math::all(math::less_than_equal(point, max));
    }
};

/** @brief What the panel controls, the points, and the box being dragged. */
struct State
{
    std::int32_t count = 2048;    ///< How many points.
    std::uint32_t seed = 2026;    ///< The seed they are drawn from.
    std::int32_t level = 3;       ///< The bits per axis of the curve drawn.
    bool sorted        = true;    ///< Whether memory holds them sorted by code.
    bool curve         = true;    ///< Whether to draw the curve.
    bool path          = true;    ///< Whether to join the points in memory order.
    std::vector<Keyed> generated; ///< The points, in the order they were drawn.
    std::vector<Keyed> byCode;    ///< The same, sorted by Morton code.
    std::optional<Box> box;       ///< The box of the query, if any.
    Vec2<float> anchor;           ///< Where the box's drag started.
};

/**
 * @brief Draws the points again.
 * @param[in,out] state The state, whose points it replaces
 */
inline void generate(State& state)
{
    std::mt19937 generator(state.seed);
    state.generated.clear();
    for (std::int32_t index = 0; index < state.count; ++index)
    {
        const Vec2 point = math::linear_rand(Vec2{0.F}, Vec2{1.F}, generator);

        // Quantize to 16 bits a coordinate, then interleave: x in the even bits, y in the odd
        state.generated.push_back(
            {point, math::bitfield_interleave(math::pack_unorm<std::uint16_t>(point))});
    }
    state.byCode = state.generated;
    std::ranges::sort(state.byCode, {}, &Keyed::code);
}

/**
 * @brief The color of a position along a sequence: from red through the
 *        rainbow to violet.
 * @param[in] fraction The position, 0 to 1
 * @param[in] alpha The opacity, 0 to 1
 * @return The color.
 */
inline ImU32 along(const float fraction, const float alpha = 1)
{
    return ImColor::HSV(fraction * 0.8F, 0.65F, 0.95F, alpha);
}

/**
 * @brief How the points inside a box lie in memory.
 * @param[in] points The points, in memory order
 * @param[in] box The box
 * @return How many points are inside, and in how many contiguous runs.
 */
inline Vec2<std::size_t> runs(const std::vector<Keyed>& points, const Box& box)
{
    std::size_t inside = 0;
    std::size_t count  = 0;
    bool previous      = false;
    for (const Keyed& keyed : points)
    {
        const bool in = box.contains(keyed.point);
        inside += in ? 1 : 0;
        count += in && !previous ? 1 : 0;
        previous = in;
    }
    return {inside, count};
}

/**
 * @brief The mean distance between points stored next to each other.
 * @param[in] points The points, in memory order
 * @return The mean distance from each point to the next.
 */
inline float mean_step(const std::vector<Keyed>& points)
{
    float sum = 0;
    for (const auto& [first, second] : points | std::views::adjacent<2>)
        sum += math::distance(first.point, second.point);
    return sum / static_cast<float>(points.size() - 1);
}

/**
 * @brief Draws the panel.
 * @param[in,out] state The state it edits
 */
inline void panel(State& state)
{
    ImGui::SetNextWindowPos(ImVec2{12, 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2{360, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Morton codes");
    ImGui::TextWrapped("Drag a box over the square: the strip below it lights up where the "
                       "points inside are stored.");

    ImGui::SeparatorText("Curve");
    ImGui::Checkbox("draw the curve", &state.curve);
    ImGui::SliderInt("bits per axis", &state.level, 1, 6);

    ImGui::SeparatorText("Points");
    bool changed =
        ImGui::SliderInt("count", &state.count, 16, 8192, "%d", ImGuiSliderFlags_Logarithmic);
    if (ImGui::Button("new points"))
    {
        ++state.seed;
        changed = true;
    }
    if (changed)
        generate(state);
    std::int32_t order = state.sorted ? 0 : 1;
    ImGui::RadioButton("sorted by code", &order, 0);
    ImGui::SameLine();
    ImGui::RadioButton("as drawn", &order, 1);
    state.sorted = order == 0;
    ImGui::Checkbox("join them in memory order", &state.path);

    ImGui::SeparatorText("Locality");
    ImGui::TextUnformatted(std::format("mean step to the next point stored:").c_str());
    ImGui::TextUnformatted(std::format("  sorted   {:.4f}", mean_step(state.byCode)).c_str());
    ImGui::TextUnformatted(std::format("  as drawn {:.4f}", mean_step(state.generated)).c_str());
    if (state.box)
    {
        const Vec2 sorted = runs(state.byCode, *state.box);
        const Vec2 drawn  = runs(state.generated, *state.box);
        ImGui::TextUnformatted(std::format("{} points in the box, stored in", sorted.x()).c_str());
        ImGui::TextUnformatted(std::format("  sorted   {:5} runs", sorted.y()).c_str());
        ImGui::TextUnformatted(std::format("  as drawn {:5} runs", drawn.y()).c_str());
        if (ImGui::Button("clear the box"))
            state.box.reset();
    }
    ImGui::End();
}

/**
 * @brief Draws the square, the curve, the points and the memory strip, and
 *        follows the mouse over them.
 * @param[in,out] state The state, whose box it updates
 * @param[in] size The size of the window, in points
 */
inline void canvas(State& state, const Vec2<float>& size)
{
    constexpr float LEFT  = 384;
    constexpr float STRIP = 28;
    ImGui::SetNextWindowPos(ImVec2{LEFT, 12}, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2{size.x() - LEFT - 12, size.y() - 24}, ImGuiCond_Always);
    ImGui::Begin("Z-order", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse
                     | ImGuiWindowFlags_NoScrollbar);
    const ImVec2 room = ImGui::GetContentRegionAvail();
    // The square, then a gap and the strip, each item spaced as ImGui spaces them
    const float spacing = ImGui::GetStyle().ItemSpacing.y;
    const float side    = std::max(64.F, std::min(room.x, room.y - STRIP - 4 - 2 * spacing));
    const ImVec2 start  = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("square", ImVec2{side, side});
    const bool hovered = ImGui::IsItemHovered();
    const bool active  = ImGui::IsItemActive();

    // From the unit square, y down, to the window and back
    const auto toScreen = [&](const Vec2<float>& unit)
    {
        return ImVec2{start.x + unit.x() * side, start.y + unit.y() * side};
    };
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const Vec2 atMouse = math::clamp(Vec2{(mouse.x - start.x) / side, (mouse.y - start.y) / side},
                                     Vec2{0.F}, Vec2{1.F});

    // The box follows a drag
    if (ImGui::IsItemActivated())
        state.anchor = atMouse;
    if (active && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 2))
        state.box = Box{math::min(state.anchor, atMouse), math::max(state.anchor, atMouse)};

    ImDrawList& draw = *ImGui::GetWindowDrawList();
    draw.AddRectFilled(start, ImVec2{start.x + side, start.y + side}, IM_COL32(24, 26, 31, 255));

    // The curve: the cells of the grid in the order of their codes. Each
    // code splits back into its cell, x from the even bits, y from the odd.
    const auto cells = std::uint32_t{1} << static_cast<std::uint32_t>(state.level);
    if (state.curve)
    {
        const std::uint32_t total = cells * cells;
        for (std::uint32_t code = 0; code < total; ++code)
        {
            const Vec2 cell   = math::bitfield_deinterleave(static_cast<std::uint16_t>(code));
            const Vec2 center = (Vec2<float>{cell} + 0.5F) / static_cast<float>(cells);
            if (code + 1 < total)
            {
                const Vec2 next =
                    (Vec2<float>{math::bitfield_deinterleave(static_cast<std::uint16_t>(code + 1))}
                     + 0.5F)
                    / static_cast<float>(cells);
                draw.AddLine(toScreen(center), toScreen(next),
                             along(static_cast<float>(code) / static_cast<float>(total), 0.55F), 2);
            }
            if (state.level <= 3)
                draw.AddText(ImVec2{toScreen(center).x + 4, toScreen(center).y + 2},
                             IM_COL32(150, 150, 160, 255), std::format("{}", code).c_str());
        }
    }

    // The points, joined in the order memory holds them
    const std::vector<Keyed>& points = state.sorted ? state.byCode : state.generated;
    const auto count                 = static_cast<float>(points.size());
    if (state.path)
        for (std::size_t index = 0; index + 1 < points.size(); ++index)
            draw.AddLine(toScreen(points[index].point), toScreen(points[index + 1].point),
                         along(static_cast<float>(index) / count, 0.35F), 1);
    for (std::size_t index = 0; index < points.size(); ++index)
    {
        const bool inside = state.box && state.box->contains(points[index].point);
        draw.AddCircleFilled(toScreen(points[index].point), inside ? 2.5F : 1.6F,
                             inside ? IM_COL32(255, 255, 255, 255)
                                    : along(static_cast<float>(index) / count));
    }

    if (state.box)
        draw.AddRect(toScreen(state.box->min), toScreen(state.box->max),
                     IM_COL32(255, 255, 255, 220), 0.F, 0, 1.5F);

    // The cell under the mouse, and its code bit by bit
    if (hovered && !active)
    {
        const Vec2 cell =
            math::min(Vec2<std::uint32_t>{atMouse * static_cast<float>(cells)}, Vec2{cells - 1});
        const auto code = math::bitfield_interleave(Vec2<std::uint8_t>{
            static_cast<std::uint8_t>(cell.x()), static_cast<std::uint8_t>(cell.y())});
        const auto bits = static_cast<std::size_t>(state.level);
        draw.AddRect(toScreen(Vec2<float>{cell} / static_cast<float>(cells)),
                     toScreen((Vec2<float>{cell} + 1.F) / static_cast<float>(cells)),
                     IM_COL32(255, 220, 90, 255), 0.F, 0, 2.F);
        ImGui::SetTooltip(
            "%s",
            std::format("cell ({}, {})\nx    {:0{}b}\ny    {:0{}b}\ncode {:0{}b} = {}", cell.x(),
                        cell.y(), cell.x(), bits, cell.y(), bits, code, 2 * bits, code)
                .c_str());
    }

    // The strip: memory, first element at the left, the box's points lit
    ImGui::Dummy(ImVec2{0, 4});
    const ImVec2 strip = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2{side, STRIP});
    draw.AddRectFilled(strip, ImVec2{strip.x + side, strip.y + STRIP}, IM_COL32(40, 42, 50, 255));
    if (state.box)
    {
        // Each run of points inside becomes one lit stretch
        const float width = side / count;
        std::optional<std::size_t> runStart;
        for (std::size_t index = 0; index <= points.size(); ++index)
        {
            const bool in = index < points.size() && state.box->contains(points[index].point);
            if (in && !runStart)
                runStart = index;
            if (!in && runStart)
            {
                draw.AddRectFilled(ImVec2{strip.x + static_cast<float>(*runStart) * width, strip.y},
                                   ImVec2{strip.x
                                              + std::max(static_cast<float>(index) * width,
                                                         static_cast<float>(*runStart) * width + 1),
                                          strip.y + STRIP},
                                   IM_COL32(255, 255, 255, 230));
                runStart.reset();
            }
        }
    }
    ImGui::End();
}
} // namespace

int main(const int argc, char** argv)
{
    State state;
    generate(state);
    state.box = Box{Vec2{0.30F, 0.40F}, Vec2{0.55F, 0.62F}};
    return aest::examples::run_window("aest.math: Morton codes",
                                      std::span<char* const>{argv, static_cast<std::size_t>(argc)},
                                      [&](const Vec2<float>& size)
    {
        panel(state);
        canvas(state, size);
    });
}
