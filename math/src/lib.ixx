/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file lib.ixx
 * @brief Primary interface of `aest.math`, re-exporting its partitions.
 *
 * The partitions are grouped by the folder of `src/` they live in.
 */
export module aest.math;

// core/: vectors, matrices and what they are built on
export import :component_iterator;
export import :componentwise;
export import :constants;
export import :lattice_points;
export import :matrix;
export import :shape;
export import :storage;
export import :swizzle;
export import :swizzle_members;
export import :vector;

// functions/: functions on scalars, vectors and matrices
export import :bitfield;
export import :common;
export import :coordinates;
export import :epsilon;
export import :exponential;
export import :geometric;
export import :integer;
export import :matrix_functions;
export import :norms;
export import :packing;
export import :projection;
export import :reciprocal;
export import :relational;
export import :round;
export import :trigonometric;

// transform/: the transform pipeline, clip space and decomposition
export import :clip_space;
export import :conventions;
export import :decompose;
export import :kinds;
export import :stages;
export import :transform;

// rotation/: quaternions, dual quaternions and Euler angles
export import :dual_quaternion;
export import :euler_angles;
export import :quaternion;
export import :rotation_functions;

// geometry/: intersections and curves
export import :intersect;
export import :spline;

// procedural/: noise and random numbers
export import :noise;
export import :random;

// interop/: `std::formatter` and `std::hash`
export import :format;
export import :hash;
