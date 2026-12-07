/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file mesh_normals.cpp
 * @brief Builds smooth vertex normals for an indexed mesh, weighted by area
 *        and by angle, and moves them through a non-uniform scale, as a
 *        mesh importer or a modeling tool does.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;
    using math::Vec3;

    // A square pyramid: the four corners of its base, then the apex
    const std::array positions{Vec3{-1.F, 0.F, -1.F}, Vec3{1.F, 0.F, -1.F}, Vec3{1.F, 0.F, 1.F},
                               Vec3{-1.F, 0.F, 1.F}, Vec3{0.F, 2.F, 0.F}};

    // Counterclockwise seen from outside, so every normal faces out. The
    // base is two triangles, both through corner 0 and only one through 1.
    const std::array<std::array<std::size_t, 3>, 6> triangles{{
        {0, 3, 4},
        {3, 2, 4},
        {2, 1, 4},
        {1, 0, 4}, // the sides
        {0, 1, 2},
        {0, 2, 3}, // the base, facing down
    }};

    // Each vertex sums the normals of the faces around it
    std::array<Vec3<float>, positions.size()> byArea{};
    std::array<Vec3<float>, positions.size()> byAngle{};
    for (const std::array<std::size_t, 3>& corners : triangles)
    {
        const math::Triangle face{positions[corners[0]], positions[corners[1]],
                                  positions[corners[2]]};

        // The cross product is twice the area long: summing it weights the
        // faces by area, the cheap way, and the one GLM's sample uses
        const Vec3 twiceArea = math::cross(face.b - face.a, face.c - face.a);
        const Vec3 unit      = math::triangle_normal(face);
        for (std::size_t corner = 0; corner < 3; ++corner)
        {
            const Vec3 at   = positions[corners[corner]];
            const Vec3 next = positions[corners[(corner + 1) % 3]];
            const Vec3 prev = positions[corners[(corner + 2) % 3]];
            byArea[corners[corner]] += twiceArea;

            // Weighted by the angle the face spans at the vertex, the normal
            // no longer depends on how a flat region is split into triangles
            byAngle[corners[corner]] += unit * math::angle(next - at, prev - at);
        }
    }

    // Corners 0 and 1 are mirror images, yet by area corner 0 counts the base
    // twice and tilts down; by angle the two halves of the base add up to the
    // square's right angle at both, and they mirror each other
    for (std::size_t vertex = 0; vertex < positions.size(); ++vertex)
        std::println("vertex {}  by area {:6.3f}  by angle {:6.3f}", vertex,
                     math::normalize(byArea[vertex]), math::normalize(byAngle[vertex]));

    // Stretch the pyramid 3 times along x. A normal must stay perpendicular
    // to the surface: turned as a direction it leans off it; turned as a
    // normal, by the inverse transpose, it stays. The edges of a face, as
    // differences of points, are directions, and their cross product is a
    // normal, so each pipes by its kind with no marking
    const auto stretch = math::scale(3.F, 1.F, 1.F);
    const math::Triangle face{positions[0], positions[3], positions[4]};
    const auto corner = math::point(face.a);
    const auto base   = math::point(face.b) - corner;
    const auto toApex = math::point(face.c) - corner;
    const auto side   = math::normalize(math::cross(base, toApex)); // a Normal<float, 3>
    const Vec3 edge   = math::normalize(toApex | stretch);
    const Vec3 leaned = math::normalize(math::direction(side) | stretch);
    const Vec3 kept   = math::normalize(side | stretch);
    std::println("as a direction {:6.3f}, its dot with an edge {:.3f}", leaned,
                 math::dot(leaned, edge));
    std::println("as a normal    {:6.3f}, its dot with an edge {:.3f}", kept,
                 math::dot(kept, edge));

    // The normal of the stretched face itself, its corners moved as points,
    // agrees with the second
    const Vec3 rebuilt = math::triangle_normal(face | stretch);
    std::println("of the stretched face {:6.3f}", rebuilt);
}
