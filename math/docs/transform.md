# Transforms {#math_transform}

The transform pipeline, the projections of view and clip space, and the
decomposition of a transform matrix.

## Transforms

Transforms form a pipeline that reads in the order it applies: `x | a | b`
applies `a`, then `b`.

```cpp
using namespace aest::math; // radians() takes a scalar, which brings no namespace

const Vec3 position{1.F, 0.F, 0.F};
const auto model  = rotate(radians(90.F), 0, 1, 0) | translate(0, 0, -5);
const Vec3 moved  = point(position) | model;        // turned, then moved
const Vec3 back   = point(moved) | inverse(model);  // exact, no 4x4 inverse
const Mat4 matrix = model.matrix();                 // one matrix for the GPU
```

A vector says what it stands for, since transforms treat each kind
differently. A plain `Vec3` in a pipeline does not compile, so the choice
is never silent:

| Kind | Translation | Rotation, scale | Shear, non-uniform scale |
|------|-------------|-----------------|--------------------------|
| @math{point} | moves it | applies | applies |
| @math{direction} | leaves it | applies | applies |
| @math{normal} | leaves it | applies | inverse transpose, not renormalized |

A `Vec4` (or a `Vec3` in 2D) passes through as homogeneous coordinates,
following its `w`. The kind is kept through a chain, so `point(p) | model`
is an aest::math::Point. Each kind derives from aest::math::Vector, so it
is a vector, with `x()`, `y()`, `z()`, swizzles and iteration, and works wherever
one does:

```cpp
const auto eye = Point{0.F, 0.F, 5.F} | model;    // a Point<float, 3>
const float height = eye.y();
const Vec3<float> copy{eye};
const Point<double, 3> origin{0, 0, 0};           // the vector constructors
const auto up = Direction{wide.xyz()};            // from a vector or a swizzle
```

A kind deduces its type from its components, as `Vec3` does, or from a
vector or a swizzle, so a literal needs no @math{point}:
`Point{0.F, 0.F, 5.F}` is a `Point<float, 3>`.

Arithmetic keeps a kind where its result always has one, so that result
pipes by its kind with no marking: `(b - a) | model` moves the difference
of two points as a direction.

| Operation | Result |
|-----------|--------|
| point `-` point | Direction |
| point `+` direction, direction `+` point, point `-` direction, `+=`, `-=` | Point |
| direction `+` or `-` direction, `-` direction, `*` or `/` a scalar, and in place | Direction |
| `-` normal, normal `*` or `/` a scalar, and in place | Normal |
| @math{normalize} of a direction or a normal | The same kind |
| @math{cross} of two 3D directions | Normal |

The cross product is a normal because, moved as one, it stays perpendicular
to its two directions through any transform. Only its sign can differ: a
mirror image reverses the cross product of the mirrored directions, but not
the mirrored normal. Any other arithmetic on kinds, such as the sum of two
points, gives a plain vector, which no longer pipes, and a plain vector
becomes a kind only through @math{point}, @math{direction} or @math{normal},
or the explicit constructor. A 3D kind is never read as 2D homogeneous
coordinates, though it is a `Vec3`. The kinds exist in any dimension, as the
parts of shapes do, with the same arithmetic; only 2D and 3D ones pipe, and
a 4D kind is never read as 3D homogeneous coordinates.

Rays, lines, segments, planes and triangles pipe too, each part by its
kind: `ray | model` moves the origin as a point and the direction as a
direction, so the moved ray passes through the moved points of the ray at
the same parameters. A plane moves its normal as a normal and keeps the
moved points of the plane on it; a triangle moves its corners. Spheres do
not pipe, since a scale that differs along the axes makes an ellipsoid, and
shapes pipe through affine matrices only: a projection divides their
points by `w` but not their directions.

```cpp
const Ray<float> world = Ray<float>{eye, ahead} | inverse(view);
const Plane<float> wall = Plane<float>::through(corner, facing) | model;
```

| Stage | Built by | `constexpr` |
|-------|----------|-------------|
| aest::math::Translation | @math{translate}, 2D or 3D | Yes |
| aest::math::Scaling | @math{scale}, per axis | Yes |
| aest::math::Rotation | rotate(angle) in 2D, rotate(angle, axis) in 3D; rotate(from, to), the shortest turn of one direction onto another | No: sin and cos, or a square root |
| aest::math::Affine | @math{shear} in 2D or 3D, about a point that stays in place; affine(m) for a matrix known to be affine | Yes |
| aest::math::Affine | flatten(normal), projecting onto the line or plane through the origin across it; mirror(normal), reflecting across it | No: normalizes |
| aest::math::Homogeneous | any matrix in a chain, such as a projection: points divide by `w` | Yes |
| aest::math::Chain | `a \| b` | As its stages |
| The inverse of any of them | inverse(stage): `point(p) \| inverse(model)` | As its stages |

@math{translate}, @math{scale}, the 3D @math{rotate}, the 2D @math{shear},
@math{flatten} and @math{mirror} also take the components of their vectors:
`translate(0, 0, radius)`, `scale(2, 1, 1)`, `rotate(angle, 0, 1, 0)`,
`shear(px, py, lambdaX, lambdaY)`, `mirror(0, 1, 0)`. Their element type is
`float`, or `double` when a component is one; name it for another,
`translate<std::int32_t>(1, 2, 3)` for an integer stage. @math{rotate} takes
the type of its angle.

A chain keeps each stage, so it applies, inverts and folds each by its own
rule: @math{inverse} undoes the steps exactly, in reverse order, where
`inverse(m)` on a matrix takes the general inverse; `.matrix()` folds the
chain into one 3x3 or 4x4 matrix, and `.normal_matrix()` gives the matrix
for normals that shaders take. Matrices join chains on either side,
`point(p) | model | view | projection`, and two matrices chain into their
product, `view | projection == projection * view`.

A chain built once costs about what a matrix does per point, 15% more as the
stages run one after another; for many points, fold it once with
`.matrix()`. Build a rotation outside the loop: @math{rotate} pays sin and
cos.

rotate(from, to) needs no angle, so it pays no trigonometry: the dot and the
cross product of the two directions already hold the cosine and sine of the
angle. It stands a model built along one axis on a surface:

```cpp
const auto place = rotate(Direction{0.F, 1.F, 0.F}, triangle.normal()) | translate(hit);
```

Opposite directions have no single shortest turn; it takes a half turn
about an axis perpendicular to them.

@note `p | t == q` parses as `p | (t == q)`, which does not compile: write
`(p | t) == q`.

A stage of your own joins chains when it satisfies
aest::math::TransformStage: it names its `ValueType` and `DIMENSION`, and
moves a point, a direction, a normal and homogeneous coordinates. To be
inverted, it also provides `.inverse()`, which @math{inverse} calls; affine
stages fold faster when they also provide `.affine()` and `.after()`, as
aest::math::AffineStage describes.

The tags that choose the conventions of the projections live here too, and
@math{look_at} builds the view matrix of a camera at `eye` looking at
`center`.

## Projections

The projections take the conventions of view and clip space as template
arguments, the handedness then the depth range:

| Tag | Means | APIs |
|-----|-------|------|
| aest::math::RightHanded (default) | The camera looks down -z | OpenGL, Vulkan with GLM |
| aest::math::LeftHanded | The camera looks down +z | Direct3D |
| aest::math::ZeroToOne (default) | Depth 0 at the near plane, 1 at the far | Vulkan, Direct3D, Metal, WebGPU |
| aest::math::NegativeOneToOne | Depth -1 to 1 | OpenGL |
| aest::math::ReversedZ | Depth 1 at the near plane, 0 at the far | Any 0-to-1 API, with a float depth buffer |

```cpp
using namespace aest::math; // the projections take scalars

const Mat4 vulkan  = perspective(radians(60.F), 16.F / 9, 0.1F, 100);
const Mat4 opengl  = perspective<RightHanded, NegativeOneToOne>(radians(60.F), 16.F / 9, 0.1F, 100);
const Mat4 reverse = infinite_perspective<RightHanded, ReversedZ>(radians(60.F), 16.F / 9, 0.1F);
```

Reversed Z, with a greater-than depth test, spreads the precision of a
floating-point depth buffer evenly over the distance, and with
@math{infinite_perspective} it needs no far plane at all.

@note GLM defaults to depth -1 to 1, OpenGL's; aest defaults to 0 to 1.
Code ported from GLM for OpenGL wants `NegativeOneToOne`.

Where GLM spells the convention in the name, `perspectiveRH_NO`, aest
takes it as template arguments, `perspective<RightHanded, NegativeOneToOne>()`;
the defaults fill in what is left out. The planes are named `nearPlane` and `farPlane`, since `near`
and `far` are macros in `<windows.h>`. Scalars after the first convert to
its type: `ortho(0.F, 800, 600, 0)`.

| Function | Does | `constexpr` |
|----------|------|-------------|
| @math{ortho} | Orthographic box; with 4 arguments, 2D | Yes |
| @math{frustum} | Perspective from the edges of the near plane | Yes |
| @math{perspective}, @math{perspective_fov} | Symmetric perspective from the field of view | No |
| @math{infinite_perspective}, @math{tweaked_infinite_perspective} | Perspective without a far plane | No |
| @math{project}, @math{unproject} | Object space to window coordinates and back | Yes |
| @math{pick_matrix} | Restrict drawing to a region of the viewport | Yes |

`examples/camera.cpp` builds a model-view-projection matrix and projects a
point to the window and back.

## Decomposition

@math{decompose} takes a 4x4 transform apart into an
aest::math::Decomposition:
`perspective * translation * rotation * skew * scale`, applied right to
left, with the rotation as a quaternion and a negative scale for a mirror
image. It returns nothing for a singular matrix. `.matrix()` puts the parts
back together, so parts can change in between:

```cpp
if (auto parts = decompose(model))
{
    parts->rotation = slerp(parts->rotation, target, 0.5F);
    model           = parts->matrix();
}
```

The matrix comes back divided by its element (3, 3), the same transform in
homogeneous coordinates. For a transform with no skew or perspective, the
parts also make a pipeline: `scale(s) | rotation | translate(t)`.

`examples/gizmo.cpp` edits an object as an editor's gizmo does: the matrix
taken apart, its yaw changed through @math{euler_angles}, and put back
together. `examples/visual/gizmo.cpp`, built with
`-DAEST_BUILD_VISUAL_EXAMPLES=ON`, is the interactive version: drag a ring
to turn the object about a world axis, through @math{unproject},
@math{intersect} and @math{signed_angle}, and watch @math{decompose} read
the matrix back.
