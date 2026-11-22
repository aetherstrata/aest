/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file shading.cpp
 * @brief Runs a GLSL-style fragment shader on the CPU: a lit sphere drawn in
 *        ASCII, with the same functions and swizzles a shader would use.
 */

import std;
import aest.math;

namespace
{
namespace math = aest::math;
using math::Vec2;
using math::Vec3;
using math::Vec4;

/** @brief The size of the image, in characters. */
constexpr Vec2<std::int32_t> SIZE{48, 24};

/** @brief The brightness ramp, from dark to bright. */
constexpr std::string_view RAMP = " .:-=+*#%@";

/**
 * @brief The fragment shader: the color of the sphere at a point of the image.
 * @param[in] uv The point, from -1 to 1 on both axes
 * @return The color and its coverage: alpha 0 off the sphere.
 */
Vec4<float> shade(const Vec2<float>& uv)
{
    const float radius2 = math::dot(uv, uv);
    if (radius2 > 1)
        return Vec4<float>{0};

    // On a unit sphere facing the viewer, the normal is the position
    const Vec3<float> normal{uv, std::sqrt(1 - radius2)};
    const Vec3<float> light = math::normalize(Vec3<float>{-1, 1, 1.5F});
    const Vec3<float> view{0, 0, 1};

    // Lambert diffuse, a Phong highlight and a soft rim, as in GLSL
    const float diffuse  = std::max(math::dot(normal, light), 0.F);
    const Vec3 reflected = math::reflect(-light, normal);
    const float specular = std::pow(std::max(math::dot(reflected, view), 0.F), 24.F);
    const float rim      = math::smoothstep(0.6F, 1.F, 1 - normal.z());

    const Vec3<float> base{0.9F, 0.35F, 0.2F};
    const Vec3<float> lit = math::lerp(base * (0.1F + 0.9F * diffuse), Vec3<float>{1}, specular);
    return Vec4<float>{math::clamp(lit + rim * 0.25F, 0.F, 1.F), 1};
}
} // namespace

int main()
{
    for (std::int32_t row = 0; row < SIZE.y(); ++row)
    {
        std::string line;
        for (std::int32_t column = 0; column < SIZE.x(); ++column)
        {
            // Pixel centers to [-1, 1], y up; characters are twice as tall as wide
            const Vec2<float> pixel{static_cast<float>(column) + 0.5F,
                                    static_cast<float>(row) + 0.5F};
            const Vec2<float> uv    = pixel / Vec2<float>{SIZE} * 2.F - 1.F;
            const Vec4<float> color = shade(Vec2<float>{uv.x(), -uv.y()});

            // Luminance of the color, read through a swizzle
            const float luminance = math::dot(color.xyz(), Vec3<float>{0.2126F, 0.7152F, 0.0722F});
            const auto index      = static_cast<std::size_t>(luminance * (RAMP.size() - 1) + 0.5F);
            line += color.w() > 0 ? RAMP[index] : ' ';
        }
        std::println("{}", line);
    }

    // The highlight as a framebuffer would store it: RGBA8, red in the low byte
    const Vec4<float> highlight = shade(Vec2<float>{-0.35F, 0.35F});
    std::println("highlight {:.3f} -> 0x{:08X}", highlight, math::pack_unorm4x8(highlight));
}
