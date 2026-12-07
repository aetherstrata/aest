/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file picking.cpp
 * @brief Picks the object under the mouse: the click unprojected into a ray,
 *        tested against a sphere, the ground plane and a triangle placed by
 *        a transform, which the ray moves into.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;
    using math::Mat4;
    using math::Vec3;
    using math::Vec4;

    // The camera of the frame, and a 1280x720 window
    const Mat4 view = math::look_at(Vec3{0.F, 3.F, 6.F}, Vec3{0.F, 0.F, 0.F}, Vec3{0.F, 1.F, 0.F});
    const Mat4 projection = math::perspective(math::radians(60.F), 16.F / 9, 0.1F, 100);
    const Vec4 viewport{0.F, 0.F, 1280.F, 720.F};

    // The scene
    const math::Sphere ball{Vec3{1.F, 1.F, 0.F}, 1.0F};
    const math::Plane ground = math::Plane<float>::through(Vec3{0.F}, Vec3{0.F, 1.F, 0.F});

    // The sign is modeled in its own space and placed in the world by a transform
    const math::Triangle<float> sign{{-1, 0, 0}, {1, 0, 0}, {0, 2, 0}};
    const auto placement = math::translate(-2.F, 0.F, -1.F);

    // Clicks on the ball, the sign, the ground and the sky: the pixels where
    // project() puts points of the scene. Window coordinates have y up, from
    // the bottom left, as OpenGL's do
    const auto pixel = [&](const Vec3<float>& world) -> Vec3<float>
    {
        return {math::project(world, view, projection, viewport).xy(), 0};
    };

    for (const Vec3<float> click : {pixel(ball.center), pixel(Vec3{-2.F, 0.7F, -1.F}),
                                    pixel(Vec3{0.5F, 0.F, 2.F}), Vec3{640.F, 700.F, 0.F}})
    {
        // The click on the near plane, depth 0, and on the far plane, depth 1
        const Vec3 near = math::unproject(click, view, projection, viewport);
        const Vec3 far  = math::unproject(Vec3{click.xy(), 1.F}, view, projection, viewport);
        const math::Ray ray{near, math::normalize(far - near)};

        // The nearest hit wins; with a unit direction, each t is a distance
        std::string_view picked = "nothing";
        float nearest           = std::numeric_limits<float>::infinity();
        if (const auto t = math::intersect(ray, ball); t && *t < nearest)
        {
            nearest = *t;
            picked  = "ball";
        }
        if (const auto t = math::intersect(ray, ground); t && *t >= 0 && *t < nearest)
        {
            nearest = *t;
            picked  = "ground";
        }
        // The sign stays in its own space, and the ray moves there instead,
        // It passes the moved points at the same parameters, so t needs no converting
        if (const auto hit = math::intersect(ray | math::inverse(placement), sign);
            hit && hit->distance >= 0 && hit->distance < nearest)
        {
            nearest = hit->distance;
            picked  = "sign";
        }

        std::print("click {:.0f}: {}", click.xy(), picked);
        if (std::isfinite(nearest))
            std::print(" at {:.2f}, {:.2f} away", ray.at(nearest), nearest);

        // How far the ray passes from the ball's center: a hover highlight
        const Vec3 closest = math::closest_point(ray, ball.center);
        std::println("; misses the ball's center by {:.2f}", math::distance(closest, ball.center));
    }
}
