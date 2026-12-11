#pragma once

#include <cstdint>

#include <vulkan/vulkan.h>

#include "domkrat3d/core/log.hpp"
#include "vulkan_common.hpp"

namespace dk::vk {

class VulkanDevice {
  public:
    VulkanDevice(void* native_window, bool headless, bool validation, Logger& logger);
    ~VulkanDevice();

    VulkanDevice(const VulkanDevice&) = delete;
    auto operator=(const VulkanDevice&) -> VulkanDevice& = delete;

    [[nodiscard]] auto instance() const noexcept -> VkInstance {
        return instance_;
    }
    [[nodiscard]] auto surface() const noexcept -> VkSurfaceKHR {
        return surface_;
    }
    [[nodiscard]] auto physical_device() const noexcept -> VkPhysicalDevice {
        return physical_;
    }
    [[nodiscard]] auto device() const noexcept -> VkDevice {
        return device_;
    }
    [[nodiscard]] auto graphics_queue() const noexcept -> VkQueue {
        return graphics_queue_;
    }
    [[nodiscard]] auto present_queue() const noexcept -> VkQueue {
        return present_queue_;
    }
    [[nodiscard]] auto graphics_family() const noexcept -> std::uint32_t {
        return graphics_family_;
    }
    [[nodiscard]] auto present_family() const noexcept -> std::uint32_t {
        return present_family_;
    }
    [[nodiscard]] auto command_pool() const noexcept -> VkCommandPool {
        return command_pool_;
    }
    [[nodiscard]] auto headless() const noexcept -> bool {
        return headless_;
    }
    [[nodiscard]] auto window_handle() const noexcept -> void* {
        return window_;
    }

    void wait_idle() const;

  private:
    void create_instance();
    void setup_debug_messenger();
    void create_surface();
    void pick_physical_device();
    void create_device();
    void create_command_pool();
    void destroy();

    void* window_{nullptr};
    bool headless_{false};
    bool validation_requested_{false};
    bool validation_enabled_{false};
    Logger& logger_;

    VkInstance instance_{VK_NULL_HANDLE};
    VkDebugUtilsMessengerEXT debug_messenger_{VK_NULL_HANDLE};
    VkSurfaceKHR surface_{VK_NULL_HANDLE};
    VkPhysicalDevice physical_{VK_NULL_HANDLE};
    VkDevice device_{VK_NULL_HANDLE};
    VkQueue graphics_queue_{VK_NULL_HANDLE};
    VkQueue present_queue_{VK_NULL_HANDLE};
    std::uint32_t graphics_family_{0};
    std::uint32_t present_family_{0};
    VkCommandPool command_pool_{VK_NULL_HANDLE};
};

}  // namespace dk::vk
