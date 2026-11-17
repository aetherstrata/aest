aest_add_benchmarks(math
    SOURCES DualQuaternion.bench.cpp
        Functions.bench.cpp
        Geometry.bench.cpp
        Geometric.bench.cpp
        Matrix.bench.cpp
        Quaternion.bench.cpp
        Transform.bench.cpp
        Vector.bench.cpp
)

# Each benchmark runs once on aest and once on GLM, the reference
if(AEST_BUILD_BENCHMARKS)
    find_package(glm CONFIG REQUIRED)
    target_link_libraries(aest_math_benchmarks PRIVATE glm::glm)
endif()
