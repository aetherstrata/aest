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
    using math::Mat4;
    using math::point;
    using math::Vec3;
    using math::Vec4;

    // The model, read in the order it applies: a quarter turn about y, then
    // out to (0, 0, -5). Build it once; the rotation's sin and cos are paid here.
    const auto model = math::rotate(math::radians(90.F), 0, 1, 0) | math::translate(0, 0, -5);

    // The camera, above and behind the origin, looking at the object
    const Mat4<float> view =
        math::look_at(Vec3<float>{0, 2, 3}, Vec3<float>{0, 0, -5}, Vec3<float>{0, 1, 0});

    // Vulkan and Direct3D depth runs 0 to 1, the default; reversed Z keeps
    // precision far away with a floating-point depth buffer
    const Mat4<float> projection = math::perspective<math::RightHanded, math::ReversedZ>(
        math::radians(60.F), 16.F / 9, 0.1F, 100);

    // One matrix for the GPU, in the same order: model, then view, then projection
    const Mat4<float> mvp = (model | view | projection).matrix();

    // A point through it: the perspective division gives normalized device coordinates
    const Vec3<float> ndc = point(Vec3<float>{1, 0, 0}) | model | view | projection;
    std::printf("ndc   %.3f %.3f %.3f\n", ndc.x(), ndc.y(), ndc.z());
    const Vec4<float> clip = mvp * Vec4<float>{1, 0, 0, 1};
    std::printf("clip  %.3f %.3f %.3f %.3f\n", clip.x(), clip.y(), clip.z(), clip.w());

    // The same point in pixels of a 1920x1080 window, and back
    const Mat4<float> modelView = (model | view).matrix();
    const math::Vec4<std::int32_t> viewport{0, 0, 1920, 1080};
    const Vec3<float> window = math::project(Vec3<float>{1, 0, 0}, modelView, projection, viewport);
    const Vec3<float> back   = math::un_project(window, modelView, projection, viewport);
    std::printf("pixel %.1f %.1f, depth %.4f\n", window.x(), window.y(), window.z());
    std::printf("back  %.3f %.3f %.3f\n", back.x(), back.y(), back.z());

    // From world space back to object space, exactly and without a 4x4 inverse
    const Vec3<float> object = point(Vec3<float>{0, 0, -5}) | math::inverse(model);
    std::printf("object of the world point (0, 0, -5): %.3f %.3f %.3f\n", object.x(), object.y(),
                object.z());
}
