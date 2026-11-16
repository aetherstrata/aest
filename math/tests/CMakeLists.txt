aest_add_tests(math
    SOURCES Bitfield.test.cpp
        ClipSpace.test.cpp
        Common.test.cpp
        Constants.test.cpp
        Epsilon.test.cpp
        Exponential.test.cpp
        Geometric.test.cpp
        Glm.test.cpp
        Hash.test.cpp
        Integer.test.cpp
        Matrix.test.cpp
        MatrixFunctions.test.cpp
        Noise.test.cpp
        Packing.test.cpp
        Quaternion.test.cpp
        Random.test.cpp
        Reciprocal.test.cpp
        Relational.test.cpp
        Round.test.cpp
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
