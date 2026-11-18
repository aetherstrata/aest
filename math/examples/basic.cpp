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
    using aest::math::Mat3;
    using aest::math::Mat4;
    using aest::math::Vec3;
    using aest::math::Vec4;

    // Matrices are column-major; from_rows() writes them as on paper
    constexpr Mat4<float> translate =
        Mat4<float>::from_rows({1, 0, 0, 5}, {0, 1, 0, 6}, {0, 0, 1, 7}, {0, 0, 0, 1});
    constexpr Mat4<float> scale{Vec4<float>{2, 0, 0, 0}, Vec4<float>{0, 4, 0, 0},
                                Vec4<float>{0, 0, 8, 0}, Vec4<float>{0, 0, 0, 1}};

    // Column vectors: scale first, then translate
    constexpr Vec4<float> point = translate * scale * Vec4<float>{Vec3<float>{1}, 1};
    std::printf("%g %g %g\n", point.x(), point.y(), point.z()); // 7 10 15

    // Undo the scaling: inverse(scale) * (scale * point) == point
    constexpr Mat3<float> scale3{scale};
    constexpr Vec3<float> back = aest::math::inverse(scale3) * (scale3 * Vec3<float>{1, 2, 3});
    std::printf("%g %g %g\n", back.x(), back.y(), back.z()); // 1 2 3
}
