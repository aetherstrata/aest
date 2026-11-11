aest_add_library(math
    MODULES src/lib.ixx
        src/Matrix.cppm
        src/MatrixFunctions.cppm
        src/Vector.cppm
)

add_subdirectory(tests)

aest_add_examples(math SOURCES examples/basic.cpp)
