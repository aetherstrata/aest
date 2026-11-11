aest_add_library(math
    MODULES src/lib.ixx
        src/Matrix.cppm
        src/MatrixFunctions.cppm
        src/Swizzle.cppm
        src/Vector.cppm
        src/VectorTraits.cppm
)

# A PUBLIC definition: importers rebuild the module interface with it.
option(AEST_MATH_SWIZZLE_LETTERS "Name the swizzle indices X..W, R..A, S..Q in aest::math" OFF)
if(AEST_MATH_SWIZZLE_LETTERS)
    target_compile_definitions(aest_math PUBLIC AEST_MATH_SWIZZLE_LETTERS)
endif()

add_subdirectory(tests)

aest_add_examples(math SOURCES examples/basic.cpp)
