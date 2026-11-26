aest_add_tests(math
    SOURCES core/Constants.test.cpp
        core/LatticePoints.test.cpp
        core/Matrix.test.cpp
        core/Shape.test.cpp
        core/StructuredBinding.test.cpp
        core/Swizzle.test.cpp
        core/Vector.test.cpp
        functions/Bitfield.test.cpp
        functions/Common.test.cpp
        functions/Coordinates.test.cpp
        functions/Epsilon.test.cpp
        functions/Exponential.test.cpp
        functions/Geometric.test.cpp
        functions/Integer.test.cpp
        functions/MatrixFunctions.test.cpp
        functions/Norms.test.cpp
        functions/Packing.test.cpp
        functions/Projection.test.cpp
        functions/Reciprocal.test.cpp
        functions/Relational.test.cpp
        functions/Round.test.cpp
        functions/Trigonometric.test.cpp
        transform/ClipSpace.test.cpp
        transform/Decompose.test.cpp
        transform/Transform.test.cpp
        rotation/DualQuaternion.test.cpp
        rotation/EulerAngles.test.cpp
        rotation/Quaternion.test.cpp
        rotation/RotationFunctions.test.cpp
        geometry/Intersect.test.cpp
        geometry/Spline.test.cpp
        procedural/Noise.test.cpp
        procedural/Random.test.cpp
        interop/Format.test.cpp
        interop/Hash.test.cpp
        glm/Core.test.cpp
        glm/Functions.test.cpp
        glm/Geometry.test.cpp
        glm/Procedural.test.cpp
        glm/Rotation.test.cpp
        glm/Transform.test.cpp
)

# GLM is the reference implementation the parity tests compare against
if(AEST_BUILD_TESTS)
    find_package(glm CONFIG REQUIRED)
    target_link_libraries(aest_math_tests PRIVATE glm::glm)
endif()
