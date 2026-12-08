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

    // The waypoints the camera passes through
    const std::array<math::Vec3<float>, 5> waypoints{
        {{0, 1, 0}, {4, 2, -2}, {8, 1.5F, 0}, {8, 3, 5}, {3, 1, 6}}};

    const math::Vec3 up{0.F, 1.F, 0.F};

    // A Catmull-Rom segment runs between its middle two points
    const auto at = [&](const std::int64_t index)
    {
        const auto last = waypoints.size() - 1;
        return waypoints[std::clamp<std::size_t>(index, 0, last)];
    };

    constexpr std::int32_t STEPS = 3;
    for (std::int64_t segment = 0; segment + 1 < std::int64_t{waypoints.size()}; ++segment)
    {
        const math::CatmullRom curve{at(segment - 1), at(segment), at(segment + 1),
                                     at(segment + 2)};

        for (std::int32_t step = 0; step < STEPS; ++step)
        {
            const float t = static_cast<float>(step) / STEPS;

            const math::Vec3 position = curve(t);
            const math::Vec3 heading  = math::normalize(curve(t + 0.01F) - position);

            // needs a unit direction
            const math::Quat to = math::Quat<float>::look_toward(heading, up);

            // The orientation turns the camera's forward (-z) along the path
            const math::Direction forward = math::Direction{0.F, 0.F, -1.F} | to;
            std::println("segment {} t {:.2f}  at {:5.2f}  facing {:5.2f}", segment, t, position,
                         forward);
        }
    }
    std::println("end           at {:5.2f}", waypoints.back());
}
