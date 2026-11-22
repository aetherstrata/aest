aest_add_library(math
    MODULES src/lib.ixx
        src/Bitfield.cppm
        src/ClipSpace.cppm
        src/Common.cppm
        src/Componentwise.cppm
        src/Conventions.cppm
        src/ComponentIterator.cppm
        src/Constants.cppm
        src/Coordinates.cppm
        src/Decompose.cppm
        src/DualQuaternion.cppm
        src/Epsilon.cppm
        src/EulerAngles.cppm
        src/Exponential.cppm
        src/Format.cppm
        src/Geometric.cppm
        src/Hash.cppm
        src/Integer.cppm
        src/Intersect.cppm
        src/Kinds.cppm
        src/Matrix.cppm
        src/Norms.cppm
        src/MatrixFunctions.cppm
        src/Noise.cppm
        src/Packing.cppm
        src/Projection.cppm
        src/Quaternion.cppm
        src/Random.cppm
        src/Reciprocal.cppm
        src/Relational.cppm
        src/RotationFunctions.cppm
        src/Round.cppm
        src/Shape.cppm
        src/Spline.cppm
        src/Stages.cppm
        src/Storage.cppm
        src/Swizzle.cppm
        src/SwizzleMembers.cppm
        src/Transform.cppm
        src/Trigonometric.cppm
        src/Vector.cppm
)

add_subdirectory(tests)
add_subdirectory(benchmarks)

aest_add_examples(math SOURCES examples/basic.cpp examples/camera.cpp examples/orbit.cpp)
