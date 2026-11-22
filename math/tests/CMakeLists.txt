aest_add_tests(math
    SOURCES Bitfield.test.cpp
        ClipSpace.test.cpp
        Common.test.cpp
        Constants.test.cpp
        Coordinates.test.cpp
        Decompose.test.cpp
        DualQuaternion.test.cpp
        Epsilon.test.cpp
        EulerAngles.test.cpp
        Exponential.test.cpp
        Format.test.cpp
        Geometric.test.cpp
        Glm.test.cpp
        Hash.test.cpp
        Integer.test.cpp
        Intersect.test.cpp
        Matrix.test.cpp
        MatrixFunctions.test.cpp
        Norms.test.cpp
        Noise.test.cpp
        Packing.test.cpp
        Projection.test.cpp
        Quaternion.test.cpp
        Random.test.cpp
        Reciprocal.test.cpp
        Relational.test.cpp
        RotationFunctions.test.cpp
        Round.test.cpp
        Shape.test.cpp
        Spline.test.cpp
        StructuredBinding.test.cpp
        Swizzle.test.cpp
        Transform.test.cpp
        Trigonometric.test.cpp
        Vector.test.cpp
)

# GLM is the reference implementation the parity tests compare against
if(AEST_BUILD_TESTS)
    find_package(glm CONFIG REQUIRED)
    target_link_libraries(aest_math_tests PRIVATE glm::glm)
endif()
