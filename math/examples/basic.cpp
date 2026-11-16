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
    using aest::math::Mat3f;
    using aest::math::Mat4f;
    using aest::math::Vec3f;
    using aest::math::Vec4f;

    // Matrices are column-major; from_rows() writes them as on paper
    constexpr Mat4f translate =
        Mat4f::from_rows({1, 0, 0, 5}, {0, 1, 0, 6}, {0, 0, 1, 7}, {0, 0, 0, 1});
    constexpr Mat4f scale{Vec4f{2, 0, 0, 0}, Vec4f{0, 4, 0, 0}, Vec4f{0, 0, 8, 0},
                          Vec4f{0, 0, 0, 1}};

    // Column vectors: scale first, then translate
    constexpr Vec4f point = translate * scale * Vec4f{Vec3f{1}, 1};
    std::printf("%g %g %g\n", point.x(), point.y(), point.z()); // 7 10 15

    // Undo the scaling: inverse(scale) * (scale * point) == point
    constexpr Mat3f scale3{scale};
    constexpr Vec3f back = aest::math::inverse(scale3) * (scale3 * Vec3f{1, 2, 3});
    std::printf("%g %g %g\n", back.x(), back.y(), back.z()); // 1 2 3
}
