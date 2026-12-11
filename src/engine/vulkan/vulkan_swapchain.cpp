#include <algorithm>
#include <array>

#include "domkrat3d/core/error.hpp"
#include "vulkan_swapchain.hpp"

namespace dk::vk {

VulkanSwapchain::VulkanSwapchain(VulkanDevice& device,
                                 std::uint32_t width,
                                 std::uint32_t height,
                                 bool vsync)
    : device_(device) {
    create(width, height, vsync);
}

VulkanSwapchain::~VulkanSwapchain() {
    device_.wait_idle();
    cleanup();
}

void VulkanSwapchain::recreate(std::uint32_t width, std::uint32_t height, bool vsync) {
    device_.wait_idle();
    cleanup();
    create(width, height, vsync);
}

void VulkanSwapchain::create(std::uint32_t width, std::uint32_t height, bool vsync) {
    const SwapchainSupport support = query_swapchain_support(device_.physical_device(), device_.surface());
    if (support.formats.empty() || support.present_modes.empty()) {
        throw EngineError(ErrorCode::SwapchainCreation, "swapchain support is incomplete");
    }

    const VkSurfaceFormatKHR surface_format = choose_surface_format(support.formats);
    const VkPresentModeKHR present_mode = choose_present_mode(support.present_modes, vsync);
    extent_ = choose_extent(support.capabilities, width, height);
    if (extent_.width == 0U || extent_.height == 0U) {
        extent_ = {1U, 1U};
    }
    format_ = surface_format.format;

    std::uint32_t image_count = support.capabilities.minImageCount + 1U;
    if (support.capabilities.maxImageCount > 0U && image_count > support.capabilities.maxImageCount) {
        image_count = support.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    create_info.surface = device_.surface();
    create_info.minImageCount = image_count;
    create_info.imageFormat = format_;
    create_info.imageColorSpace = surface_format.colorSpace;
    create_info.imageExtent = extent_;
    create_info.imageArrayLayers = 1U;
    create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    const std::array<std::uint32_t, 2> families{device_.graphics_family(), device_.present_family()};
    if (families[0] != families[1]) {
        create_info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        create_info.queueFamilyIndexCount = 2U;
        create_info.pQueueFamilyIndices = families.data();
    } else {
        create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }
    create_info.preTransform = support.capabilities.currentTransform;
    create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    create_info.presentMode = present_mode;
    create_info.clipped = VK_TRUE;
    create_info.oldSwapchain = VK_NULL_HANDLE;

    check(vkCreateSwapchainKHR(device_.device(), &create_info, nullptr, &swapchain_), "vkCreateSwapchainKHR");

    std::uint32_t actual_count = 0;
    vkGetSwapchainImagesKHR(device_.device(), swapchain_, &actual_count, nullptr);
    images_.resize(actual_count);
    vkGetSwapchainImagesKHR(device_.device(), swapchain_, &actual_count, images_.data());

    image_views_.resize(images_.size());
    for (std::size_t index = 0; index < images_.size(); ++index) {
        VkImageViewCreateInfo view_info{};
        view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view_info.image = images_[index];
        view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view_info.format = format_;
        view_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view_info.subresourceRange.baseMipLevel = 0U;
        view_info.subresourceRange.levelCount = 1U;
        view_info.subresourceRange.baseArrayLayer = 0U;
        view_info.subresourceRange.layerCount = 1U;
        check(vkCreateImageView(device_.device(), &view_info, nullptr, &image_views_[index]), "vkCreateImageView");
    }

    create_render_pass();
    create_framebuffers();
}

void VulkanSwapchain::create_render_pass() {
    VkAttachmentDescription color{};
    color.format = format_;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference color_ref{0U, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1U;
    subpass.pColorAttachments = &color_ref;

    std::array<VkSubpassDependency, 2> dependencies{};
    dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[0].dstSubpass = 0U;
    dependencies[0].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependencies[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependencies[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependencies[1].srcSubpass = 0U;
    dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependencies[1].dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
    dependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = 1U;
    info.pAttachments = &color;
    info.subpassCount = 1U;
    info.pSubpasses = &subpass;
    info.dependencyCount = static_cast<std::uint32_t>(dependencies.size());
    info.pDependencies = dependencies.data();
    check(vkCreateRenderPass(device_.device(), &info, nullptr, &render_pass_), "vkCreateRenderPass(swapchain)");
}

void VulkanSwapchain::create_framebuffers() {
    framebuffers_.resize(image_views_.size());
    for (std::size_t index = 0; index < image_views_.size(); ++index) {
        VkImageView attachment = image_views_[index];
        VkFramebufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        info.renderPass = render_pass_;
        info.attachmentCount = 1U;
        info.pAttachments = &attachment;
        info.width = extent_.width;
        info.height = extent_.height;
        info.layers = 1U;
        check(vkCreateFramebuffer(device_.device(), &info, nullptr, &framebuffers_[index]), "vkCreateFramebuffer");
    }
}

void VulkanSwapchain::cleanup() {
    for (const VkFramebuffer framebuffer : framebuffers_) {
        vkDestroyFramebuffer(device_.device(), framebuffer, nullptr);
    }
    framebuffers_.clear();
    if (render_pass_ != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device_.device(), render_pass_, nullptr);
        render_pass_ = VK_NULL_HANDLE;
    }
    for (const VkImageView view : image_views_) {
        vkDestroyImageView(device_.device(), view, nullptr);
    }
    image_views_.clear();
    images_.clear();
    if (swapchain_ != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(device_.device(), swapchain_, nullptr);
        swapchain_ = VK_NULL_HANDLE;
    }
}

}  // namespace dk::vk
