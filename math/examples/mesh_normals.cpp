/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file mesh_normals.cpp
 * @brief Computes smooth vertex normals using area and angle weighting, then
 *        demonstrates how normals must be transformed under non-uniform scaling,
 *        as a mesh importer or a modeling tool does.
 */

import std;
import aest.math;

int main()
{
    namespace math = aest::math;

    // A square pyramid: the four corners of its base, then the apex
    const std::array positions{math::Vec3{-1.F, 0.F, -1.F}, math::Vec3{1.F, 0.F, -1.F},
                               math::Vec3{1.F, 0.F, 1.F}, math::Vec3{-1.F, 0.F, 1.F},
                               math::Vec3{0.F, 2.F, 0.F}};

    // Each triangle's vertices are ordered counterclockwise when viewed from outside
    // so its normal points outwards
    const std::array<std::array<std::size_t, 3>, 6> triangles{{
        {0, 3, 4},
        {3, 2, 4},
        {2, 1, 4},
        {1, 0, 4}, // the sides
        {0, 1, 2},
        {0, 2, 3}, // the base, facing down
    }};

    // Each vertex sums the normals of the faces around it
    std::array<math::Vec3<float>, positions.size()> byArea{};
    std::array<math::Vec3<float>, positions.size()> byAngle{};

    for (const std::array<std::size_t, 3>& corners : triangles)
    {
        const math::Triangle face{positions[corners[0]], positions[corners[1]],
                                  positions[corners[2]]};

        // The cross product points along the face normal and has magnitude
        // equal to twice its area. Accumulating it therefore weights each
        // face normal proportionally to its area.
        const math::Vec3 twiceArea = math::cross(face.b - face.a, face.c - face.a);
        const math::Vec3 unit      = face.normal();

        for (std::size_t corner = 0; corner < 3; ++corner)
        {
            // The two edges meeting at this corner, directed towards the
            // next and previous vertices of the triangle, respectively.
            const math::Vec3 at   = positions[corners[corner]];
            const math::Vec3 next = positions[corners[(corner + 1) % 3]];
            const math::Vec3 prev = positions[corners[(corner + 2) % 3]];

            // Area-weighted contribution
            // the cross product already includes the face area as its magnitude.
            byArea[corners[corner]] += twiceArea;

            // Angle-weighted contribution
            // give the face normal a weight equal to the interior angle of the triangle
            // at this corner. For coplanar regions, this makes the result independent of
            // how the region is subdivided into triangles.
            byAngle[corners[corner]] += unit * math::angle(next - at, prev - at);
        }
    }

    // Corners 0 and 1 are mirror images, yet by area corner 0 counts the base
    // twice and tilts down; by angle the two halves of the base add up to the
    // square's right angle at both, and they mirror each other
    for (std::size_t vertex = 0; vertex < positions.size(); ++vertex)
    {
        std::println("vertex {}  by area {:6.3f}  by angle {:6.3f}", vertex,
                     math::normalize(byArea[vertex]), math::normalize(byAngle[vertex]));
    }

    // Apply a non-uniform scale that stretches the pyramid along the x-axis.
    // Directions (such as edges) transform directly by the scaling matrix,
    // whereas normals must transform by its inverse transpose to remain
    // perpendicular to the transformed surface.
    const math::Scaling stretch = math::scale(3.F, 1.F, 1.F);

    // Use one of the original side faces to compare the two transformations.
    const math::Triangle face{positions[0], positions[3], positions[4]};

    // Two tangent vectors spanning the face:
    // one along its base edge and the other from the base vertex towards the apex
    const math::Direction base   = face.b - face.a;
    const math::Direction toApex = face.c - face.a;

    // The unit normal of the original face, perpendicular to both tangent vectors
    const math::Normal side = math::normalize(math::cross(base, toApex));

    // Transform an edge as a direction. This gives a reference tangent vector on the scaled face
    const math::Direction edge = math::normalize(toApex | stretch);

    // Deliberately treating the normal as a direction makes the scaling matrix
    // be applied directly to its components, rather than its inverse transpose.
    // This causes the resulting vector to lose its perpendicularity to the face.
    const math::Direction leaned = math::normalize(math::direction(side) | stretch);

    // Preserve the normal vector semantics so that the inverse transpose is applied,
    // keeping the transformed normal perpendicular to the transformed face.
    const math::Normal kept = math::normalize(side | stretch);

    std::println("as a direction {:6.3f}, its dot with an edge {:.3f}", leaned,
                 math::dot(leaned, edge));
    std::println("as a normal    {:6.3f}, its dot with an edge {:.3f}", kept,
                 math::dot(kept, edge));

    // As a final check, transform the triangle's vertices as points and recompute its
    // geometric normal. It should agree with the normal obtained by transforming the
    // original normal correctly.
    const math::Vec3 rebuilt = (face | stretch).normal();
    std::println("of the stretched face {:6.3f}", rebuilt);
}
