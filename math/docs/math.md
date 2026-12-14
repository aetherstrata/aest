# Math {#math}

`aest.math` provides GLSL-style vectors and matrices and the linear algebra
the other libraries build on, in the `aest::math` namespace. It follows
GLM's types and conventions, with the names in snake_case; @subpage math_glm
maps GLM names to aest ones. Everything that needs no `<cmath>` is
`constexpr`, so matrices can be derived at compile time.

## Topics

- @subpage math_core - vectors, swizzles, matrices, their memory layout and
  the constants.
- @subpage math_functions - the GLSL and GLM functions, packing, the matrix
  functions, angles, projections and norms.
- @subpage math_transform - the transform pipeline, the projections and
  decomposition.
- @subpage math_rotation - quaternions, dual quaternions, Euler angles and
  the rotation between two directions.
- @subpage math_geometry - intersections, closest points and splines.
- @subpage math_procedural - noise and random numbers.
- @subpage math_interop - `std::hash` and `std::formatter`.
