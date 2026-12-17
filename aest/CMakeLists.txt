# Umbrella library: its only job is to re-export every library of the
# collection. Libraries not built in this tree (e.g. when building the `aest`
# vcpkg port) are found as installed packages instead. Its tier is 0, so the
# tier check refuses any library above the foundation tier, which never joins
# the umbrella (docs/architecture.md).
set(aest_deps "")
foreach(lib IN LISTS AEST_ALL_LIBS)
    if(NOT TARGET aest::${lib})
        find_package(aest-${lib} ${PROJECT_VERSION} CONFIG REQUIRED)
    endif()
    list(APPEND aest_deps aest::${lib})
endforeach()

aest_add_library(aest
    TIER 0
    MODULES src/aest.ixx
    DEPENDS ${aest_deps})
