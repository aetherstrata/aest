# Geometry {#math_geometry}

Intersections, closest points and cubic curves.

## Intersections

aest::math::Ray, aest::math::Line, aest::math::Segment, aest::math::Plane
and aest::math::Sphere are 3D by default, or 2D as `Ray<float, 2>`;
aest::math::Triangle is 3D. `Ray<float>`, `Plane<double>` and the like fix
the element type, and plain vectors build them, deducing it:
`Ray{origin, direction}`.

Each part is of the kind its role always has, in any dimension: origins,
ends, centers and corners are aest::math::Point, the directions of rays and
lines aest::math::Direction, the normal of a plane aest::math::Normal. So
`triangle.b - triangle.a` is a direction, and `ray.at(t)`,
@math{closest_point} and @math{unproject} return points, `triangle.normal()`
a normal, which pipe by their kind with no marking.
`Plane<float>::through(point, normal)` takes the point first.

A ray and a line are `origin + t * direction`, `t >= 0`
for a ray; the direction needs no unit length, and the parameters `t` the
functions return are distances only when it has one. A plane holds the
points `p` with `dot(normal, p) == distance`. Rays, lines, segments, planes and triangles move through the
transform pipeline, each part by its kind: `ray | model`
(see @ref math_transform).

```cpp
using namespace aest::math;

const Ray<float> ray{eye, ahead};
if (const auto hit = intersect(ray, Triangle<float>{a, b, c}))
    shade(ray.at(hit->distance), hit->barycentric);   // u and v weigh b and c
if (const auto t = intersect(ray, Sphere<float>{center, radius}))
    hits.push_back(*t);
```

| Function | Does | `constexpr` |
|----------|------|-------------|
| `intersect(ray, plane)`, `intersect(line, plane)` | The parameter `t` of the hit, or nothing | Yes |
| `intersect(ray, sphere)` | The first `t >= 0`, where it leaves when the ray starts inside | No |
| `intersect(line, sphere)` | aest::math::SphereHits: the `entry` and `exit` parameters | No |
| `intersect(ray, triangle)`, `intersect(line, triangle)` | aest::math::TriangleHit: the parameter and the barycentric coordinates, from either side | Yes |
| @math{closest_point} | The point of a line, ray, segment or plane nearest another | Yes |
| `triangle.normal()` | The unit normal, facing the side the corners turn counterclockwise from; `cross(b - a, c - a)` is the same normal, twice the area long, without the square root | No |

`examples/picking.cpp` casts the mouse into the scene against these shapes.
`examples/mesh_normals.cpp` builds smooth vertex normals from
`triangle.normal()`, weighted by area and by angle, and carries them through
a non-uniform scale with `normal(n)`.
Its interactive version, `examples/visual/mesh_normals.cpp`
(`-DAEST_BUILD_VISUAL_EXAMPLES=ON`), draws the normals and lets you split
the base the other way and stretch the mesh.

## Splines

Each cubic curve is a free function on scalars or vector-like values of
floating-point elements, and a small aggregate that keeps the control points:

```cpp
const Vec3 p = catmull_rom(p0, p1, p2, p3, t);  // from p1 at 0 to p2 at 1
constexpr CatmullRom path{p0, p1, p2, p3};      // CatmullRom<Vec3<float>>
const Vec3 q = path(0.5F);
const float h = hermite(0.F, 1.F, 1.F, 0.F, t);  // point, tangent, point, tangent
```

| Function | Type | Curve |
|----------|------|-------|
| @math{catmull_rom} | aest::math::CatmullRom | Through the middle two points, tangents from the neighbours |
| @math{hermite} | aest::math::Hermite | Between two points with given tangents |
| @math{bezier} | aest::math::Bezier | From the first point to the last, pulled toward the middle two |
| @math{cubic} | aest::math::Cubic | The polynomial `a t^3 + b t^2 + c t + d` |

All are `constexpr`. The types take floating-point scalars or
aest::math::Vector, as aest::math::PlainFloat describes; the functions also
take swizzles.

`examples/path.cpp` flies a camera along Catmull-Rom segments through
waypoints, turned by `Quat::look_toward()` to face where it heads.
Its interactive version, `examples/visual/path.cpp`
(`-DAEST_BUILD_VISUAL_EXAMPLES=ON`), lets you drag the waypoints and ride
along, and compares stepping each segment's `t` uniformly with moving at a
constant speed by arc length.
