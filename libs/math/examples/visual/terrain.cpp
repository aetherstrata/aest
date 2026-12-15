/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file terrain.cpp
 * @brief A terrain from layered Perlin noise, fractal Brownian motion: each
 *        octave finer and fainter than the one before, with trees scattered
 *        on the grass by a seeded generator.
 *
 * Add octaves and the coast grows detail at every scale; hover the map to
 * see what each octave adds there. Tick seamless and the periodic perlin()
 * makes the map wrap: shown 2 x 2, the copies meet without a seam, which
 * they do not without it.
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

/// The side of the map in pixels
constexpr std::uint32_t SIDE = 512;

/// The max number of octaves the panel offers
constexpr std::int32_t MAX_OCTAVES = 8;

// How the map is colored
enum class View : std::uint8_t
{
    Height,  ///< Grayscale: black at the lowest point of the map, white at the highest
    Terrain, ///< Color bands: Water, sand, grass, rock and snow, with sun shading from north-west
};

/// Panel controls about the noise
struct Noise
{
    std::int32_t octaves = 5;     ///< How many layers of noise to add up
    float frequency      = 4;     ///< The cells of the first octave across the map
    float lacunarity     = 2;     ///< How much finer each octave is than the one before
    float gain           = 0.5F;  ///< How much fainter each octave is than the one before
    std::uint32_t seed   = 2026;  ///< The seed of the octave shifts and the trees
    bool seamless        = false; ///< Whether the map wraps from the periodic perlin()

    /**
     * @brief Whether two settings give the same noise.
     * @param[in] other The other settings
     * @return Whether every field is equal.
     */
    [[nodiscard]] bool operator==(const Noise& other) const = default;
};

/// Panel controls about the colors
struct Look
{
    View view          = View::Terrain; ///< How the map is colored
    float seaLevel     = 0.45F; ///< The mean sea level, 0 to 1 from the lowest to the highest point
    std::int32_t trees = 600;   ///< How many trees to try to plant

    /**
     * @brief Whether two settings color the map alike.
     * @param[in] other The other settings
     * @return Whether every field is equal.
     */
    [[nodiscard]] bool operator==(const Look& other) const = default;
};

/// A grayscale image, one float per pixel
struct Image
{
    std::uint32_t width{0};    ///< The number of columns
    std::uint32_t height{0};   ///< The number of rows
    std::vector<float> data{}; ///< The pixels by row

    /**
     * @brief Reads a pixel
     * @param[in] x The column
     * @param[in] y The row
     * @return The value of the pixel
     */
    [[nodiscard]] inline float operator()(const std::size_t x, const std::size_t y) const
    {
        return data[x + (y * width)];
    }

    /**
     * @brief Accesses a pixel
     * @param[in] x The column
     * @param[in] y The row
     * @return The writable pixel
     */
    [[nodiscard]] inline float& operator()(const std::size_t x, const std::size_t y)
    {
        return data[x + (y * width)];
    }
};

/// The settings
struct State
{
    Noise noise;                                         ///< The noise settings
    Look look;                                           ///< The image style
    bool tiled = false;                                  ///< Whether to show the map 2 x 2
    std::optional<Noise> builtNoise;                     ///< The noise the heights come from
    std::optional<Look> builtLook;                       ///< The look the pixels come from
    std::array<math::Vec2<float>, MAX_OCTAVES> shifts{}; ///< Where each octave starts in the noise
    Image heights;                                       ///< The height of every pixel
    float lowest  = 0;                                   ///< The lowest height of the map
    float highest = 1;                                   ///< The highest height of the map
    std::vector<math::Vec2<float>> forest;               ///< The trees in the unit square, y down
    std::vector<std::uint32_t> pixels;                   ///< The map colors as RGBA8
    std::uint32_t texture = 0;                           ///< The OpenGL texture of the map
    std::optional<math::Vec2<float>> hovered; ///< The point under the mouse, in the unit square
};

/**
 * @brief The height of the terrain: octaves of Perlin noise, each finer by
 *        the lacunarity and fainter by the gain than the one before.
 * @param[in] uv The position on the map, 0 to 1 along each axis
 * @param[in] noise The octaves, their frequency and their falloff
 * @param[in] shifts Where each octave starts in the noise, so they do not
 *            all pass through 0 at the origin
 * @param[out] octaves Receives what each octave adds, divided by the sum of
 *             the amplitudes as the total is; may hold fewer than the octaves
 * @return The weighted mean of the octaves, about -1 to 1.
 */
inline float height(const math::Vec2<float>& uv,
                    const Noise& noise,
                    const std::array<math::Vec2<float>, MAX_OCTAVES>& shifts,
                    const std::span<float> octaves = {})
{
    float total     = 0;
    float weights   = 0;
    float amplitude = 1;
    float frequency = noise.frequency;

    for (std::size_t index = 0; index < static_cast<std::size_t>(noise.octaves); ++index)
    {
        const math::Vec2 position = uv * frequency + shifts[index];
        // A period of a whole number of cells across the map makes it wrap
        const float value =
            noise.seamless ? math::perlin(position, math::Vec2{frequency}) : math::perlin(position);
        if (index < octaves.size())
            octaves[index] = amplitude * value;
        total += amplitude * value;
        weights += amplitude;
        amplitude *= noise.gain;
        frequency *= noise.lacunarity;
    }

    for (float& added : octaves)
        added /= weights;

    return total / weights;
}

/**
 * @brief Where a height lies on the land, above the sea.
 * @param[in] level The height, 0 at the lowest point, 1 at the highest
 * @param[in] seaLevel The height of the sea, on the same scale
 * @return 0 at the shore to 1 at the highest point; negative in the sea.
 */
inline float elevation(const float level, const float seaLevel)
{
    return (level - seaLevel) / (1 - seaLevel);
}

/**
 * @brief The color of a height on the terrain view.
 * @param[in] level The height, 0 at the lowest point, 1 at the highest
 * @param[in] seaLevel The height of the sea, on the same scale
 * @return The color, red, green and blue, 0 to 1.
 */
inline math::Vec3<float> terrain_color(const float level, const float seaLevel)
{
    constexpr math::Vec3 deep{0.05F, 0.12F, 0.30F};
    constexpr math::Vec3 shallow{0.18F, 0.45F, 0.64F};
    constexpr math::Vec3 sand{0.82F, 0.76F, 0.52F};
    constexpr math::Vec3 grass{0.34F, 0.58F, 0.24F};
    constexpr math::Vec3 woods{0.18F, 0.40F, 0.17F};
    constexpr math::Vec3 rock{0.48F, 0.44F, 0.40F};
    constexpr math::Vec3 snow{0.95F, 0.96F, 0.98F};

    if (level < seaLevel)
        return math::lerp(deep, shallow, math::smoothstep(0.F, seaLevel, level));

    const float above = elevation(level, seaLevel);
    if (above < 0.04F)
        return sand;
    if (above < 0.55F)
        return math::lerp(grass, woods, math::smoothstep(0.04F, 0.55F, above));
    if (above < 0.8F)
        return math::lerp(woods, rock, math::smoothstep(0.55F, 0.62F, above));
    return math::lerp(rock, snow, math::smoothstep(0.8F, 0.86F, above));
}

/**
 * @brief The height of a pixel, scaled from the extremes of the map to 0 to 1.
 * @param[in] state The state, with the map
 * @param[in] x The column
 * @param[in] y The row
 * @return The scaled height.
 */
inline float level(const State& state, const std::size_t x, const std::size_t y)
{
    return (state.heights(x, y) - state.lowest) / (state.highest - state.lowest);
}

/**
 * @brief Compute the height of every pixel and store the extremes
 * @param[in,out] state The state, whose shifts and heights are replaced
 */
inline void fill_noise(State& state)
{
    // Perlin noise has no seed: a seed moves each octave somewhere else instead
    std::mt19937 generator(state.noise.seed);
    for (math::Vec2<float>& shift : state.shifts)
    {
        shift = math::linear_rand(math::Vec2{0.F}, math::Vec2{200.F}, generator);
    }

    state.heights.width  = SIDE;
    state.heights.height = SIDE;
    state.heights.data.resize(std::size_t{SIDE} * SIDE);
    for (const math::Vec2 pixel : math::lattice(SIDE, SIDE))
    {
        // The center of the pixel: a seamless map then wraps between two pixels
        const math::Vec2 uv = (math::Vec2<float>{pixel} + 0.5F) / static_cast<float>(SIDE);
        state.heights(pixel.x(), pixel.y()) = height(uv, state.noise, state.shifts);
    }
    const auto [lowest, highest] = std::ranges::minmax(state.heights.data);
    state.lowest                 = lowest;
    state.highest                = std::max(highest, lowest + 1e-6F);
}

/**
 * @brief Colors every pixel, gray by height or as terrain lit by the slope
 *        of the surface, then plants the trees.
 * @param[in,out] state The state, whose pixels and trees it replaces
 */
inline void fill_colors(State& state)
{
    const float seaLevel = state.look.seaLevel;
    const bool seamless  = state.noise.seamless;
    state.pixels.resize(state.heights.data.size());

    // The neighbors of a pixel, across the edge of a seamless map
    const auto next = [&](const std::size_t at)
    {
        return at + 1 < SIDE ? at + 1 : (seamless ? 0 : at);
    };
    const auto previous = [&](const std::size_t at)
    {
        return at > 0 ? at - 1 : (seamless ? SIDE - 1 : at);
    };

    // The light comes from the north-west, high in the sky; the relief is
    // drawn far taller than the map is wide, or the slopes would not show
    const math::Vec3 light = math::normalize(math::Vec3{-1.F, 1.F, 1.5F});
    constexpr float RELIEF = 40;
    for (const auto [x, y] : math::lattice(SIDE, SIDE))
    {
        const float here = level(state, x, y);
        if (state.look.view == View::Height)
        {
            state.pixels[x + (y * SIDE)] = math::pack_unorm4x8(here, here, here, 1.F);
            continue;
        }

        // The normal of the surface, from the slope between the neighbors;
        // y grows down the image, so the north is the row above
        const float east  = level(state, next(x), y) - level(state, previous(x), y);
        const float north = level(state, x, previous(y)) - level(state, x, next(y));
        const math::Vec3 normal =
            here < seaLevel ? math::Vec3{0.F, 0.F, 1.F}
                            : math::normalize(math::Vec3{-east * RELIEF, -north * RELIEF, 1.F});
        const float shade = 0.35F + 0.65F * std::max(0.F, math::dot(normal, light));
        state.pixels[x + (y * SIDE)] =
            math::pack_unorm4x8(math::Vec4{terrain_color(here, seaLevel) * shade, 1.F});
    }

    // Trees go on the lower grass only. One seed gives the same forest with
    // every compiler: the random functions use their own arithmetic
    std::mt19937 generator(state.noise.seed + 1);
    state.forest.clear();
    for (std::int32_t attempt = 0; attempt < state.look.trees; ++attempt)
    {
        const math::Vec2 uv    = math::linear_rand(math::Vec2{0.F}, math::Vec2{1.F}, generator);
        const math::Vec2 pixel = math::min(math::Vec2<std::uint32_t>{uv * static_cast<float>(SIDE)},
                                           math::Vec2{SIDE - 1});
        const float above      = elevation(level(state, pixel.x(), pixel.y()), seaLevel);
        if (above >= 0.04F && above < 0.4F)
            state.forest.push_back(uv);
    }
}

/**
 * @brief Brings the map up to date with the panel: computes the noise
 *        again if it changed, colors the map again if anything did, and
 *        uploads the colors to the texture.
 * @param[in,out] state The state
 */
inline void update(State& state)
{
    const bool noiseChanged = state.builtNoise != state.noise;
    if (noiseChanged)
    {
        fill_noise(state);
        state.builtNoise = state.noise;
    }
    if (!noiseChanged && state.builtLook == state.look)
        return;
    fill_colors(state);
    state.builtLook = state.look;

    if (state.texture == 0)
        glGenTextures(1, &state.texture);
    glBindTexture(GL_TEXTURE_2D, state.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(SIDE), static_cast<GLsizei>(SIDE),
                 0, GL_RGBA, GL_UNSIGNED_BYTE, state.pixels.data());
}

/**
 * @brief Draws the panel.
 * @param[in,out] state The state, whose settings it edits
 */
inline void panel(State& state)
{
    Noise& noise = state.noise;
    Look& look   = state.look;
    ImGui::SetNextWindowPos(ImVec2{12, 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2{360, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Perlin noise");
    ImGui::TextWrapped("Octaves of Perlin noise, each finer and fainter than the one before. "
                       "Hover the map to see what each one adds there.");

    ImGui::SeparatorText("Noise");
    ImGui::SliderInt("octaves", &noise.octaves, 1, MAX_OCTAVES);
    ImGui::SliderFloat("frequency", &noise.frequency, 1, 16, "%.1f cells");
    ImGui::SliderFloat("lacunarity", &noise.lacunarity, 1.5F, 3, "x %.2f finer");
    ImGui::SliderFloat("gain", &noise.gain, 0.2F, 0.8F, "x %.2f fainter");
    ImGui::Checkbox("seamless", &noise.seamless);
    if (noise.seamless)
    {
        // The period of an octave is its cells across the map: whole numbers only
        noise.frequency  = std::round(noise.frequency);
        noise.lacunarity = std::max(2.F, std::round(noise.lacunarity));
        ImGui::TextWrapped("Each octave repeats every %.0f cells or a multiple: the frequency "
                           "and lacunarity snap to whole numbers.",
                           noise.frequency);
    }
    if (ImGui::Button("new seed"))
        ++noise.seed;

    ImGui::SeparatorText("View");
    std::int32_t view = look.view == View::Height ? 0 : 1;
    ImGui::RadioButton("height", &view, 0);
    ImGui::SameLine();
    ImGui::RadioButton("terrain", &view, 1);
    look.view = view == 0 ? View::Height : View::Terrain;
    ImGui::Checkbox("show 2 x 2", &state.tiled);
    ImGui::SliderFloat("sea level", &look.seaLevel, 0.05F, 0.95F, "%.2f");
    ImGui::SliderInt("trees", &look.trees, 0, 4000);

    ImGui::SeparatorText("The map");
    ImGui::TextUnformatted(
        std::format("heights {:+.3f} to {:+.3f}", state.lowest, state.highest).c_str());
    ImGui::TextWrapped("Perlin noise seldom nears -1 or 1, and the mean of octaves even less: "
                       "the views stretch the extremes of the map to the full range.");
    ImGui::TextUnformatted(std::format("{} trees planted", state.forest.size()).c_str());

    // The profile of the row under the mouse, or of the middle one
    const std::size_t row =
        state.hovered
            ? std::min(static_cast<std::size_t>(state.hovered->y() * SIDE), std::size_t{SIDE - 1})
            : std::size_t{SIDE / 2};
    ImGui::TextUnformatted(std::format("profile of row {}", row).c_str());
    ImGui::PlotLines("##profile", &state.heights.data[row * SIDE], static_cast<std::int32_t>(SIDE),
                     0, nullptr, state.lowest, state.highest, ImVec2{-1, 90});

    if (ImGui::Button("Reset"))
    {
        state.noise = Noise{};
        state.look  = Look{};
        state.tiled = false;
    }
    ImGui::End();
}

/**
 * @brief Draws the map and the trees, and follows the mouse over them.
 * @param[in,out] state The state, whose hovered point it updates
 * @param[in] size The size of the window, in points
 */
inline void canvas(State& state, const math::Vec2<float>& size)
{
    constexpr float LEFT = 384;
    ImGui::SetNextWindowPos(ImVec2{LEFT, 12}, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2{size.x() - LEFT - 12, size.y() - 24}, ImGuiCond_Always);
    ImGui::Begin("Map", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse
                     | ImGuiWindowFlags_NoScrollbar);
    const ImVec2 room  = ImGui::GetContentRegionAvail();
    const float side   = std::max(64.F, std::min(room.x, room.y));
    const ImVec2 start = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("map", ImVec2{side, side});

    const float tiles = state.tiled ? 2.F : 1.F;
    ImDrawList& draw  = *ImGui::GetWindowDrawList();

    // Every copy of the map with its trees, a dot with a shadow. Each copy is
    // its own image: the ImGui backend samples with a sampler of its own that
    // clamps, so coordinates past 1 would not repeat the texture
    const float cell = side / tiles;
    for (const math::Vec2 tile :
         math::lattice(static_cast<std::int32_t>(tiles), static_cast<std::int32_t>(tiles)))
    {
        const math::Vec2 corner = math::Vec2<float>{tile} * cell;
        draw.AddImage(ImTextureRef{ImTextureID{state.texture}},
                      ImVec2{start.x + corner.x(), start.y + corner.y()},
                      ImVec2{start.x + corner.x() + cell, start.y + corner.y() + cell});
        for (const math::Vec2<float>& tree : state.forest)
        {
            const math::Vec2 at = (math::Vec2<float>{tile} + tree) * cell;
            const ImVec2 center{start.x + at.x(), start.y + at.y()};
            const float radius = std::max(1.F, cell / 220);
            draw.AddCircleFilled(ImVec2{center.x + radius * 0.6F, center.y + radius * 0.6F}, radius,
                                 IM_COL32(10, 25, 10, 150));
            draw.AddCircleFilled(center, radius, IM_COL32(28, 72, 30, 255));
        }
    }

    if (!ImGui::IsItemHovered())
    {
        state.hovered.reset();
        ImGui::End();
        return;
    }

    // The point under the mouse, folded into one copy of the map
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const math::Vec2 uv =
        math::fract(math::Vec2{(mouse.x - start.x) / cell, (mouse.y - start.y) / cell});
    state.hovered = uv;

    // The row of the profile, across every copy
    const float rowY = start.y + (std::floor(mouse.y - start.y) + 0.5F);
    draw.AddLine(ImVec2{start.x, rowY}, ImVec2{start.x + side, rowY}, IM_COL32(255, 220, 90, 120),
                 1);

    std::array<float, MAX_OCTAVES> octaves{};
    const float total = height(uv, state.noise, state.shifts, octaves);
    ImGui::BeginTooltip();
    ImGui::TextUnformatted(
        std::format("({:.3f}, {:.3f})  height {:+.3f}", uv.x(), uv.y(), total).c_str());
    ImGui::TextUnformatted("what each octave adds:");
    ImGui::PlotHistogram("##octaves", octaves.data(), state.noise.octaves, 0, nullptr, -0.5F, 0.5F,
                         ImVec2{220, 70});
    for (std::int32_t octave = 0; octave < state.noise.octaves; ++octave)
        ImGui::TextUnformatted(
            std::format("  {}  {:+.3f}", octave + 1, octaves[static_cast<std::size_t>(octave)])
                .c_str());
    ImGui::EndTooltip();
    ImGui::End();
}
} // namespace

int main(const int argc, char** argv)
{
    // The texture goes with the OpenGL context when the window closes
    State state;
    return aest::examples::run_window("aest.math: Perlin noise",
                                      std::span<char* const>{argv, static_cast<std::size_t>(argc)},
                                      [&](const math::Vec2<float>& size)
    {
        panel(state);
        update(state);
        canvas(state, size);
    });
}
