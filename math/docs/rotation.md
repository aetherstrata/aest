# Rotations {#math_rotation}

Quaternions, dual quaternions, Euler angles and the rotation between two
directions.

## Quaternions

aest::math::Quaternion `<T>` is `w + xi + yj + zk`; a unit one is a
rotation, and `Quat<T>` is its alias. Like vectors and matrices it starts at zero, and
`Quat<float>::identity()` is the rotation that does nothing. The constructor takes
`w` first, as the notation writes it; the components are stored `x, y, z, w`,
as in GLM and glTF, so a quaternion copies to a GPU buffer as a `vec4`.

```cpp
using namespace aest::math; // radians() takes a scalar, which brings no namespace

const Quat<float> swing  = angle_axis(radians(90.f), Vec3<float>{0, 1, 0});
const Quat<float> tilt   = angle_axis(radians(-30.f), Vec3<float>{1, 0, 0});
const Quat<float> both   = tilt | swing;                    // tilt, then swing: still a quaternion
const Vec3 moved         = point(p) | translate(t) | both;  // a rotation stage in any chain
const Vec3 turned        = both * v;                        // or rotate a vector directly
const Quat<float> middle = slerp(Quat<float>::identity(), both, 0.5f);
```

A quaternion is a transform stage, so it rotates points, directions and
normals in a pipeline, folds into `.matrix()`, and inverts with inverse().
The product `a * b` applies `b` first; the pipe `a | b` applies `a` first
and gives the quaternion `b * a`. `q * v` rotates a vector too.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `*`, `+`, `-`, `/`, `==` | Hamilton product, coefficient-wise sum, difference and scaling, exact comparison | Yes |
| dot(), length2(), conjugate(), inverse() | As for vectors; inverse() is `conjugate() / length2()` | Yes |
| length(), normalize() | normalize() of zero gives the identity, as in GLM | No |
| `.basis()`, `.matrix()` | The 3x3 rotation matrix; the 4x4 one | Yes |
| `Quat<float>::from_matrix(m)`, `Quat<float>::from_euler<1, 0, 2>(a, b, c)` | From a rotation matrix; from Euler angles in any order (see below) | No |
| angle_axis(), look_rotation() | About an axis of any length; turning the forward axis to a direction | No |
| angle(), axis(), `euler_angles<1, 0, 2>(q)`, pitch(), yaw(), roll() | Take a rotation apart | No |
| slerp(), nlerp() | Interpolate along the shorter arc; slerp() also takes a spin count | No |
| equal(), not_equal() | Compare coefficient by coefficient, exactly or within a tolerance | Yes |

slerp() turns at constant speed; nlerp() is cheaper, as smooth, and lands
on the same ends and middle, but moves faster around the middle.
`examples/orbit.cpp` orbits a camera with slerp().

## Dual quaternions

aest::math::DualQuaternion `<T>` is a rigid transform, a rotation then a
translation, as two quaternions: `real`, the rotation, and `dual`, half the
translation times the rotation, and `DualQuat<T>` is its alias. Like quaternions it starts
at zero, and `DualQuat<float>::identity()` does nothing.

```cpp
const DualQuat<float> bone{rotation, translation};  // turns by rotation, then moves
const Vec3 moved = point(p) | bone;                 // == point(p) | rotation | translate(translation)
const DualQuat<float> both = parent * bone;         // bone first, as for quaternions
const DualQuat<float> skin = dlb<float>(bones, weights); // blend a vertex's bones
```

It is a transform stage: it turns and moves points, turns directions and
normals, folds into `.matrix()`, and inverts with inverse(). Blends of
dual quaternions stay rigid, where blended matrices shrink a joint, which
makes them the transform of dual quaternion skinning. `.columns()` gives the
2x4 matrix skinning shaders take, and the constructor from a `Mat2x4`
reads one back.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `*`, `+`, `-`, `/`, `==`, `\|` | Product (the right one applies first), part-wise sum, difference and scaling, exact comparison; `a \| b` is `b * a` | Yes |
| `dq * p` | Turns and moves a point, as `point(p) \| dq` | Yes |
| `.translation()`, `.columns()`, `.matrix()` | The translation; the 2x4 matrix of the parts; the 4x4 transform | Yes |
| inverse() | The transform that undoes it | Yes |
| `DualQuat<float>::from_matrix(m)` | From a 4x4 rotation and translation | No |
| normalize() | Both parts divided by the length of the real one | No |
| nlerp(), dlb() | Normalized blend of two, along the shorter arc; of many, with weights | No |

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
axis again last, such as `<Z, X, Z>`. rotate() and `from_euler()` also take
one or two axes. aest::math::EulerOrder rejects a list with an axis next to
itself. euler_angles() returns the middle angle in [-pi/2, pi/2] for
Tait-Bryan orders and in [0, pi] for proper ones; in gimbal lock, where the
first and last axes line up, only their sum is fixed.

| Function | Does | `constexpr` |
|----------|------|-------------|
| `rotate<A, B, C>(a, b, c)` | The rotation stage of Euler angles | No |
| `Quat<float>::from_euler<A, B, C>(a, b, c)` | The same rotation as a quaternion | No |
| `euler_angles<A, B, C>(m)` | The angles of a 3x3 or 4x4 matrix or a quaternion | No |

## Rotations between directions

Unlike GLM, these take vectors of any length. The rotations are
quaternions, unlike the aest::math::Rotation stage that rotate() builds.

| Function | Does | `constexpr` |
|----------|------|-------------|
| rotation_between() | The shortest rotation from one direction to another, a quaternion | No |
| axis_angle() | The axis and the angle, 0 to pi, of a rotation matrix | No |
| interpolate() | Between two rigid 4x4 transforms: slerp() and a linear translation | No |
