/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file path.cpp
 * @brief Flies a camera along a Catmull-Rom spline through waypoints, facing
 *        where it heads, as a cutscene or a rail shooter does.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;
    using math::Quat;
    using math::Vec3;

    // The waypoints the camera passes through
    const std::array<Vec3<float>, 5> waypoints{Vec3<float>{0, 1, 0}, Vec3<float>{4, 2, -2},
                                               Vec3<float>{8, 1.5F, 0}, Vec3<float>{8, 3, 5},
                                               Vec3<float>{3, 1, 6}};
    const Vec3<float> up{0, 1, 0};

    // A Catmull-Rom segment runs between its middle two points: repeat the
    // ends so the path starts at the first waypoint and stops at the last
    const auto at = [&](const std::int64_t index)
    {
        const auto last = static_cast<std::int64_t>(waypoints.size()) - 1;
        return waypoints[static_cast<std::size_t>(std::clamp<std::int64_t>(index, 0, last))];
    };

    constexpr std::int32_t STEPS = 3;
    for (std::int64_t segment = 0; segment + 1 < static_cast<std::int64_t>(waypoints.size());
         ++segment)
    {
        const math::CatmullRom curve{at(segment - 1), at(segment), at(segment + 1),
                                     at(segment + 2)};
        for (std::int32_t step = 0; step < STEPS; ++step)
        {
            const float t        = static_cast<float>(step) / STEPS;
            const Vec3 position  = curve(t);
            const Vec3 heading   = math::normalize(curve(t + 0.01F) - position);
            const Quat<float> to = math::look_rotation(heading, up); // needs a unit direction

            // The orientation turns the camera's forward, -z, along the path
            const Vec3 forward = math::direction(Vec3<float>{0, 0, -1}) | to;
            std::println("segment {} t {:.2f}  at {:5.2f}  facing {:5.2f}", segment, t, position,
                         forward);
        }
    }
    std::println("end           at {:5.2f}", waypoints.back());
}
