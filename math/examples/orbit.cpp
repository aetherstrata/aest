/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file orbit.cpp
 * @brief Orbits a camera around a target with quaternions: two key
 *        orientations, slerp between them, and a view built as a chain.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;
    using math::Quat;
    using math::Vec3;

    const Vec3 target{0.F, 1.F, 0.F};
    const float radius = 5;

    // Two key orientations of the orbit: in front of the target, then above
    // and to its right. Tilt down first, in the camera's frame, then swing
    // round the vertical: the pipe applies left to right.
    const Quat start = Quat<float>::identity();
    const Quat end   = Quat<float>::from_axis_angle(math::radians(-40.F), Vec3{1.F, 0.F, 0.F})
                     | Quat<float>::from_axis_angle(math::radians(90.F), Vec3{0.F, 1.F, 0.F});

    for (std::int32_t frame = 0; frame <= 4; ++frame)
    {
        const float t          = static_cast<float>(frame) / 4;
        const Quat orientation = math::slerp(start, end, t);

        // The camera sits on a sphere around the target, looking at it. Its
        // line of sight, from its origin down -z, moves as a ray: the origin
        // as a point, the direction as a direction, which no translation moves
        const auto camera = math::translate(0, 0, radius) | orientation | math::translate(target);
        const math::Ray<float> sight = math::Ray{Vec3{0.F}, Vec3{0.F, 0.F, -1.F}} | camera;

        const Vec3 eye   = sight.origin;
        const Vec3 ahead = sight.direction;

        // The view is the inverse of the camera's placement, exactly
        const Vec3 seen = math::point(target) | math::inverse(camera);
        std::println("t {:.2f}  eye {:6.3f}  looking {:6.3f}  target in view {:.1f}", t, eye, ahead,
                     seen);
    }
}
