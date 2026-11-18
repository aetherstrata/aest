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

    const Vec3<float> target{0, 1, 0};
    const float radius = 5;

    // Two key orientations of the orbit: in front of the target, then above
    // and to its right. Tilt down first, in the camera's frame, then swing
    // round the vertical: the pipe applies left to right.
    const Quat<float> start = Quat<float>::identity();
    const Quat<float> end   = math::angle_axis(math::radians(-40.F), Vec3<float>{1, 0, 0})
                            | math::angle_axis(math::radians(90.F), Vec3<float>{0, 1, 0});

    for (std::int32_t frame = 0; frame <= 4; ++frame)
    {
        const float t                 = static_cast<float>(frame) / 4;
        const Quat<float> orientation = math::slerp(start, end, t);

        // The camera sits on a sphere around the target, looking at it
        const auto camera = math::translate(0, 0, radius) | orientation | math::translate(target);
        const Vec3<float> eye   = math::point(Vec3<float>{0, 0, 0}) | camera;
        const Vec3<float> ahead = math::direction(Vec3<float>{0, 0, -1}) | orientation;

        // The view is the inverse of the camera's placement, exactly
        const Vec3<float> seen = math::point(target) | math::inverse(camera);
        std::printf("t %.2f  eye (%6.3f, %6.3f, %6.3f)  looking (%6.3f, %6.3f, %6.3f)  target in "
                    "view (%.1f, %.1f, %.1f)\n",
                    t, eye.x(), eye.y(), eye.z(), ahead.x(), ahead.y(), ahead.z(), seen.x(),
                    seen.y(), seen.z());
    }
}
