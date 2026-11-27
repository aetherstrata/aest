/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file vertex_packing.cpp
 * @brief Compresses mesh vertices for the GPU, half floats, 10-bit normals
 *        and 8-bit colors, and measures what the round trip loses.
 */

import std;
import aest.math;

namespace
{
namespace math = aest::math;
using math::Vec2;
using math::Vec3;
using math::Vec4;

/** @brief A vertex as a mesh tool keeps it, all `float`. */
struct Vertex
{
    Vec3<float> position; ///< The position, in the mesh's own space.
    Vec3<float> normal;   ///< The unit normal.
    Vec2<float> uv;       ///< The texture coordinates, 0 to 1.
    Vec4<float> color;    ///< The color, each channel 0 to 1.
};

/** @brief The same vertex as the GPU reads it. */
struct PackedVertex
{
    Vec3<std::uint16_t> position; ///< Half floats: about 3 decimal digits.
    std::uint32_t normal{};       ///< Signed 10-bit x, y and z, 2 bits unused.
    std::uint32_t uv{};           ///< Unsigned 16-bit u and v.
    std::uint32_t color{};        ///< Unsigned 8-bit red, green, blue and alpha.
};

/**
 * @brief Packs a vertex: what a shader's vertex fetch unpacks for free.
 * @param[in] vertex The vertex
 * @return The packed vertex.
 */
constexpr PackedVertex pack(const Vertex& vertex)
{
    return {math::pack_half(vertex.position), math::pack_snorm3x10_1x2(Vec4{vertex.normal, 0.F}),
            math::pack_unorm2x16(vertex.uv), math::pack_unorm4x8(vertex.color)};
}

/**
 * @brief Unpacks a vertex, as the GPU does.
 * @param[in] packed The packed vertex
 * @return The vertex, rounded to what the packed formats hold.
 */
constexpr Vertex unpack(const PackedVertex& packed)
{
    return {math::unpack_half(packed.position), math::unpack_snorm3x10_1x2(packed.normal).xyz(),
            math::unpack_unorm2x16(packed.uv), math::unpack_unorm4x8(packed.color)};
}

// The packing is constexpr: the first component lands in the lowest bits,
// so opaque red is 0xFF0000FF
static_assert(math::pack_unorm4x8(Vec4<float>{1, 0, 0, 1}) == 0xFF0000FFU);
static_assert(
    unpack(pack(Vertex{Vec3{0.5F}, Vec3<float>{0, 1, 0}, Vec2<float>{0, 1}, Vec4<float>{1}})).normal
    == Vec3<float>{0, 1, 0});
} // namespace

int main()
{
    // A ring of vertices around a sphere of radius 2, colored by their normals
    std::vector<Vertex> mesh;
    for (std::int32_t index = 0; index < 16; ++index)
    {
        const float turn = math::TWO_PI<float> * static_cast<float>(index) / 16;
        const Vec3 normal =
            math::normalize(Vec3{std::cos(turn), 0.3F * std::sin(3 * turn), std::sin(turn)});
        mesh.push_back({.position = normal * 2.F,
                        .normal   = normal,
                        .uv       = Vec2{static_cast<float>(index) / 16, 0.5F},
                        .color    = Vec4<float>{normal * 0.5F + 0.5F, 1}});
    }

    // The worst error of each attribute over the round trip
    float position = 0;
    float normal   = 0;
    float uv       = 0;
    float color    = 0;

    for (const Vertex& vertex : mesh)
    {
        const Vertex back = unpack(pack(vertex));
        position          = std::max(position, math::distance(back.position, vertex.position));
        normal            = std::max(normal, math::angle(back.normal, vertex.normal));
        uv                = std::max(uv, math::distance(back.uv, vertex.uv));
        color             = std::max(color, math::distance(back.color, vertex.color));
    }

    std::println("{} bytes a vertex packed, {} unpacked", sizeof(PackedVertex), sizeof(Vertex));
    std::println("worst position error {:.5f}, normal {:.3f} degrees", position,
                 math::degrees(normal));
    std::println("worst uv error {:.6f}, color {:.4f}", uv, color);

    // Half floats keep about 3 digits wherever the value is: 0.001 near 2,
    // but 8 near 10000, so pack positions in the mesh's space, not the world's
    const float far = math::unpack_half(math::pack_half(10003.F));
    std::println("10003 as a half: {}", far);
}
