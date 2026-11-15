aest_add_tests(math
    SOURCES ClipSpace.test.cpp
        Common.test.cpp
        Constants.test.cpp
        Epsilon.test.cpp
        Exponential.test.cpp
        Geometric.test.cpp
        Glm.test.cpp
        Matrix.test.cpp
        MatrixFunctions.test.cpp
        Quaternion.test.cpp
        Relational.test.cpp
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
