/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file main.cpp
 * @brief Spike: creates a Vulkan instance through `import vulkan;` and lists
 * the physical devices.
 *
 * Checks that the Vulkan-Hpp named module builds with the configuration
 * `docs/architecture.md` sets for the Vulkan backend: no exceptions, results
 * as `std::expected`, the dynamic dispatch loader. Exits with 77, which CTest
 * reports as skipped, when the machine has no Vulkan loader or driver.
 */

import std;
import vulkan;

namespace
{
/// Exit code CTest reports as a skipped test.
constexpr std::int32_t EXIT_SKIP = 77;

static_assert(std::is_same_v<decltype(std::declval<const vk::raii::Context&>().createInstance({})),
                             std::expected<vk::raii::Instance, vk::Result>>,
              "Vulkan-Hpp must return std::expected, as the Vulkan backend expects");
} // namespace

/**
 * @brief Creates a Vulkan 1.4 instance and prints each physical device.
 * @return 0 on success, 77 without a Vulkan loader or driver, 1 on any other failure.
 */
std::int32_t main()
{
    // Without the Vulkan loader, the context would dispatch through null
    // pointers: the loader-less build cannot report the failure itself.
    if (!vk::detail::DynamicLoader{}.success())
    {
        std::println(std::cerr, "no Vulkan loader");
        return EXIT_SKIP;
    }
    const vk::raii::Context context;

    const vk::ApplicationInfo appInfo{
        .pApplicationName = "aest vulkan module test",
        .apiVersion       = vk::ApiVersion14,
    };
    auto instance = context.createInstance({.pApplicationInfo = &appInfo});
    if (!instance)
    {
        std::println(std::cerr, "vkCreateInstance failed: {}", vk::to_string(instance.error()));
        return instance.error() == vk::Result::eErrorIncompatibleDriver ? EXIT_SKIP : 1;
    }

    auto devices = instance->enumeratePhysicalDevices();
    if (!devices)
    {
        std::println(std::cerr, "vkEnumeratePhysicalDevices failed: {}",
                     vk::to_string(devices.error()));
        return 1;
    }
    if (devices->empty())
    {
        std::println(std::cerr, "no Vulkan physical device");
        return EXIT_SKIP;
    }

    for (const auto& device : *devices)
    {
        const auto properties = device.getProperties();
        std::println("{} (Vulkan {}.{}.{})", properties.deviceName.data(),
                     vk::apiVersionMajor(properties.apiVersion),
                     vk::apiVersionMinor(properties.apiVersion),
                     vk::apiVersionPatch(properties.apiVersion));
    }
    return 0;
}
