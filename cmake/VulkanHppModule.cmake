#[=======================================================================[.rst:
VulkanHppModule
---------------

Builds the Vulkan-Hpp named module, ``import vulkan;``, from the
``vulkan.cppm`` that Vulkan-Headers installs, as the internal static target
``aest_vulkan_hpp``.

The module is configured once for every importer, as
``docs/architecture.md`` requires:

* ``VULKAN_HPP_NO_EXCEPTIONS`` and ``VULKAN_HPP_USE_STD_EXPECTED``: calls
  return ``std::expected<T, vk::Result>`` instead of throwing.
* ``VULKAN_HPP_NO_STRUCT_CONSTRUCTORS``: structs are aggregates, built with
  designated initializers (``vk::ApplicationInfo{.apiVersion = ...}``).
* ``VULKAN_HPP_ASSERT_ON_RESULT`` defined empty: a failed call returns its
  error instead of asserting first, which would stop debug builds on
  failures a caller can handle, such as a missing driver.
* ``VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1``: the dynamic dispatch loader opens
  the Vulkan loader at run time, so nothing links against it.
* ``VULKAN_HPP_CXX_MODULE_EXPERIMENTAL_WARNING``: silences the warning the
  module emits while upstream marks it experimental.

The definitions are ``PUBLIC``, so every unit that imports the module sees
the same macros. The target gets none of the project's warning flags: the
code is third-party.
#]=======================================================================]

include_guard(GLOBAL)

find_package(VulkanHeaders CONFIG REQUIRED)

get_target_property(_aest_vulkan_include_dirs Vulkan::Headers INTERFACE_INCLUDE_DIRECTORIES)
find_file(AEST_VULKAN_HPP_MODULE_SOURCE vulkan/vulkan.cppm
    PATHS ${_aest_vulkan_include_dirs}
    NO_DEFAULT_PATH
    REQUIRED)

add_library(aest_vulkan_hpp STATIC)
target_sources(aest_vulkan_hpp
    PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${_aest_vulkan_include_dirs}"
        FILES "${AEST_VULKAN_HPP_MODULE_SOURCE}")
target_compile_features(aest_vulkan_hpp PUBLIC ${_aest_cxx_standard})
target_compile_definitions(aest_vulkan_hpp PUBLIC
    VULKAN_HPP_NO_EXCEPTIONS
    VULKAN_HPP_USE_STD_EXPECTED
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
    VULKAN_HPP_ASSERT_ON_RESULT=
    VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
    VULKAN_HPP_CXX_MODULE_EXPERIMENTAL_WARNING)
target_link_libraries(aest_vulkan_hpp PUBLIC Vulkan::Headers ${CMAKE_DL_LIBS})
