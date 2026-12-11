#include <algorithm>
#include <array>
#include <limits>
#include <sstream>
#include <string>

#include "domkrat3d/core/error.hpp"
#include "vulkan_common.hpp"

namespace dk::vk {

void check(VkResult result, const char* what) {
    if (result != VK_SUCCESS) {
        std::ostringstream stream;
        stream << what << " failed with VkResult " << static_cast<int>(result);
        throw EngineError(ErrorCode::VulkanInitialization, stream.str());
    }
}

auto find_queue_families(VkPhysicalDevice physical, VkSurfaceKHR surface) -> QueueFamilies {
    std::uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());

    QueueFamilies result{};
    for (std::uint32_t index = 0; index < count; ++index) {
        if ((families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0U && !result.graphics.has_value()) {
            result.graphics = index;
        }
        if (surface != VK_NULL_HANDLE) {
            VkBool32 supported = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(physical, index, surface, &supported);
            if (supported == VK_TRUE && !result.present.has_value()) {
                result.present = index;
            }
        }
    }
    return result;
}

auto query_swapchain_support(VkPhysicalDevice physical, VkSurfaceKHR surface) -> SwapchainSupport {
    SwapchainSupport support{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &support.capabilities);

    std::uint32_t format_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &format_count, nullptr);
    support.formats.resize(format_count);
    if (format_count > 0U) {
        vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &format_count, support.formats.data());
    }

    std::uint32_t mode_count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &mode_count, nullptr);
    support.present_modes.resize(mode_count);
    if (mode_count > 0U) {
        vkGetPhysicalDeviceSurfacePresentModesKHR(physical, surface, &mode_count, support.present_modes.data());
    }
    return support;
}

auto choose_surface_format(const std::vector<VkSurfaceFormatKHR>& formats) -> VkSurfaceFormatKHR {
    if (formats.empty()) {
        return {VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    }
    for (const VkSurfaceFormatKHR& format : formats) {
        const bool good_format = format.format == VK_FORMAT_B8G8R8A8_UNORM ||
                                 format.format == VK_FORMAT_R8G8B8A8_UNORM;
        if (good_format && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return format;
        }
    }
    return formats.front();
}

auto choose_present_mode(const std::vector<VkPresentModeKHR>& modes, bool vsync) -> VkPresentModeKHR {
    if (vsync) {
        return VK_PRESENT_MODE_FIFO_KHR;
    }
    for (const VkPresentModeKHR mode : modes) {
        if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
            return mode;
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

auto choose_extent(const VkSurfaceCapabilitiesKHR& capabilities, std::uint32_t width, std::uint32_t height)
    -> VkExtent2D {
    if (capabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max()) {
        return capabilities.currentExtent;
    }
    const std::uint32_t safe_width = std::max(width, capabilities.minImageExtent.width);
    const std::uint32_t safe_height = std::max(height, capabilities.minImageExtent.height);
    return {std::min(safe_width, capabilities.maxImageExtent.width),
            std::min(safe_height, capabilities.maxImageExtent.height)};
}

auto find_depth_format(VkPhysicalDevice physical) -> VkFormat {
    const std::array<VkFormat, 3> candidates{VK_FORMAT_D32_SFLOAT,
                                             VK_FORMAT_D32_SFLOAT_S8_UINT,
                                             VK_FORMAT_D24_UNORM_S8_UINT};
    for (const VkFormat format : candidates) {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(physical, format, &properties);
        if ((properties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0U) {
            return format;
        }
    }
    return VK_FORMAT_D32_SFLOAT;
}

auto device_supports_extensions(VkPhysicalDevice physical, const std::vector<const char*>& extensions) -> bool {
    std::uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> available(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, available.data());
    for (const char* required : extensions) {
        bool found = false;
        for (const VkExtensionProperties& property : available) {
            if (std::string(property.extensionName) == required) {
                found = true;
                break;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

auto create_shader_module(VkDevice device, const std::uint32_t* words, std::size_t word_count) -> VkShaderModule {
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = word_count * sizeof(std::uint32_t);
    info.pCode = words;
    VkShaderModule module = VK_NULL_HANDLE;
    check(vkCreateShaderModule(device, &info, nullptr, &module), "vkCreateShaderModule");
    return module;
}

auto align_up(std::uint64_t value, std::uint64_t alignment) -> std::uint64_t {
    if (alignment == 0U) {
        return value;
    }
    return (value + alignment - 1U) / alignment * alignment;
}

auto debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                    VkDebugUtilsMessageTypeFlagsEXT type,
                    const VkDebugUtilsMessengerCallbackDataEXT* data,
                    void* user_data) -> VkBool32 {
    auto* logger = static_cast<Logger*>(user_data);
    if (logger == nullptr || data == nullptr) {
        return VK_FALSE;
    }
    LogLevel level = LogLevel::Debug;
    if (severity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        level = LogLevel::Error;
    } else if (severity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        level = LogLevel::Warning;
    } else if (severity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
        level = LogLevel::Info;
    }
    std::ostringstream stream;
    stream << "Vulkan ";
    switch (type) {
        case VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT:
            stream << "general";
            break;
        case VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT:
            stream << "validation";
            break;
        case VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT:
            stream << "performance";
            break;
        default:
            stream << "unknown";
            break;
    }
    stream << ": " << data->pMessage;
    logger->log(level, stream.str());
    return VK_FALSE;
}

}  // namespace dk::vk
