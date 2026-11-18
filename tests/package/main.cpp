/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file main.cpp
 * @brief Checks that the umbrella module re-exports every library.
 */

import std;
import aest;

int main()
{
    using aest::colors::SRGB;
    using aest::math::Mat2;
    using aest::math::Vec2;

    constexpr Mat2<float> swap = Mat2<float>::from_rows({0, 1}, {1, 0});
    const bool mathOk          = swap * Vec2<float>{1, 2} == Vec2<float>{2, 1};
    const bool colorsOk        = hex_string(aest::colors::from_hex(0x12'34'56)) == "#123456";
    return mathOk && colorsOk ? 0 : 1;
}
