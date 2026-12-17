# Spike: builds the Vulkan-Hpp named module and creates an instance through it.
# Moves to libs/rhi/tests once aest.rhi exists.

include(VulkanHppModule)

add_executable(aest_vulkan_module_test main.cpp)
target_link_libraries(aest_vulkan_module_test PRIVATE aest_vulkan_hpp)
_aest_set_warnings(aest_vulkan_module_test)

add_test(NAME "vulkan module: create instance" COMMAND aest_vulkan_module_test)
# Machines without a Vulkan driver report the test as skipped.
set_tests_properties("vulkan module: create instance" PROPERTIES SKIP_RETURN_CODE 77)
