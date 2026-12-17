#[=======================================================================[.rst:
SlangShaders
------------

Compiles Slang shaders to SPIR-V at build time with ``slangc`` from the
vcpkg ``shader-slang`` port, and validates each result for Vulkan 1.4 with
``spirv-val`` from the ``spirv-tools[tools]`` port.

.. command:: aest_compile_shaders

  ::

    aest_compile_shaders(<target> SOURCES <file>... [OUTPUT_VAR <var>])

  Creates the custom target ``<target>``, built by ``all``, which compiles
  each ``.slang`` source into ``<stem>.spv`` in the current binary folder:
  every entry point of a source goes into one SPIR-V module, under its own
  name. ``slangc`` writes a depfile, so a source is rebuilt when a module it
  imports changes. ``spirv-val`` then checks the module, and invalid SPIR-V
  fails the build. ``OUTPUT_VAR`` receives the paths of the SPIR-V files.
#]=======================================================================]

include_guard(GLOBAL)

find_package(slang CONFIG REQUIRED)
find_program(AEST_SPIRV_VAL spirv-val
    PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/tools/spirv-tools"
    NO_DEFAULT_PATH
    REQUIRED)

# The SPIR-V version Vulkan 1.4 guarantees, and the environment to validate for.
set(AEST_SPIRV_PROFILE spirv_1_6)
set(AEST_SPIRV_TARGET_ENV vulkan1.4)

function(aest_compile_shaders target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "OUTPUT_VAR" "SOURCES")
    if(NOT arg_SOURCES)
        message(FATAL_ERROR "aest_compile_shaders(${target}): SOURCES is required")
    endif()

    set(outputs "")
    foreach(source IN LISTS arg_SOURCES)
        cmake_path(ABSOLUTE_PATH source OUTPUT_VARIABLE source_path)
        cmake_path(GET source STEM stem)
        set(output "${CMAKE_CURRENT_BINARY_DIR}/${stem}.spv")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${SLANGC_EXECUTABLE}" "${source_path}"
                -target spirv -profile ${AEST_SPIRV_PROFILE}
                -fvk-use-entrypoint-name
                -warnings-as-errors all
                -o "${output}"
                -depfile "${output}.d"
            COMMAND "${AEST_SPIRV_VAL}" --target-env ${AEST_SPIRV_TARGET_ENV} "${output}"
            MAIN_DEPENDENCY "${source_path}"
            DEPFILE "${output}.d"
            COMMENT "Compiling Slang shader ${source}"
            VERBATIM)
        list(APPEND outputs "${output}")
    endforeach()

    add_custom_target(${target} ALL DEPENDS ${outputs})
    if(arg_OUTPUT_VAR)
        set(${arg_OUTPUT_VAR} "${outputs}" PARENT_SCOPE)
    endif()
endfunction()
