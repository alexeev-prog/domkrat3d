#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

#include "domkrat3d/core/log.hpp"

namespace dk::vk {

void check(VkResult result, const char* what);

struct QueueFamilies {
    std::optional<std::uint32_t> graphics;
    std::optional<std::uint32_t> present;

    [[nodiscard]] auto complete(bool needs_present) const noexcept -> bool {
        return graphics.has_value() && (!needs_present || present.has_value());
    }
};

struct SwapchainSupport {
    VkSurfaceCapabilitiesKHR capabilities{};
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> present_modes;
};

[[nodiscard]] auto find_queue_families(VkPhysicalDevice physical, VkSurfaceKHR surface) -> QueueFamilies;
[[nodiscard]] auto query_swapchain_support(VkPhysicalDevice physical, VkSurfaceKHR surface) -> SwapchainSupport;
[[nodiscard]] auto choose_surface_format(const std::vector<VkSurfaceFormatKHR>& formats) -> VkSurfaceFormatKHR;
[[nodiscard]] auto choose_present_mode(const std::vector<VkPresentModeKHR>& modes, bool vsync) -> VkPresentModeKHR;
[[nodiscard]] auto choose_extent(const VkSurfaceCapabilitiesKHR& capabilities, std::uint32_t width, std::uint32_t height)
    -> VkExtent2D;
[[nodiscard]] auto find_depth_format(VkPhysicalDevice physical) -> VkFormat;
[[nodiscard]] auto device_supports_extensions(VkPhysicalDevice physical,
                                              const std::vector<const char*>& extensions) -> bool;
[[nodiscard]] auto create_shader_module(VkDevice device, const std::uint32_t* words, std::size_t word_count)
    -> VkShaderModule;
[[nodiscard]] auto align_up(std::uint64_t value, std::uint64_t alignment) -> std::uint64_t;

[[nodiscard]] auto debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                  VkDebugUtilsMessageTypeFlagsEXT type,
                                  const VkDebugUtilsMessengerCallbackDataEXT* data,
                                  void* user_data) -> VkBool32;

}  // namespace dk::vk
