/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Geometry.test.cpp
 * @brief Tests that intersections, closest points and splines match GLM.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Glm.hpp"

#include <glm/gtx/closest_point.hpp>
#include <glm/gtx/intersect.hpp>
#include <glm/gtx/normal.hpp>
#include <glm/gtx/spline.hpp>

namespace aest::math::tests
{
TEST_CASE("intersections and closest points match GLM", "[math][glm]")
{
    std::mt19937 generator(4321);
    std::int32_t triangleHits = 0;
    for (std::int32_t trial = 0; trial < 200; ++trial)
    {
        glm::vec4 o;
        glm::vec4 d;
        glm::vec4 a;
        glm::vec4 b;
        glm::vec4 c;
        const math::Vec3<float> origin{draw(generator, -3, 3, o)};
        const math::Vec3 direction = math::normalize(math::Vec3<float>{draw(generator, -1, 1, d)});
        const math::Vec3<float> va{draw(generator, -2, 2, a)};
        const math::Vec3<float> vb{draw(generator, -2, 2, b)};
        const math::Vec3<float> vc{draw(generator, -2, 2, c)};
        const glm::vec3 go{o};
        const glm::vec3 gd = glm::normalize(glm::vec3{d});
        const glm::vec3 ga{a};
        const glm::vec3 gb{b};
        const glm::vec3 gc{c};
        const math::Ray<float> ray{origin, direction};
        const math::Line<float> line{origin, direction};

        // Ray and triangle: GLM also reports hits behind the origin
        glm::vec2 barycentric{0};
        float distance = 0;
        const bool glmHit =
            glm::intersectRayTriangle(go, gd, ga, gb, gc, barycentric, distance) && distance >= 0;
        const auto hit = math::intersect(ray, math::Triangle<float>{va, vb, vc});
        CHECK(hit.has_value() == glmHit);
        if (hit && glmHit)
        {
            ++triangleHits;
            CHECK_THAT(hit->distance, WithinRel(distance, 1e-4F) || WithinAbs(distance, 1e-5F));
            check_near(math::Vec4<float>{hit->barycentric, 0, 0}, glm::vec4{barycentric, 0, 0},
                       1e-4F);
        }

        // Line and triangle: GLM packs (t, u, v)
        glm::vec3 position{0};
        const bool glmLine = glm::intersectLineTriangle(go, gd, ga, gb, gc, position);
        const auto lineHit = math::intersect(line, math::Triangle<float>{va, vb, vc});
        CHECK(lineHit.has_value() == glmLine);
        if (lineHit && glmLine)
            check_near(math::Vec4<float>{lineHit->distance, lineHit->barycentric, 0},
                       glm::vec4{position, 0}, 1e-3F);

        // Ray and plane: GLM excludes a hit at the origin, which random
        // points never give
        float planeDistance = 0;
        const bool glmPlane = glm::intersectRayPlane(go, gd, ga, glm::normalize(gb), planeDistance);
        const auto planeHit =
            math::intersect(ray, math::Plane<float>::through(va, math::normalize(vb)));
        CHECK(planeHit.has_value() == glmPlane);
        if (planeHit && glmPlane)
            CHECK_THAT(*planeHit,
                       WithinRel(planeDistance, 1e-4F) || WithinAbs(planeDistance, 1e-4F));

        // Ray and sphere: GLM takes the squared radius
        const float radius   = std::abs(c.w) + 0.5F;
        float sphereDistance = 0;
        const bool glmSphere = glm::intersectRaySphere(go, gd, ga, radius * radius, sphereDistance);
        const auto sphereHit = math::intersect(ray, math::Sphere<float>{va, radius});
        CHECK(sphereHit.has_value() == glmSphere);
        if (sphereHit && glmSphere)
            CHECK_THAT(*sphereHit,
                       WithinRel(sphereDistance, 1e-4F) || WithinAbs(sphereDistance, 1e-4F));

        // Line and sphere: GLM gives the points
        glm::vec3 enter{0};
        glm::vec3 enterNormal{0};
        glm::vec3 leave{0};
        glm::vec3 leaveNormal{0};
        const bool glmCrossing = glm::intersectLineSphere(go, go + gd, ga, radius, enter,
                                                          enterNormal, leave, leaveNormal);
        const auto crossing    = math::intersect(line, math::Sphere<float>{va, radius});
        CHECK(crossing.has_value() == glmCrossing);
        if (crossing && glmCrossing)
        {
            // GLM orders them by the origin's side, aest by t
            const math::Vec3<float> first  = line.at(crossing->entry);
            const math::Vec3<float> second = line.at(crossing->exit);
            const bool sameOrder =
                math::distance(first, math::Vec3<float>{enter.x, enter.y, enter.z})
                < math::distance(second, math::Vec3<float>{enter.x, enter.y, enter.z});
            check_near(math::Vec4<float>{sameOrder ? first : second, 0}, glm::vec4{enter, 0},
                       1e-3F);
            check_near(math::Vec4<float>{sameOrder ? second : first, 0}, glm::vec4{leave, 0},
                       1e-3F);
        }

        check_near(math::Vec4<float>{math::closest_point(math::Segment<float>{va, vb}, origin), 0},
                   glm::vec4{glm::closestPointOnLine(go, ga, gb), 0}, 1e-4F);
        check_near(
            math::Vec4<float>{math::closest_point(math::Segment<float, 2>{math::Vec2<float>{va},
                                                                          math::Vec2<float>{vb}},
                                                  math::Vec2<float>{origin}),
                              0, 0},
            glm::vec4{glm::closestPointOnLine(glm::vec2{go}, glm::vec2{ga}, glm::vec2{gb}), 0, 0},
            1e-4F);
        check_near(math::Vec4<float>{math::triangle_normal(math::Triangle<float>{va, vb, vc}), 0},
                   glm::vec4{glm::triangleNormal(ga, gb, gc), 0}, 1e-4F);
    }
    CHECK(triangleHits > 5);
}

TEST_CASE("splines match GLM", "[math][glm]")
{
    std::mt19937 generator(2468);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 g0;
        glm::vec4 g1;
        glm::vec4 g2;
        glm::vec4 g3;
        const math::Vec4 p0 = draw(generator, -3, 3, g0);
        const math::Vec4 p1 = draw(generator, -3, 3, g1);
        const math::Vec4 p2 = draw(generator, -3, 3, g2);
        const math::Vec4 p3 = draw(generator, -3, 3, g3);
        const float t       = (p0.x() + 3) / 6;

        check_near(math::catmull_rom(p0, p1, p2, p3, t), glm::catmullRom(g0, g1, g2, g3, t), 1e-5F);
        check_near(math::hermite(p0, p1, p2, p3, t), glm::hermite(g0, g1, g2, g3, t), 1e-5F);
        check_near(math::cubic(p0, p1, p2, p3, t), glm::cubic(g0, g1, g2, g3, t), 1e-5F);
    }
}
} // namespace aest::math::tests
