# Rotations {#math_rotation}

Quaternions, dual quaternions, Euler angles, and the axis and angle of a
rotation.

The names follow one rule. A rotation is built from what describes it: the
free @math{rotate}() builds the @math{Rotation} stage, a matrix, and the
static `Quat<T>::from_axis_angle()`, `from_euler()`, `from_matrix()`,
`between()` and `look_toward()` build a quaternion. A rotation is taken
apart by @math{axis_angle}() and @math{euler_angles}(), which take a
quaternion, a 3x3 or 4x4 matrix, or a stage alike. @math{angle}() and
@math{signed_angle}() are only ever the angle between two vectors.

## Quaternions

@math{Quaternion} `<T>` is `w + xi + yj + zk`; a unit one is a rotation, and
`Quat<T>` is its alias. Like vectors and matrices it starts at zero, and
`Quat<float>::identity()` is the rotation that does nothing. The constructor
takes `w` first, as the notation writes it; the components are stored
`x, y, z, w`, as in GLM and glTF, so a quaternion copies to a GPU buffer as
a `vec4`.

```cpp
using namespace aest::math; // radians() takes a scalar, which brings no namespace

const auto swing        = Quat<float>::from_axis_angle(radians(90.F), Vec3{0.F, 1.F, 0.F});
const auto tilt         = Quat<float>::from_axis_angle(radians(-30.F), Vec3{1.F, 0.F, 0.F});
const Quat<float> both   = tilt | swing;                    // tilt, then swing: still a quaternion
const Vec3 moved         = point(p) | translate(t) | both;  // a rotation stage in any chain
const Vec3 turned        = both * v;                        // or rotate a vector directly
const Quat<float> middle = slerp(Quat<float>::identity(), both, 0.5F);
```

A quaternion is a transform stage, so it rotates points, directions and
normals in a pipeline, folds into `.matrix()`, and inverts with
@math{inverse}(). The product `a * b` applies `b` first; the pipe `a | b`
applies `a` first and gives the quaternion `b * a`. `q * v` rotates a vector
too.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `*`, `+`, `-`, `/`, `==` | Hamilton product, coefficient-wise sum, difference and scaling, exact comparison | Yes |
| @math{dot}(), @math{length2}(), @math{conjugate}(), @math{inverse}() | As for vectors; @math{inverse}() is `conjugate() / length2()` | Yes |
| @math{length}(), @math{normalize}() | @math{normalize}() of zero gives the identity, as in GLM | No |
| `.basis()`, `.matrix()` | The 3x3 rotation matrix; the 4x4 one | Yes |
| `Quat<float>::from_matrix(m)`, `Quat<float>::from_euler<1, 0, 2>(a, b, c)` | From a rotation matrix; from Euler angles in any order (see below) | No |
| `Quat<float>::from_axis_angle(a, axis)` | About an axis of any length | No |
| `Quat<float>::between(from, to)` | The shortest rotation from one direction to another, both of any length; rotate(from, to) is the same turn as a rotation stage | No |
| `Quat<float>::look_toward(d, up)` | Turns the forward axis, -z, or +z with `look_toward<LeftHanded>`, to a direction | No |
| @math{axis_angle}(), `euler_angles<1, 0, 2>(q)` | Take a rotation apart | No |
| @math{slerp}(), @math{nlerp}() | Interpolate along the shorter arc; @math{slerp}() also takes a spin count | No |
| @math{equal}(), @math{not_equal}() | Compare coefficient by coefficient, exactly or within a tolerance | Yes |

@math{slerp}() turns at constant speed; @math{nlerp}() is cheaper, as
smooth, and lands on the same ends and middle, but moves faster around the
middle. `examples/orbit.cpp` orbits a camera with @math{slerp}().

## Dual quaternions

@math{DualQuaternion} `<T>` is a rigid transform, a rotation then a
translation, as two quaternions: `real`, the rotation, and `dual`, half the
translation times the rotation, and `DualQuat<T>` is its alias. Like
quaternions it starts at zero, and `DualQuat<float>::identity()` does
nothing.

```cpp
const DualQuat<float> bone{rotation, translation};  // turns by rotation, then moves
const Vec3 moved = point(p) | bone;                 // == point(p) | rotation | translate(translation)
const DualQuat<float> both = parent * bone;         // bone first, as for quaternions
const DualQuat<float> skin = dlb<float>(bones, weights); // blend a vertex's bones
```

It is a transform stage: it turns and moves points, turns directions and
normals, folds into `.matrix()`, and inverts with @math{inverse}(). Blends
of dual quaternions stay rigid, where blended matrices shrink a joint, which
makes them the transform of dual quaternion skinning. `.columns()` gives the
2x4 matrix skinning shaders take, and the constructor from a `Mat2x4` reads
one back.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `*`, `+`, `-`, `/`, `==`, `\|` | Product (the right one applies first), part-wise sum, difference and scaling, exact comparison; `a \| b` is `b * a` | Yes |
| `dq * p` | Turns and moves a point, as `point(p) \| dq` | Yes |
| `.translation()`, `.columns()`, `.matrix()` | The translation; the 2x4 matrix of the parts; the 4x4 transform | Yes |
| @math{inverse}() | The transform that undoes it | Yes |
| `DualQuat<float>::from_matrix(m)` | From a 4x4 rotation and translation | No |
| @math{normalize}() | Both parts divided by the length of the real one | No |
| @math{nlerp}(), @math{dlb}() | Normalized blend of two, along the shorter arc; of many, with weights | No |

## Euler angles

An order of Euler angles is a list of axes, the index constants `X`, `Y`
and `Z` from `aest::math::letters`. The rotations turn about the
fixed world axes in the listed order, as the pipeline reads, so
`rotate<Y, X, Z>(a, b, c)` is `rotate(a, y) | rotate(b, x) | rotate(c, z)`.
The arguments follow the axes. The same orientation, turned about the
object's own axes instead, lists them in reverse.

```cpp
using namespace aest::math::letters;

const auto turn     = rotate<Y, X, Z>(yaw, pitch, roll);         // a Rotation stage
const Mat4 m        = turn.matrix();
const Quat<float> q = Quat<float>::from_euler<Y, X, Z>(yaw, pitch, roll);
const Vec3 back     = euler_angles<Y, X, Z>(m);                 // (yaw, pitch, roll); also from q
```

Any of the twelve orders of three axes works: the Tait-Bryan ones, three
different axes such as `<X, Y, Z>`, and the proper Euler ones, the first
axis again last, such as `<Z, X, Z>`. @math{rotate}() and `from_euler()`
also take one or two axes. @math{EulerOrder} rejects a list with an axis
next to itself. @math{euler_angles}() returns the middle angle in [-pi/2,
pi/2] for Tait-Bryan orders and in [0, pi] for proper ones; in gimbal lock,
where the first and last axes line up, only their sum is fixed.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `rotate<A, B, C>(a, b, c)` | The rotation stage of Euler angles | No |
| `Quat<float>::from_euler<A, B, C>(a, b, c)` | The same rotation as a quaternion | No |
| `euler_angles<A, B, C>(r)` | The angles of a 3x3 or 4x4 matrix, a rotation stage or a quaternion | No |

## Axis and angle

@math{axis_angle}() returns an @math{AxisAngle}, the unit axis and the
angle, which unpacks as `const auto [axis, angle] = axis_angle(q);`. Of the
two pairs that give each rotation, it picks the angle from 0 to pi: a larger
turn comes back as the smaller one about the opposite axis, and the identity
as +z and 0.

| Function | Does | `constexpr` |
|----------|------|-------------|
| @math{axis_angle}() | The axis and the angle, 0 to pi, of a quaternion, a 3x3 or 4x4 rotation matrix, or a rotation stage | No |
| @math{interpolate}() | Between two rigid 4x4 transforms: @math{slerp}() and a linear translation | No |
