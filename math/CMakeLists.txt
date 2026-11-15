aest_add_library(math
    MODULES src/lib.ixx
        src/ClipSpace.cppm
        src/Common.cppm
        src/Constants.cppm
        src/Epsilon.cppm
        src/Exponential.cppm
        src/Geometric.cppm
        src/Matrix.cppm
        src/MatrixFunctions.cppm
        src/Quaternion.cppm
        src/Relational.cppm
        src/Swizzle.cppm
        src/Transform.cppm
        src/Trigonometric.cppm
        src/Vector.cppm
        src/VectorMembers.cppm
        src/VectorTraits.cppm
)

add_subdirectory(tests)
add_subdirectory(benchmarks)

aest_add_examples(math SOURCES examples/basic.cpp examples/camera.cpp examples/orbit.cpp)
