/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file basic.cpp
 * @brief Minimal usage example of `aest.math`.
 */

#include <array>
#include <cstdio>

import aest.math;

int main()
{
    using aest::math::Matrix;
    using aest::math::Vector;

    constexpr Matrix<double, 3, 3> scale = {{{2, 0, 0}, {0, 4, 0}, {0, 0, 8}}};
    constexpr Vector<double, 3> point    = {1, 1, 1};

    // Undo the scaling: inverse(scale) * (scale * point) == point
    constexpr auto back =
        aest::math::multiply(aest::math::inverse(scale), aest::math::multiply(scale, point));
    std::printf("%g %g %g\n", back[0], back[1], back[2]);
}
