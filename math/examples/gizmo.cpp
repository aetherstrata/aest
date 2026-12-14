/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file gizmo.cpp
 * @brief Edits an object's transform as an editor's gizmo does: the model
 *        matrix taken apart into translation, rotation and scale, one angle
 *        dragged, and the matrix put back together.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;
    using math::Mat4;
    using math::Quat;
    using math::Vec3;
    using math::letters::X;
    using math::letters::Y;
    using math::letters::Z;

    // The object as a scene file stores it: only its matrix
    const auto place = [](const float yaw)
    {
        const auto model =
            math::scale(2.F, 1.F, 0.5F)
            | math::rotate<Y, X, Z>(math::radians(yaw), math::radians(-20.F), math::radians(10.F))
            | math::translate(4.F, 0.F, -3.F);
        return model.matrix();
    };
    const Mat4 model = place(35);

    // The inspector shows its parts; a matrix with no inverse has none
    const std::optional parts = math::decompose(model);
    if (!parts)
        return 1;
    const Vec3 angles = math::euler_angles<Y, X, Z>(parts->rotation);
    std::println("translation {:.2f}", parts->translation);
    std::println("scale       {:.2f}", parts->scale);
    std::println("yaw, pitch, roll {:.1f} degrees", math::degrees(angles));

    // The rotation handle shows one axis and one angle instead
    const auto [axis, angle] = math::axis_angle(parts->rotation);
    std::println("turns {:.1f} degrees about {:.3f}", math::degrees(angle), axis);

    // The user drags the yaw ring by 30 degrees: change the angle, keep the
    // rest, and rebuild. The other two angles come back untouched.
    math::Decomposition edited = *parts;
    edited.rotation =
        Quat<float>::from_euler<Y, X, Z>(angles.x() + math::radians(30.F), angles.y(), angles.z());
    const Mat4 result = edited.matrix();

    // It is the object placed with the new yaw in the first place
    const bool same = math::all(math::equal(result, place(65), 1e-5F));
    std::println("matches the object built at 65 degrees: {}", same);
    std::println("yaw, pitch, roll {:.1f} degrees",
                 math::degrees(math::euler_angles<Y, X, Z>(edited.rotation)));
}
