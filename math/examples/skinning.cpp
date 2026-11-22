/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file skinning.cpp
 * @brief Skins a vertex between two bones of a twisting forearm, with
 *        blended matrices and with dual quaternions: the matrices collapse
 *        the arm, the dual quaternions keep its thickness.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;
    using math::DualQuat;
    using math::Mat4;
    using math::Vec3;
    using math::Vec4;

    // The forearm runs along y; a vertex on its skin, 1 from the axis,
    // halfway between the elbow bone and the wrist bone
    const Vec3<float> axis{0, 1, 0};
    const Vec3<float> vertex{1, 0.5F, 0};
    const std::array<float, 2> weights{0.5F, 0.5F};

    std::println("twist   matrices: radius  dual quaternions: radius");
    for (const float degrees : {0.F, 45.F, 90.F, 135.F, 170.F})
    {
        // The elbow stays, the wrist twists about the arm
        const float angle = math::radians(degrees);

        // Linear blend skinning: weigh the bones' matrices, then transform
        const Mat4 elbow    = Mat4<float>::identity();
        const Mat4 wrist    = math::rotate(angle, axis).matrix();
        const Mat4 blended  = elbow * weights[0] + wrist * weights[1];
        const Vec4 byMatrix = blended * Vec4<float>{vertex, 1};

        // Dual quaternion skinning: blend the rigid transforms themselves
        const std::array<DualQuat<float>, 2> bones{
            DualQuat<float>::identity(),
            DualQuat<float>{math::angle_axis(angle, axis), Vec3<float>{0}}};
        const DualQuat<float> skin = math::dlb<float>(bones, weights);
        const Vec3 byDual          = math::point(vertex) | skin;

        // The distance from the arm's axis is the arm's thickness at the vertex
        std::println("{:5.0f}   {:16.3f}  {:24.3f}", degrees, math::length(byMatrix.xz()),
                     math::length(byDual.xz()));
    }
}
