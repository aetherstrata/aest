# Configure vcpkg before project() so CMake uses its toolchain during compiler
# and platform initialization.
#
# This selects the vcpkg checkout in this order:
# 1. Keep CMAKE_TOOLCHAIN_FILE if the caller has already set it.
# 2. Otherwise, use the checkout specified by the VCPKG_ROOT environment variable.
# 3. Otherwise, use the vcpkg submodule located in the vcpkg folder of this repository.
#
# The vcpkg toolchain automatically bootstraps the vcpkg executable when needed.

# On Windows, vcpkg runs `vcpkg z-applocal` after linking to copy runtime DLLs
# next to each executable. Ninja can run these post-build steps concurrently;
# if multiple targets share an output directory, their DLL copies may contend
# for the same files and fail due to file locking. Serialize the steps to avoid
# these race conditions.
set(X_VCPKG_APPLOCAL_DEPS_SERIALIZED ON CACHE BOOL
    "Serialize vcpkg's app-local DLL deployment (avoids races between links)")

if(DEFINED CMAKE_TOOLCHAIN_FILE)
    return()
endif()

if(DEFINED ENV{VCPKG_ROOT} AND NOT "$ENV{VCPKG_ROOT}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{VCPKG_ROOT}" _aest_vcpkg_root)
else()
    cmake_path(SET _aest_vcpkg_root NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../vcpkg")
endif()

set(_aest_vcpkg_toolchain "${_aest_vcpkg_root}/scripts/buildsystems/vcpkg.cmake")
if(NOT EXISTS "${_aest_vcpkg_toolchain}")
    message(FATAL_ERROR
        "vcpkg not found at '${_aest_vcpkg_root}'. "
        "Run `git submodule update --init` or point VCPKG_ROOT to a vcpkg checkout.")
endif()

set(CMAKE_TOOLCHAIN_FILE "${_aest_vcpkg_toolchain}" CACHE FILEPATH "vcpkg toolchain file")
unset(_aest_vcpkg_root)
unset(_aest_vcpkg_toolchain)
