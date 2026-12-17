aest_add_library(math
    TIER 0
    MODULES src/lib.ixx
        src/core/ComponentIterator.cppm
        src/core/Componentwise.cppm
        src/core/Constants.cppm
        src/core/LatticePoints.cppm
        src/core/Matrix.cppm
        src/core/Shape.cppm
        src/core/Storage.cppm
        src/core/Swizzle.cppm
        src/core/SwizzleMembers.cppm
        src/core/Vector.cppm
        src/functions/Bitfield.cppm
        src/functions/Common.cppm
        src/functions/Coordinates.cppm
        src/functions/Epsilon.cppm
        src/functions/Exponential.cppm
        src/functions/Geometric.cppm
        src/functions/Integer.cppm
        src/functions/MatrixFunctions.cppm
        src/functions/Norms.cppm
        src/functions/Packing.cppm
        src/functions/Projection.cppm
        src/functions/Relational.cppm
        src/functions/Round.cppm
        src/functions/Trigonometric.cppm
        src/transform/ClipSpace.cppm
        src/transform/Conventions.cppm
        src/transform/Decompose.cppm
        src/transform/Kinds.cppm
        src/transform/Stages.cppm
        src/transform/Transform.cppm
        src/rotation/DualQuaternion.cppm
        src/rotation/EulerAngles.cppm
        src/rotation/Quaternion.cppm
        src/rotation/RotationFunctions.cppm
        src/geometry/Intersect.cppm
        src/geometry/Spline.cppm
        src/procedural/Noise.cppm
        src/procedural/Random.cppm
        src/interop/Format.cppm
        src/interop/Hash.cppm
)

add_subdirectory(tests)
add_subdirectory(benchmarks)

aest_add_examples(math
    SOURCES examples/basic.cpp
        examples/camera.cpp
        examples/gizmo.cpp
        examples/mesh_normals.cpp
        examples/morton.cpp
        examples/orbit.cpp
        examples/path.cpp
        examples/picking.cpp
        examples/shading.cpp
        examples/skinning.cpp
        examples/spatial_hash.cpp
        examples/terrain.cpp
        examples/vertex_packing.cpp
)

aest_add_visual_examples(math
    SOURCES examples/visual/gizmo.cpp
        examples/visual/mesh_normals.cpp
        examples/visual/morton.cpp
        examples/visual/path.cpp
        examples/visual/terrain.cpp
)
