cmake_minimum_required(VERSION 4.5)

# Every library in libs/, in dependency order.
# Keep in sync with aest/src/aest.ixx and ports/aest/vcpkg.json.
set(AEST_ALL_LIBS math colors)

set(AEST_LIBS "${AEST_ALL_LIBS}" CACHE STRING "Libraries to build (subset of: ${AEST_ALL_LIBS})")
option(AEST_BUILD_META "Build the umbrella 'aest' module" ON)

# PROJECT_IS_TOP_LEVEL is only set by project(), but AEST_BUILD_TESTS must be
# known before it to select the vcpkg manifest features.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(aest_is_top_level ON)
else()
    set(aest_is_top_level OFF)
endif()

option(AEST_BUILD_TESTS "Build the unit tests" ${aest_is_top_level})
option(AEST_BUILD_EXAMPLES "Build the examples" OFF)
option(AEST_BUILD_BENCHMARKS "Build the performance benchmarks" OFF)
option(AEST_BUILD_VISUAL_EXAMPLES "Build the interactive examples (Dear ImGui, GLFW, OpenGL)" OFF)
option(AEST_BUILD_DOCS "Build the Doxygen documentation" OFF)
option(AEST_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(AEST_COVERAGE "Instrument libraries and tests for code coverage" OFF)
option(AEST_USE_VCPKG "Use vcpkg (VCPKG_ROOT or the vcpkg submodule) for dependencies" ON)

if(AEST_USE_VCPKG)
    include(cmake/VcpkgToolchain.cmake)
endif()

if(AEST_BUILD_TESTS)
    list(APPEND VCPKG_MANIFEST_FEATURES "tests")
endif()
if(AEST_BUILD_BENCHMARKS)
    list(APPEND VCPKG_MANIFEST_FEATURES "benchmarks")
endif()
if(AEST_BUILD_VISUAL_EXAMPLES)
    list(APPEND VCPKG_MANIFEST_FEATURES "visual-examples")
endif()

project(aest
    VERSION 0.1.0
    DESCRIPTION "Collection of C++ utility libraries"
    HOMEPAGE_URL "https://github.com/aetherstrata/aest"
    LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(AestLibrary)

if(AEST_BUILD_TESTS)
    enable_testing()
    find_package(Catch2 3 CONFIG REQUIRED)
    include(Catch)
endif()

if(AEST_BUILD_BENCHMARKS)
    find_package(benchmark CONFIG REQUIRED)
endif()

if(AEST_BUILD_VISUAL_EXAMPLES)
    find_package(imgui CONFIG REQUIRED)
    find_package(glfw3 CONFIG REQUIRED)
    find_package(OpenGL REQUIRED)
endif()

foreach(lib IN LISTS AEST_LIBS)
    if(NOT lib IN_LIST AEST_ALL_LIBS)
        message(FATAL_ERROR "Unknown aest library '${lib}' (known: ${AEST_ALL_LIBS})")
    endif()
    add_subdirectory(libs/${lib})
endforeach()

if(AEST_BUILD_META)
    add_subdirectory(aest)
endif()

if(AEST_BUILD_TESTS)
    add_subdirectory(tests/vulkan_module)
    add_subdirectory(tests/slang)
endif()

if(AEST_BUILD_DOCS)
    find_package(Doxygen REQUIRED)
    include(FetchContent)
    FetchContent_Declare(doxygen_awesome_css
        URL https://github.com/jothepro/doxygen-awesome-css/archive/refs/tags/v2.5.0.tar.gz
        URL_HASH SHA256=959b6e9369a0f5c7c0a9beba34b18a02bc5e788e68f6733975908f133a784dd5)
    FetchContent_MakeAvailable(doxygen_awesome_css)
    set(AEST_DOXYGEN_AWESOME_DIR "${doxygen_awesome_css_SOURCE_DIR}")
    set(AEST_DOXYGEN_INPUT "\"${CMAKE_CURRENT_SOURCE_DIR}/README.md\" \"${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.md\"")
    set(aest_doc_folders ${AEST_ALL_LIBS})
    list(TRANSFORM aest_doc_folders PREPEND "libs/")
    foreach(folder IN LISTS aest_doc_folders ITEMS aest)
        foreach(dir README.md src docs include)
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${folder}/${dir}")
                string(APPEND AEST_DOXYGEN_INPUT " \"${CMAKE_CURRENT_SOURCE_DIR}/${folder}/${dir}\"")
            endif()
        endforeach()
    endforeach()
    if(AEST_WARNINGS_AS_ERRORS)
        set(AEST_DOXYGEN_WARN_AS_ERROR FAIL_ON_WARNINGS)
    else()
        set(AEST_DOXYGEN_WARN_AS_ERROR NO)
    endif()
    configure_file(Doxyfile.in "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile" @ONLY)
    add_custom_target(aest_docs
        COMMAND Doxygen::doxygen "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating Doxygen documentation"
        VERBATIM)
endif()
