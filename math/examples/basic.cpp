/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file basic.cpp
 * @brief Minimal usage example of `aest.math`.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;

    // Matrices are column-major; from_rows() writes them as on paper
    constexpr math::Mat4<float> scale{{2, 0, 0, 0}, {0, 4, 0, 0}, {0, 0, 8, 0}, {0, 0, 0, 1}};
    constexpr math::Mat4 translate =
        math::Mat4<float>::from_rows({1, 0, 0, 5}, {0, 1, 0, 6}, {0, 0, 1, 7}, {0, 0, 0, 1});

    // Column vectors: scale first, then translate
    constexpr math::Vec4 point = translate * scale * math::Vec4{1.F};
    std::println("{}", point.xyz()); // (7, 10, 15)

    // Undo the scaling: inverse(scale) * (scale * point) == point
    constexpr math::Mat3<float> scale3{scale};
    constexpr math::Vec3<float> back = math::inverse(scale3) * (scale3 * math::Vec3{1.F, 2.F, 3.F});
    std::println("{}", back); // (1, 2, 3)
}
