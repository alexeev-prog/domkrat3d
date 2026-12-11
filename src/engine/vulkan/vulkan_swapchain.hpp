#pragma once

#include <cstdint>
#include <vector>

#include <vulkan/vulkan.h>

#include "vulkan_common.hpp"
#include "vulkan_device.hpp"

namespace dk::vk {

class VulkanSwapchain {
  public:
    VulkanSwapchain(VulkanDevice& device, std::uint32_t width, std::uint32_t height, bool vsync);
    ~VulkanSwapchain();

    VulkanSwapchain(const VulkanSwapchain&) = delete;
    auto operator=(const VulkanSwapchain&) -> VulkanSwapchain& = delete;

    void recreate(std::uint32_t width, std::uint32_t height, bool vsync);

    [[nodiscard]] auto handle() const noexcept -> VkSwapchainKHR {
        return swapchain_;
    }
    [[nodiscard]] auto format() const noexcept -> VkFormat {
        return format_;
    }
    [[nodiscard]] auto extent() const noexcept -> VkExtent2D {
        return extent_;
    }
    [[nodiscard]] auto image_count() const noexcept -> std::uint32_t {
        return static_cast<std::uint32_t>(images_.size());
    }
    [[nodiscard]] auto images() const noexcept -> const std::vector<VkImage>& {
        return images_;
    }
    [[nodiscard]] auto render_pass() const noexcept -> VkRenderPass {
        return render_pass_;
    }
    [[nodiscard]] auto framebuffer(std::uint32_t index) const noexcept -> VkFramebuffer {
        return framebuffers_[index];
    }

  private:
    void create(std::uint32_t width, std::uint32_t height, bool vsync);
    void create_render_pass();
    void create_framebuffers();
    void cleanup();

    VulkanDevice& device_;
    VkSwapchainKHR swapchain_{VK_NULL_HANDLE};
    VkFormat format_{VK_FORMAT_UNDEFINED};
    VkExtent2D extent_{};
    std::vector<VkImage> images_;
    std::vector<VkImageView> image_views_;
    VkRenderPass render_pass_{VK_NULL_HANDLE};
    std::vector<VkFramebuffer> framebuffers_;
};

}  // namespace dk::vk
