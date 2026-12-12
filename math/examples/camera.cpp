/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file camera.cpp
 * @brief Builds a model-view-projection matrix with the transform pipeline
 *        and projects a point to the window, as a renderer does each frame.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;

    // A point in object space
    const math::Point point{1.F, 0.F, 0.F};
    std::println("point {:.3f}", point);

    // The model is read in the order it applies: a quarter turn about y, then out to (0, 0, -5).
    // It is build once; the rotation's sin and cos are paid here.
    const auto model = math::rotate(math::radians(90.F), 0, 1, 0) | math::translate(0, 0, -5);

    // The camera, above and behind the origin, looking at the object
    const math::Mat4 view = math::look_at(math::Vec3{0.F, 2.F, 3.F}, math::Vec3{0.F, 0.F, -5.F},
                                          math::Vec3{0.F, 1.F, 0.F});

    // Vulkan and Direct3D depth runs 0 to 1, the default; reversed Z keeps
    // precision far away with a floating-point depth buffer
    const math::Mat4<float> projection = math::perspective<math::RightHanded, math::ReversedZ>(
        math::radians(60.F), 16.F / 9, 0.1F, 100);

    // One matrix for the GPU, in the same order: model, then view, then projection
    const math::Mat4<float> mvp = (model | view | projection).matrix();

    // A point through it: the perspective division gives normalized device coordinates
    const math::Point ndc = point | model | view | projection;

    std::println("ndc   {:.3f}", ndc);

    const math::Vec4 clip = mvp * math::Vec4{1.F, 0.F, 0.F, 1.F};
    std::println("clip  {:.3f}", clip);

    const math::Mat4 modelView = (model | view).matrix();
    const math::Vec4 viewport{0, 0, 1920, 1080};

    // The same point in pixels of a 1920x1080 window, and back
    const math::Vec3 window = math::project(point, modelView, projection, viewport);
    const math::Point back  = math::unproject(window, modelView, projection, viewport);

    std::println("pixel {:.1f}, depth {:.4f}", window.xy(), window.z());
    std::println("back  {:.3f}", back);

    // From world space back to object space, exactly and without a 4x4 inverse
    const math::Point object = math::Point{0.F, 0.F, -5.F} | math::inverse(model);
    std::println("object of the world point (0, 0, -5): {:.3f}", object);
}
