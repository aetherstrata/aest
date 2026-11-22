/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Transform.test.cpp
 * @brief Tests that the transform pipeline, the projections, decomposition
 *        and the 2D transforms match GLM.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Glm.hpp"

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_projection.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/matrix_transform_2d.hpp>
#include <glm/gtx/transform2.hpp>

namespace aest::math::tests
{
TEST_CASE("transform chains match GLM", "[math][glm]")
{
    std::mt19937 generator(8080);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 a;
        glm::vec4 b;
        glm::vec4 c;
        const math::Vec4 va = draw(generator, -3, 3, a);
        const math::Vec4 vb = draw(generator, -3, 3, b);
        const math::Vec4 vc = draw(generator, 0.5F, 2, c);
        const math::Vec3<float> va3{va};
        const math::Vec3<float> vc3{vc};
        const glm::vec3 a3{a};
        const glm::vec3 c3{c};
        const math::Vec2<float> va2{va};
        const math::Vec2<float> vc2{vc};
        const glm::vec2 a2{a};
        const glm::vec2 c2{c};

        // The pipe applies T, then R, then S: the matrix S R T, which GLM nests
        // with the step applied first innermost
        const auto chain =
            math::translate(va3) | math::rotate(vb.x(), math::Vec3<float>{vb}) | math::scale(vc3);
        const glm::mat4 reference =
            glm::translate(glm::rotate(glm::scale(glm::mat4{1}, c3), b.x, glm::vec3{b}), a3);
        check_near(chain.matrix(), reference, 1e-5F);

        const auto chain2d = math::translate(va2) | math::rotate(vb.y()) | math::scale(vc2);
        const glm::mat3 reference2d =
            glm::translate(glm::rotate(glm::scale(glm::mat3{1}, c2), b.y), a2);
        check_near(chain2d.matrix(), reference2d, 1e-5F);

        // GLM's shear keeps its point only when the coordinates are equal
        const auto sheared =
            math::shear(math::Vec3<float>{vb.w()}, math::Vec2<float>{va.x(), va.y()},
                        math::Vec2<float>{va.z(), vb.x()}, math::Vec2<float>{vb.y(), vb.z()});
        const glm::mat4 shearReference =
            glm::shear(glm::mat4{1}, glm::vec3{b.w}, glm::vec2{a.x, a.y}, glm::vec2{a.z, b.x},
                       glm::vec2{b.y, b.z});
        check_near(sheared.matrix(), shearReference, 1e-4F);

        // Normals move by GLM's inverse transpose
        const glm::mat3 normalReference = glm::inverseTranspose(glm::mat3{reference});
        check_near(math::Mat4<float>{chain.normal_matrix()}, glm::mat4{normalReference}, 1e-4F);

        const math::Vec3<float> center = va3 + math::Vec3<float>{vb} * 2;
        const glm::vec3 glmCenter      = a3 + glm::vec3{b} * 2.F;
        check_near(math::look_at(va3, center, math::Vec3<float>{0, 1, 0}),
                   glm::lookAtRH(a3, glmCenter, glm::vec3{0, 1, 0}), 1e-5F);
        check_near(math::look_at<math::LeftHanded>(va3, center, math::Vec3<float>{0, 1, 0}),
                   glm::lookAtLH(a3, glmCenter, glm::vec3{0, 1, 0}), 1e-5F);
    }
}

TEST_CASE("projections match GLM in every convention", "[math][glm]")
{
    const float fov = math::radians(55.F);
    const float n   = 0.25F;
    const float f   = 80;
    const float l   = -1.5F;
    const float r   = 2;
    const float bot = -1;
    const float t   = 1.25F;
    const float tol = 1e-6F;

    check_near(math::ortho<math::RightHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::orthoRH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::ortho<math::RightHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::orthoRH_NO(l, r, bot, t, n, f), tol);
    check_near(math::ortho<math::LeftHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::orthoLH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::ortho<math::LeftHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::orthoLH_NO(l, r, bot, t, n, f), tol);
    check_near(math::ortho(l, r, bot, t), glm::ortho(l, r, bot, t), tol);

    check_near(math::frustum<math::RightHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::frustumRH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::frustum<math::RightHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::frustumRH_NO(l, r, bot, t, n, f), tol);
    check_near(math::frustum<math::LeftHanded, math::ZeroToOne>(l, r, bot, t, n, f),
               glm::frustumLH_ZO(l, r, bot, t, n, f), tol);
    check_near(math::frustum<math::LeftHanded, math::NegativeOneToOne>(l, r, bot, t, n, f),
               glm::frustumLH_NO(l, r, bot, t, n, f), tol);

    check_near(math::perspective<math::RightHanded, math::ZeroToOne>(fov, 1.5F, n, f),
               glm::perspectiveRH_ZO(fov, 1.5F, n, f), tol);
    check_near(math::perspective<math::RightHanded, math::NegativeOneToOne>(fov, 1.5F, n, f),
               glm::perspectiveRH_NO(fov, 1.5F, n, f), tol);
    check_near(math::perspective<math::LeftHanded, math::ZeroToOne>(fov, 1.5F, n, f),
               glm::perspectiveLH_ZO(fov, 1.5F, n, f), tol);
    check_near(math::perspective<math::LeftHanded, math::NegativeOneToOne>(fov, 1.5F, n, f),
               glm::perspectiveLH_NO(fov, 1.5F, n, f), tol);

    check_near(math::perspective_fov<math::RightHanded, math::ZeroToOne>(fov, 640.F, 480, n, f),
               glm::perspectiveFovRH_ZO(fov, 640.F, 480.F, n, f), tol);
    check_near(
        math::perspective_fov<math::RightHanded, math::NegativeOneToOne>(fov, 640.F, 480, n, f),
        glm::perspectiveFovRH_NO(fov, 640.F, 480.F, n, f), tol);
    check_near(math::perspective_fov<math::LeftHanded, math::ZeroToOne>(fov, 640.F, 480, n, f),
               glm::perspectiveFovLH_ZO(fov, 640.F, 480.F, n, f), tol);
    check_near(
        math::perspective_fov<math::LeftHanded, math::NegativeOneToOne>(fov, 640.F, 480, n, f),
        glm::perspectiveFovLH_NO(fov, 640.F, 480.F, n, f), tol);

    check_near(math::infinite_perspective<math::RightHanded, math::ZeroToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveRH_ZO(fov, 1.5F, n), tol);
    check_near(math::infinite_perspective<math::RightHanded, math::NegativeOneToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveRH_NO(fov, 1.5F, n), tol);
    check_near(math::infinite_perspective<math::LeftHanded, math::ZeroToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveLH_ZO(fov, 1.5F, n), tol);
    check_near(math::infinite_perspective<math::LeftHanded, math::NegativeOneToOne>(fov, 1.5F, n),
               glm::infinitePerspectiveLH_NO(fov, 1.5F, n), tol);
    check_near(math::tweaked_infinite_perspective(fov, 1.5F, n),
               glm::tweakedInfinitePerspective(fov, 1.5F, n), tol);
    check_near(math::tweaked_infinite_perspective(fov, 1.5F, n, 1e-3F),
               glm::tweakedInfinitePerspective(fov, 1.5F, n, 1e-3F), tol);

    // Reversed Z is GLM's 0-to-1 depth with the planes swapped
    check_near(math::perspective<math::RightHanded, math::ReversedZ>(fov, 1.5F, n, f),
               glm::perspectiveRH_ZO(fov, 1.5F, f, n), tol);
    check_near(math::ortho<math::LeftHanded, math::ReversedZ>(l, r, bot, t, n, f),
               glm::orthoLH_ZO(l, r, bot, t, f, n), tol);
}

TEST_CASE("project, unProject and pickMatrix match GLM", "[math][glm]")
{
    const math::Mat4 model =
        math::look_at(math::Vec3<float>{1, 2, 5}, math::Vec3<float>{}, math::Vec3<float>{0, 1, 0});
    const glm::mat4 glmModel = glm::lookAt(glm::vec3{1, 2, 5}, glm::vec3{}, glm::vec3{0, 1, 0});
    const math::Mat4<float> zo =
        math::perspective<math::RightHanded, math::ZeroToOne>(1.F, 1.5F, 0.5F, 50);
    const glm::mat4 glmZo = glm::perspectiveRH_ZO(1.F, 1.5F, 0.5F, 50.F);
    const math::Mat4<float> no =
        math::perspective<math::RightHanded, math::NegativeOneToOne>(1.F, 1.5F, 0.5F, 50);
    const glm::mat4 glmNo = glm::perspectiveRH_NO(1.F, 1.5F, 0.5F, 50.F);
    const math::Vec4 viewport{10, 20, 640, 480};
    const glm::ivec4 glmViewport{10, 20, 640, 480};

    const auto check3 = [](const math::Vec3<float>& value, const glm::vec3& reference)
    {
        check_near(math::Vec4<float>{value, 0}, glm::vec4{reference, 0}, 1e-4F);
    };
    const math::Vec3<float> point{0.5F, -0.25F, 1};
    const glm::vec3 glmPoint{0.5F, -0.25F, 1};
    check3(math::project<math::ZeroToOne>(point, model, zo, viewport),
           glm::projectZO(glmPoint, glmModel, glmZo, glmViewport));
    check3(math::project<math::NegativeOneToOne>(point, model, no, viewport),
           glm::projectNO(glmPoint, glmModel, glmNo, glmViewport));

    const math::Vec3<float> window{300, 200, 0.75F};
    const glm::vec3 glmWindow{300, 200, 0.75F};
    check3(math::unproject<math::ZeroToOne>(window, model, zo, viewport),
           glm::unProjectZO(glmWindow, glmModel, glmZo, glmViewport));
    check3(math::unproject<math::NegativeOneToOne>(window, model, no, viewport),
           glm::unProjectNO(glmWindow, glmModel, glmNo, glmViewport));

    check_near(math::pick_matrix(math::Vec2<float>{200, 100}, math::Vec2<float>{20, 10}, viewport),
               glm::pickMatrix(glm::vec2{200, 100}, glm::vec2{20, 10}, glmViewport), 1e-5F);
}

TEST_CASE("decompose and recompose match GLM", "[math][glm]")
{
    std::mt19937 generator(8765);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::mat4 reference;
        math::Mat4<float> matrix;
        fill(generator, matrix, reference);

        // Half of them affine, the others with a perspective row
        if (trial % 2 == 0)
        {
            matrix    = math::row(matrix, 3, math::Vec4<float>{0, 0, 0, 1});
            reference = glm::row(reference, 3, glm::vec4{0, 0, 0, 1});
        }

        glm::vec3 scale{0};
        glm::quat orientation{1, 0, 0, 0};
        glm::vec3 translation{0};
        glm::vec3 skew{0};
        glm::vec4 perspective{0};
        const bool glmParts =
            glm::decompose(reference, scale, orientation, translation, skew, perspective);
        const auto parts = math::decompose(matrix);
        REQUIRE(parts.has_value() == glmParts);
        if (!parts)
            continue;
        check_near(math::Vec4<float>{parts->translation, 0}, glm::vec4{translation, 0}, 1e-3F);
        check_near(math::Vec4<float>{parts->scale, 0}, glm::vec4{scale, 0}, 1e-3F);
        check_near(math::Vec4<float>{parts->skew, 0}, glm::vec4{skew, 0}, 1e-3F);
        check_near(parts->perspective, perspective, 1e-3F);
        CHECK_THAT(
            std::abs(math::dot(parts->rotation, math::Quat<float>{orientation.w, orientation.x,
                                                                  orientation.y, orientation.z})),
            WithinAbs(1, 1e-3F));

        // GLM's recompose puts its own parts back as aest does
        check_near(parts->matrix(),
                   glm::recompose(scale, orientation, translation, skew, perspective), 1e-3F);
        check_near(parts->matrix(), reference * (1 / reference[3][3]), 1e-3F);
    }
}

TEST_CASE("2D shears, projections and mirrors match GLM", "[math][glm]")
{
    const glm::mat3 identity3{1};
    const glm::mat4 identity4{1};
    check_near((math::shear(math::Vec2<float>{}, 0.5F, 0.F)).matrix(),
               glm::shearX2D(identity3, 0.5F), 0);
    check_near((math::shear(math::Vec2<float>{}, 0.F, -2.F)).matrix(),
               glm::shearY2D(identity3, -2.F), 0);

    // GLM's proj2D takes a 3D normal, and its reflections a distance from the origin
    const math::Vec2 n2 = math::normalize(math::Vec2<float>{1, 2});
    const glm::vec2 g2  = glm::normalize(glm::vec2{1, 2});
    check_near(math::flatten(n2).matrix(), glm::proj2D(identity3, glm::vec3{g2, 0}), 1e-6F);
    check_near(math::mirror(n2).matrix(), glm::reflect2D(identity3, g2, 0.F), 1e-6F);

    const math::Vec3 n3 = math::normalize(math::Vec3<float>{1, -2, 3});
    const glm::vec3 g3  = glm::normalize(glm::vec3{1, -2, 3});
    check_near(math::flatten(n3).matrix(), glm::proj3D(identity4, g3), 1e-6F);
    check_near(math::mirror(n3).matrix(), glm::reflect3D(identity4, g3, 0.F), 1e-6F);
}
} // namespace aest::math::tests
