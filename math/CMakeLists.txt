aest_add_library(math
    MODULES src/lib.ixx
        src/Common.cppm
        src/Constants.cppm
        src/Exponential.cppm
        src/Matrix.cppm
        src/MatrixFunctions.cppm
        src/Swizzle.cppm
        src/Trigonometric.cppm
        src/Vector.cppm
        src/VectorTraits.cppm
)

add_subdirectory(tests)
add_subdirectory(benchmarks)

aest_add_examples(math SOURCES examples/basic.cpp)
