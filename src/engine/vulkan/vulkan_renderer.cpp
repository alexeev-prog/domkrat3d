#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <vulkan/vulkan.h>

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/assets/texture.hpp"
#include "domkrat3d/core/error.hpp"
#include "domkrat3d/render/frame.hpp"
#include "domkrat3d/render/vulkan_renderer.hpp"
#include "domkrat3d/scene/culling.hpp"
#include "shaders_generated.hpp"
#include "vulkan_common.hpp"
#include "vulkan_device.hpp"
#include "vulkan_swapchain.hpp"

namespace dk {

namespace {

constexpr std::uint32_t kFramesInFlight = 2;
constexpr VkFormat kSceneColorFormat = VK_FORMAT_R8G8B8A8_UNORM;
constexpr VkFormat kHeadlessOutputFormat = VK_FORMAT_R8G8B8A8_UNORM;

struct UniformData {
    Mat4 view_proj;
    Mat4 inv_view_proj;
    Vec4 camera_pos;
    Vec4 fog_color;
    Vec4 fog_params;
    Vec4 ambient;
    Vec4 sun_dir;
    Vec4 sun_color;
    std::array<Vec4, 8> lights;
    std::array<Vec4, 8> light_colors;
    Vec4 misc;
    Vec4 misc2;
    Vec4 sky_zenith;
};

static_assert(sizeof(UniformData) == 528U, "UniformData must match the std140 layout");

struct ScenePush {
    Mat4 model;
    Vec4 tint;
    Vec4 params;
};

static_assert(sizeof(ScenePush) == 96U, "ScenePush must fit the push constant range");

struct PostPush {
    Vec4 params0;
    Vec4 params1;
    Vec4 params2;
    Vec4 params3;
    Vec4 params4;
    Vec4 params5;
    Vec4 params6;
};

struct BufferResource {
    VkBuffer buffer{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
};

struct ImageResource {
    VkImage image{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    VkImageView view{VK_NULL_HANDLE};
};

struct TextureResource {
    VkImage image{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    VkImageView view{VK_NULL_HANDLE};
    VkSampler sampler{VK_NULL_HANDLE};
    VkSampler sampler_linear{VK_NULL_HANDLE};
};

struct MeshResource {
    VkBuffer vertex_buffer{VK_NULL_HANDLE};
    VkDeviceMemory vertex_memory{VK_NULL_HANDLE};
    VkBuffer index_buffer{VK_NULL_HANDLE};
    VkDeviceMemory index_memory{VK_NULL_HANDLE};
    std::uint32_t index_count{0};
};

enum class InputKind { None, Mesh, Ui };

auto to_vec4(const Rgba& color) -> Vec4 {
    return {color.r, color.g, color.b, color.a};
}

auto find_shader(const char* name) -> const shaders::Module* {
    for (const shaders::Module& module : shaders::modules) {
        if (std::strcmp(module.name, name) == 0) {
            return &module;
        }
    }
    throw EngineError(ErrorCode::ShaderCompilation, std::string("missing embedded shader: ") + name);
}

auto find_memory_type(VkPhysicalDevice physical,
                      std::uint32_t type_filter,
                      VkMemoryPropertyFlags properties) -> std::uint32_t {
    VkPhysicalDeviceMemoryProperties memory_properties{};
    vkGetPhysicalDeviceMemoryProperties(physical, &memory_properties);
    for (std::uint32_t index = 0; index < memory_properties.memoryTypeCount; ++index) {
        if ((type_filter & (1U << index)) != 0U &&
            (memory_properties.memoryTypes[index].propertyFlags & properties) == properties) {
            return index;
        }
    }
    throw EngineError(ErrorCode::ResourceCreation, "no suitable Vulkan memory type");
}

void create_buffer(VkDevice device,
                   VkPhysicalDevice physical,
                   VkDeviceSize size,
                   VkBufferUsageFlags usage,
                   VkMemoryPropertyFlags properties,
                   BufferResource& resource) {
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = size;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vk::check(vkCreateBuffer(device, &info, nullptr, &resource.buffer), "vkCreateBuffer");

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device, resource.buffer, &requirements);
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.allocationSize = requirements.size;
    allocate.memoryTypeIndex = find_memory_type(physical, requirements.memoryTypeBits, properties);
    vk::check(vkAllocateMemory(device, &allocate, nullptr, &resource.memory), "vkAllocateMemory(buffer)");
    vk::check(vkBindBufferMemory(device, resource.buffer, resource.memory, 0), "vkBindBufferMemory");
}

void destroy_buffer(VkDevice device, BufferResource& resource) {
    if (resource.buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(device, resource.buffer, nullptr);
        resource.buffer = VK_NULL_HANDLE;
    }
    if (resource.memory != VK_NULL_HANDLE) {
        vkFreeMemory(device, resource.memory, nullptr);
        resource.memory = VK_NULL_HANDLE;
    }
}

void create_image(VkDevice device,
                  VkPhysicalDevice physical,
                  std::uint32_t width,
                  std::uint32_t height,
                  VkFormat format,
                  VkImageTiling tiling,
                  VkImageUsageFlags usage,
                  VkMemoryPropertyFlags properties,
                  ImageResource& resource) {
    VkImageCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.extent = {width, height, 1U};
    info.mipLevels = 1U;
    info.arrayLayers = 1U;
    info.format = format;
    info.tiling = tiling;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    info.usage = usage;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vk::check(vkCreateImage(device, &info, nullptr, &resource.image), "vkCreateImage");

    VkMemoryRequirements requirements{};
    vkGetImageMemoryRequirements(device, resource.image, &requirements);
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.allocationSize = requirements.size;
    allocate.memoryTypeIndex = find_memory_type(physical, requirements.memoryTypeBits, properties);
    vk::check(vkAllocateMemory(device, &allocate, nullptr, &resource.memory), "vkAllocateMemory(image)");
    vk::check(vkBindImageMemory(device, resource.image, resource.memory, 0), "vkBindImageMemory");
}

void destroy_image(VkDevice device, ImageResource& resource) {
    if (resource.view != VK_NULL_HANDLE) {
        vkDestroyImageView(device, resource.view, nullptr);
        resource.view = VK_NULL_HANDLE;
    }
    if (resource.image != VK_NULL_HANDLE) {
        vkDestroyImage(device, resource.image, nullptr);
        resource.image = VK_NULL_HANDLE;
    }
    if (resource.memory != VK_NULL_HANDLE) {
        vkFreeMemory(device, resource.memory, nullptr);
        resource.memory = VK_NULL_HANDLE;
    }
}

auto create_image_view(VkDevice device, VkImage image, VkFormat format, VkImageAspectFlags aspect) -> VkImageView {
    VkImageViewCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    info.image = image;
    info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    info.format = format;
    info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
    info.subresourceRange.aspectMask = aspect;
    info.subresourceRange.baseMipLevel = 0U;
    info.subresourceRange.levelCount = 1U;
    info.subresourceRange.baseArrayLayer = 0U;
    info.subresourceRange.layerCount = 1U;
    VkImageView view = VK_NULL_HANDLE;
    vk::check(vkCreateImageView(device, &info, nullptr, &view), "vkCreateImageView");
    return view;
}

auto create_sampler(VkDevice device, bool linear) -> VkSampler {
    VkSamplerCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    info.magFilter = linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    info.minFilter = linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.anisotropyEnable = VK_FALSE;
    info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    info.unnormalizedCoordinates = VK_FALSE;
    info.compareEnable = VK_FALSE;
    info.compareOp = VK_COMPARE_OP_ALWAYS;
    info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    info.maxLod = 0.0F;
    VkSampler sampler = VK_NULL_HANDLE;
    vk::check(vkCreateSampler(device, &info, nullptr, &sampler), "vkCreateSampler");
    return sampler;
}

}  // namespace

struct VulkanRenderer::Impl {
    Impl(void* native_window, Logger& logger);
    ~Impl();

    void initialize(const RendererConfig& config,
                    const MeshLibrary& library,
                    const TextureOverrides* overrides = nullptr);
    void shutdown();
    void resize(u32 width, u32 height);
    void render(Frame& frame);
    [[nodiscard]] auto capture(std::vector<u8>& rgba, u32& width, u32& height) const -> bool;

    [[nodiscard]] auto output_extent() const noexcept -> VkExtent2D;
    [[nodiscard]] auto output_pass() const noexcept -> VkRenderPass;
    [[nodiscard]] auto output_framebuffer(std::uint32_t image_index) const noexcept -> VkFramebuffer;

    void create_scene_render_pass();
    void create_descriptor_layouts();
    void create_descriptor_pool();
    void create_uniform_buffer();
    void create_textures();
    void create_scene_descriptors();
    void update_post_descriptor();
    void create_scene_pipelines();
    void create_post_pipeline();
    [[nodiscard]] auto build_pipeline(VkRenderPass pass,
                                      VkPipelineLayout layout,
                                      const char* vertex_shader,
                                      const char* fragment_shader,
                                      InputKind input,
                                      bool depth_test,
                                      bool depth_write,
                                      bool blend,
                                      bool cull) -> VkPipeline;
    void create_mesh_buffers(const MeshLibrary& library);
    void create_ui_buffer(std::uint32_t vertex_capacity);
    void ensure_ui_capacity(std::size_t vertex_count);
    void create_command_resources();
    void create_render_finished_semaphores();
    void destroy_render_finished_semaphores();
    void create_scene_target(std::uint32_t width, std::uint32_t height);
    void destroy_scene_target();
    void create_headless_output(std::uint32_t width, std::uint32_t height);
    void destroy_headless_output();
    void create_swapchain();
    void recreate_swapchain();
    void handle_pending_resize();
    void record_scene(VkCommandBuffer command, const Frame& frame, const DrawList& draw_list);
    void record_output(VkCommandBuffer command, const Frame& frame, std::uint32_t image_index);
    void update_uniforms(const Frame& frame);
    void copy_headless_output(VkCommandBuffer command);
    [[nodiscard]] auto begin_single_time() -> VkCommandBuffer;
    void end_single_time(VkCommandBuffer command);
    void transition_image(VkCommandBuffer command, VkImage image, VkImageLayout old_layout, VkImageLayout new_layout);
    [[nodiscard]] auto upload_to_device(const void* data, VkDeviceSize size, VkBufferUsageFlags usage)
        -> BufferResource;
    [[nodiscard]] auto create_texture(const TextureData& texture) -> TextureResource;
    void destroy_texture(TextureResource& texture);
    void destroy_meshes();

    void* window_{nullptr};
    Logger& logger_;
    RendererConfig config_{};
    bool headless_{false};
    bool initialized_{false};
    bool pending_resize_{false};
    u32 pending_width_{0};
    u32 pending_height_{0};

    std::unique_ptr<vk::VulkanDevice> device_;
    std::unique_ptr<vk::VulkanSwapchain> swapchain_;
    const MeshLibrary* library_{nullptr};
    const TextureOverrides* overrides_{nullptr};

    VkFormat scene_color_format_{kSceneColorFormat};
    VkFormat depth_format_{VK_FORMAT_D32_SFLOAT};
    VkFormat output_format_{VK_FORMAT_R8G8B8A8_UNORM};
    VkRenderPass scene_render_pass_{VK_NULL_HANDLE};
    VkRenderPass headless_output_pass_{VK_NULL_HANDLE};

    ImageResource scene_color_;
    ImageResource scene_depth_;
    VkFramebuffer scene_framebuffer_{VK_NULL_HANDLE};
    u32 scene_width_{0};
    u32 scene_height_{0};

    ImageResource headless_output_;
    VkFramebuffer headless_output_framebuffer_{VK_NULL_HANDLE};
    u32 output_width_{0};
    u32 output_height_{0};
    BufferResource readback_;
    void* readback_mapped_{nullptr};
    VkDeviceSize readback_size_{0};
    std::vector<u8> last_pixels_;
    bool has_capture_{false};

    VkDescriptorSetLayout scene_set_layout_{VK_NULL_HANDLE};
    VkDescriptorSetLayout post_set_layout_{VK_NULL_HANDLE};
    VkDescriptorPool descriptor_pool_{VK_NULL_HANDLE};
    std::array<VkDescriptorSet, kFramesInFlight> scene_sets_{};
    std::array<VkDescriptorSet, kFramesInFlight> font_sets_{};
    VkDescriptorSet post_set_{VK_NULL_HANDLE};
    VkDescriptorSet post_set_linear_{VK_NULL_HANDLE};

    VkPipelineLayout scene_pipeline_layout_{VK_NULL_HANDLE};
    VkPipelineLayout post_pipeline_layout_{VK_NULL_HANDLE};
    VkPipeline scene_pipeline_{VK_NULL_HANDLE};
    VkPipeline alpha_pipeline_{VK_NULL_HANDLE};
    VkPipeline sky_pipeline_{VK_NULL_HANDLE};
    VkPipeline ui_pipeline_{VK_NULL_HANDLE};
    VkPipeline post_pipeline_{VK_NULL_HANDLE};

    std::vector<MeshResource> meshes_;
    TextureResource atlas_;
    TextureResource font_;

    BufferResource uniform_buffer_;
    void* uniform_mapped_{nullptr};
    VkDeviceSize uniform_stride_{0};

    BufferResource ui_buffer_;
    void* ui_mapped_{nullptr};
    std::uint32_t ui_capacity_{0};

    std::array<VkCommandBuffer, kFramesInFlight> command_buffers_{};
    std::array<VkSemaphore, kFramesInFlight> image_available_{};
    std::vector<VkSemaphore> render_finished_;
    std::array<VkFence, kFramesInFlight> fences_{};
    std::uint32_t current_frame_{0};

    DrawList draw_list_;
};

VulkanRenderer::Impl::Impl(void* native_window, Logger& logger)
    : window_(native_window)
    , logger_(logger) {}

VulkanRenderer::Impl::~Impl() {
    shutdown();
}

void VulkanRenderer::Impl::initialize(const RendererConfig& config,
                                     const MeshLibrary& library,
                                     const TextureOverrides* overrides) {
    config_ = config;
    headless_ = config.headless;
    library_ = &library;
    overrides_ = overrides;

    try {
        device_ = std::make_unique<vk::VulkanDevice>(window_, headless_, config.validation, logger_);
        depth_format_ = vk::find_depth_format(device_->physical_device());
        scene_color_format_ = kSceneColorFormat;

        create_scene_render_pass();
        create_descriptor_layouts();
        create_descriptor_pool();
        create_uniform_buffer();
        create_textures();
        create_scene_descriptors();

        if (headless_) {
            create_headless_output(config.width, config.height);
        } else {
            create_swapchain();
        }

        create_scene_pipelines();
        create_post_pipeline();
        create_command_resources();
        create_mesh_buffers(library);
        create_ui_buffer(4096U);

        const f32 aspect = static_cast<f32>(config.width) / static_cast<f32>(std::max(config.height, 1U));
        const VirtualSize fallback = compute_virtual_size(aspect, config.virtual_height);
        const u32 virtual_width = config.virtual_width != 0U ? config.virtual_width : fallback.width;
        const u32 virtual_height = config.virtual_height != 0U ? config.virtual_height : fallback.height;
        create_scene_target(virtual_width, virtual_height);
        initialized_ = true;
    } catch (...) {
        shutdown();
        throw;
    }
}

void VulkanRenderer::Impl::shutdown() {
    if (!device_) {
        initialized_ = false;
        return;
    }
    device_->wait_idle();

    const VkDevice device = device_->device();
    if (post_pipeline_ != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, post_pipeline_, nullptr);
        post_pipeline_ = VK_NULL_HANDLE;
    }
    for (VkPipeline* pipeline : {&scene_pipeline_, &alpha_pipeline_, &sky_pipeline_, &ui_pipeline_}) {
        if (*pipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(device, *pipeline, nullptr);
            *pipeline = VK_NULL_HANDLE;
        }
    }
    if (scene_pipeline_layout_ != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, scene_pipeline_layout_, nullptr);
        scene_pipeline_layout_ = VK_NULL_HANDLE;
    }
    if (post_pipeline_layout_ != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, post_pipeline_layout_, nullptr);
        post_pipeline_layout_ = VK_NULL_HANDLE;
    }
    if (descriptor_pool_ != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(device, descriptor_pool_, nullptr);
        descriptor_pool_ = VK_NULL_HANDLE;
    }
    if (scene_set_layout_ != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(device, scene_set_layout_, nullptr);
        scene_set_layout_ = VK_NULL_HANDLE;
    }
    if (post_set_layout_ != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(device, post_set_layout_, nullptr);
        post_set_layout_ = VK_NULL_HANDLE;
    }

    for (VkFence& fence : fences_) {
        if (fence != VK_NULL_HANDLE) {
            vkDestroyFence(device, fence, nullptr);
            fence = VK_NULL_HANDLE;
        }
    }
    for (VkSemaphore& semaphore : image_available_) {
        if (semaphore != VK_NULL_HANDLE) {
            vkDestroySemaphore(device, semaphore, nullptr);
            semaphore = VK_NULL_HANDLE;
        }
    }
    destroy_render_finished_semaphores();

    destroy_meshes();
    destroy_texture(atlas_);
    destroy_texture(font_);

    if (uniform_mapped_ != nullptr) {
        vkUnmapMemory(device, uniform_buffer_.memory);
        uniform_mapped_ = nullptr;
    }
    destroy_buffer(device, uniform_buffer_);
    if (ui_mapped_ != nullptr) {
        vkUnmapMemory(device, ui_buffer_.memory);
        ui_mapped_ = nullptr;
    }
    destroy_buffer(device, ui_buffer_);
    if (readback_mapped_ != nullptr) {
        vkUnmapMemory(device, readback_.memory);
        readback_mapped_ = nullptr;
    }
    destroy_buffer(device, readback_);
    readback_size_ = 0;

    destroy_scene_target();
    destroy_headless_output();
    swapchain_.reset();

    if (scene_render_pass_ != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device, scene_render_pass_, nullptr);
        scene_render_pass_ = VK_NULL_HANDLE;
    }

    device_.reset();
    initialized_ = false;
    library_ = nullptr;
}

void VulkanRenderer::Impl::resize(u32 width, u32 height) {
    if (width == 0U || height == 0U || (width == config_.width && height == config_.height)) {
        return;
    }
    config_.width = width;
    config_.height = height;
    pending_width_ = width;
    pending_height_ = height;
    pending_resize_ = true;
}

void VulkanRenderer::Impl::handle_pending_resize() {
    if (!pending_resize_) {
        return;
    }
    pending_resize_ = false;
    if (pending_width_ == 0U || pending_height_ == 0U || !device_) {
        return;
    }
    device_->wait_idle();
    if (headless_) {
        create_headless_output(pending_width_, pending_height_);
        create_post_pipeline();
    } else if (swapchain_) {
        destroy_render_finished_semaphores();
        swapchain_->recreate(pending_width_, pending_height_, config_.vsync);
        output_format_ = swapchain_->format();
        create_render_finished_semaphores();
        create_post_pipeline();
    }
}

auto VulkanRenderer::Impl::output_extent() const noexcept -> VkExtent2D {
    if (headless_) {
        return {output_width_, output_height_};
    }
    return swapchain_ ? swapchain_->extent() : VkExtent2D{0U, 0U};
}

auto VulkanRenderer::Impl::output_pass() const noexcept -> VkRenderPass {
    if (headless_) {
        return headless_output_pass_;
    }
    return swapchain_ ? swapchain_->render_pass() : VK_NULL_HANDLE;
}

auto VulkanRenderer::Impl::output_framebuffer(std::uint32_t image_index) const noexcept -> VkFramebuffer {
    if (headless_) {
        return headless_output_framebuffer_;
    }
    return swapchain_ ? swapchain_->framebuffer(image_index) : VK_NULL_HANDLE;
}

void VulkanRenderer::Impl::create_scene_render_pass() {
    VkAttachmentDescription color{};
    color.format = scene_color_format_;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkAttachmentDescription depth{};
    depth.format = depth_format_;
    depth.samples = VK_SAMPLE_COUNT_1_BIT;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depth.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference color_ref{0U, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depth_ref{1U, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1U;
    subpass.pColorAttachments = &color_ref;
    subpass.pDepthStencilAttachment = &depth_ref;

    std::array<VkSubpassDependency, 2> dependencies{};
    dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[0].dstSubpass = 0U;
    dependencies[0].srcStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependencies[0].dstStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependencies[0].dstAccessMask =
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dependencies[1].srcSubpass = 0U;
    dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependencies[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    dependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependencies[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    const std::array<VkAttachmentDescription, 2> attachments{color, depth};
    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = static_cast<std::uint32_t>(attachments.size());
    info.pAttachments = attachments.data();
    info.subpassCount = 1U;
    info.pSubpasses = &subpass;
    info.dependencyCount = static_cast<std::uint32_t>(dependencies.size());
    info.pDependencies = dependencies.data();
    vk::check(vkCreateRenderPass(device_->device(), &info, nullptr, &scene_render_pass_), "vkCreateRenderPass(scene)");
}

void VulkanRenderer::Impl::create_descriptor_layouts() {
    VkDescriptorSetLayoutBinding ubo{};
    ubo.binding = 0U;
    ubo.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    ubo.descriptorCount = 1U;
    ubo.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding sampler{};
    sampler.binding = 1U;
    sampler.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    sampler.descriptorCount = 1U;
    sampler.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutBinding sampler_linear{};
    sampler_linear.binding = 2U;
    sampler_linear.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    sampler_linear.descriptorCount = 1U;
    sampler_linear.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    const std::array<VkDescriptorSetLayoutBinding, 3> bindings{ubo, sampler, sampler_linear};
    VkDescriptorSetLayoutCreateInfo scene_info{};
    scene_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    scene_info.bindingCount = static_cast<std::uint32_t>(bindings.size());
    scene_info.pBindings = bindings.data();
    vk::check(vkCreateDescriptorSetLayout(device_->device(), &scene_info, nullptr, &scene_set_layout_),
              "vkCreateDescriptorSetLayout(scene)");

    VkDescriptorSetLayoutBinding post_binding{};
    post_binding.binding = 0U;
    post_binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    post_binding.descriptorCount = 1U;
    post_binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo post_info{};
    post_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    post_info.bindingCount = 1U;
    post_info.pBindings = &post_binding;
    vk::check(vkCreateDescriptorSetLayout(device_->device(), &post_info, nullptr, &post_set_layout_),
              "vkCreateDescriptorSetLayout(post)");

    VkPushConstantRange scene_range{};
    scene_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    scene_range.offset = 0U;
    scene_range.size = sizeof(ScenePush);
    VkPipelineLayoutCreateInfo scene_layout_info{};
    scene_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    scene_layout_info.setLayoutCount = 1U;
    scene_layout_info.pSetLayouts = &scene_set_layout_;
    scene_layout_info.pushConstantRangeCount = 1U;
    scene_layout_info.pPushConstantRanges = &scene_range;
    vk::check(vkCreatePipelineLayout(device_->device(), &scene_layout_info, nullptr, &scene_pipeline_layout_),
              "vkCreatePipelineLayout(scene)");

    VkPushConstantRange post_range{};
    post_range.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    post_range.offset = 0U;
    post_range.size = sizeof(PostPush);
    VkPipelineLayoutCreateInfo post_layout_info{};
    post_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    post_layout_info.setLayoutCount = 1U;
    post_layout_info.pSetLayouts = &post_set_layout_;
    post_layout_info.pushConstantRangeCount = 1U;
    post_layout_info.pPushConstantRanges = &post_range;
    vk::check(vkCreatePipelineLayout(device_->device(), &post_layout_info, nullptr, &post_pipeline_layout_),
              "vkCreatePipelineLayout(post)");
}

void VulkanRenderer::Impl::create_descriptor_pool() {
    const std::array<VkDescriptorPoolSize, 2> sizes{{
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, kFramesInFlight * 2U},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, (kFramesInFlight * 4U) + 2U},
    }};
    VkDescriptorPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    info.maxSets = (kFramesInFlight * 2U) + 2U;
    info.poolSizeCount = static_cast<std::uint32_t>(sizes.size());
    info.pPoolSizes = sizes.data();
    vk::check(vkCreateDescriptorPool(device_->device(), &info, nullptr, &descriptor_pool_), "vkCreateDescriptorPool");

    std::array<VkDescriptorSetLayout, kFramesInFlight> scene_layouts{};
    scene_layouts.fill(scene_set_layout_);
    VkDescriptorSetAllocateInfo scene_info{};
    scene_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    scene_info.descriptorPool = descriptor_pool_;
    scene_info.descriptorSetCount = kFramesInFlight;
    scene_info.pSetLayouts = scene_layouts.data();
    vk::check(vkAllocateDescriptorSets(device_->device(), &scene_info, scene_sets_.data()),
              "vkAllocateDescriptorSets(scene)");
    vk::check(vkAllocateDescriptorSets(device_->device(), &scene_info, font_sets_.data()),
              "vkAllocateDescriptorSets(font)");

    VkDescriptorSetAllocateInfo post_info{};
    post_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    post_info.descriptorPool = descriptor_pool_;
    const std::array<VkDescriptorSetLayout, 2> post_layouts{post_set_layout_, post_set_layout_};
    post_info.descriptorSetCount = 2U;
    post_info.pSetLayouts = post_layouts.data();
    std::array<VkDescriptorSet, 2> post_sets{};
    vk::check(vkAllocateDescriptorSets(device_->device(), &post_info, post_sets.data()),
              "vkAllocateDescriptorSets(post)");
    post_set_ = post_sets[0];
    post_set_linear_ = post_sets[1];
}

void VulkanRenderer::Impl::create_uniform_buffer() {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(device_->physical_device(), &properties);
    const VkDeviceSize alignment = std::max<VkDeviceSize>(properties.limits.minUniformBufferOffsetAlignment, 16U);
    uniform_stride_ = static_cast<VkDeviceSize>(vk::align_up(sizeof(UniformData), alignment));
    create_buffer(device_->device(),
                  device_->physical_device(),
                  uniform_stride_ * kFramesInFlight,
                  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  uniform_buffer_);
    vk::check(vkMapMemory(device_->device(), uniform_buffer_.memory, 0, VK_WHOLE_SIZE, 0, &uniform_mapped_),
              "vkMapMemory(uniform)");
    std::memset(uniform_mapped_, 0, static_cast<std::size_t>(uniform_stride_ * kFramesInFlight));
}

void VulkanRenderer::Impl::create_textures() {
    atlas_ = create_texture(make_texture_atlas(overrides_));
    font_ = create_texture(make_font_atlas());
}

void VulkanRenderer::Impl::create_scene_descriptors() {
    for (std::uint32_t index = 0; index < kFramesInFlight; ++index) {
        VkDescriptorBufferInfo buffer_info{uniform_buffer_.buffer, uniform_stride_ * index, sizeof(UniformData)};
        VkDescriptorImageInfo atlas_info{atlas_.sampler, atlas_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkDescriptorImageInfo atlas_linear{atlas_.sampler_linear, atlas_.view,
                                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkDescriptorImageInfo font_info{font_.sampler, font_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkDescriptorImageInfo font_linear{font_.sampler_linear, font_.view,
                                          VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};

        const std::array<VkWriteDescriptorSet, 3> scene_writes{{
            {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, scene_sets_[index], 0U, 0U, 1U,
             VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &buffer_info, nullptr},
            {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, scene_sets_[index], 1U, 0U, 1U,
             VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &atlas_info, nullptr, nullptr},
            {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, scene_sets_[index], 2U, 0U, 1U,
             VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &atlas_linear, nullptr, nullptr},
        }};
        vkUpdateDescriptorSets(device_->device(), static_cast<std::uint32_t>(scene_writes.size()),
                               scene_writes.data(), 0U, nullptr);

        const std::array<VkWriteDescriptorSet, 3> font_writes{{
            {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, font_sets_[index], 0U, 0U, 1U,
             VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, nullptr, &buffer_info, nullptr},
            {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, font_sets_[index], 1U, 0U, 1U,
             VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &font_info, nullptr, nullptr},
            {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, font_sets_[index], 2U, 0U, 1U,
             VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &font_linear, nullptr, nullptr},
        }};
        vkUpdateDescriptorSets(device_->device(), static_cast<std::uint32_t>(font_writes.size()),
                               font_writes.data(), 0U, nullptr);
    }
    update_post_descriptor();
}

void VulkanRenderer::Impl::update_post_descriptor() {
    if (post_set_ == VK_NULL_HANDLE || post_set_linear_ == VK_NULL_HANDLE ||
        scene_color_.view == VK_NULL_HANDLE) {
        return;
    }
    VkDescriptorImageInfo nearest_info{atlas_.sampler, scene_color_.view,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo linear_info{atlas_.sampler_linear, scene_color_.view,
                                      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    const std::array<VkWriteDescriptorSet, 2> writes{{
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, post_set_, 0U, 0U, 1U,
         VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &nearest_info, nullptr, nullptr},
        {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, post_set_linear_, 0U, 0U, 1U,
         VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &linear_info, nullptr, nullptr},
    }};
    vkUpdateDescriptorSets(device_->device(), static_cast<std::uint32_t>(writes.size()), writes.data(), 0U, nullptr);
}

auto VulkanRenderer::Impl::build_pipeline(VkRenderPass pass,
                                          VkPipelineLayout layout,
                                          const char* vertex_shader,
                                          const char* fragment_shader,
                                          InputKind input,
                                          bool depth_test,
                                          bool depth_write,
                                          bool blend,
                                          bool cull) -> VkPipeline {
    const shaders::Module* vertex = find_shader(vertex_shader);
    const shaders::Module* fragment = find_shader(fragment_shader);
    const VkShaderModule vertex_module = vk::create_shader_module(device_->device(), vertex->words, vertex->word_count);
    const VkShaderModule fragment_module =
        vk::create_shader_module(device_->device(), fragment->words, fragment->word_count);

    VkPipelineShaderStageCreateInfo vertex_stage{};
    vertex_stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertex_stage.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertex_stage.module = vertex_module;
    vertex_stage.pName = "main";
    VkPipelineShaderStageCreateInfo fragment_stage{};
    fragment_stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragment_stage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragment_stage.module = fragment_module;
    fragment_stage.pName = "main";
    const std::array<VkPipelineShaderStageCreateInfo, 2> stages{vertex_stage, fragment_stage};

    VkVertexInputBindingDescription binding{};
    std::array<VkVertexInputAttributeDescription, 4> attributes{};
    std::uint32_t attribute_count = 0U;
    if (input == InputKind::Mesh) {
        binding.binding = 0U;
        binding.stride = sizeof(Vertex);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        attributes = {{
            {0U, 0U, VK_FORMAT_R32G32B32_SFLOAT, static_cast<std::uint32_t>(offsetof(Vertex, position))},
            {1U, 0U, VK_FORMAT_R32G32B32_SFLOAT, static_cast<std::uint32_t>(offsetof(Vertex, normal))},
            {2U, 0U, VK_FORMAT_R32G32_SFLOAT, static_cast<std::uint32_t>(offsetof(Vertex, uv))},
            {3U, 0U, VK_FORMAT_R32G32B32A32_SFLOAT, static_cast<std::uint32_t>(offsetof(Vertex, color))},
        }};
        attribute_count = 4U;
    } else if (input == InputKind::Ui) {
        binding.binding = 0U;
        binding.stride = sizeof(UiVertex);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        attributes = {{
            {0U, 0U, VK_FORMAT_R32G32_SFLOAT, static_cast<std::uint32_t>(offsetof(UiVertex, position))},
            {1U, 0U, VK_FORMAT_R32G32_SFLOAT, static_cast<std::uint32_t>(offsetof(UiVertex, uv))},
            {2U, 0U, VK_FORMAT_R32G32B32A32_SFLOAT, static_cast<std::uint32_t>(offsetof(UiVertex, color))},
            {},
        }};
        attribute_count = 3U;
    }

    VkPipelineVertexInputStateCreateInfo vertex_input{};
    vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertex_input.vertexBindingDescriptionCount = input == InputKind::None ? 0U : 1U;
    vertex_input.pVertexBindingDescriptions = input == InputKind::None ? nullptr : &binding;
    vertex_input.vertexAttributeDescriptionCount = attribute_count;
    vertex_input.pVertexAttributeDescriptions = attribute_count == 0U ? nullptr : attributes.data();

    VkPipelineInputAssemblyStateCreateInfo assembly{};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport{0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F};
    VkRect2D scissor{{0, 0}, {1U, 1U}};
    VkPipelineViewportStateCreateInfo viewport_state{};
    viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1U;
    viewport_state.pViewports = &viewport;
    viewport_state.scissorCount = 1U;
    viewport_state.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = cull ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0F;

    VkPipelineMultisampleStateCreateInfo multisample{};
    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depth{};
    depth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth.depthTestEnable = depth_test ? VK_TRUE : VK_FALSE;
    depth.depthWriteEnable = depth_write ? VK_TRUE : VK_FALSE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS;
    depth.stencilTestEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState blend_attachment{};
    blend_attachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    blend_attachment.blendEnable = blend ? VK_TRUE : VK_FALSE;
    if (blend) {
        blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
        blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;
    }
    VkPipelineColorBlendStateCreateInfo color_blend{};
    color_blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blend.attachmentCount = 1U;
    color_blend.pAttachments = &blend_attachment;

    const std::array<VkDynamicState, 2> dynamic_states{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{};
    dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic.dynamicStateCount = static_cast<std::uint32_t>(dynamic_states.size());
    dynamic.pDynamicStates = dynamic_states.data();

    VkGraphicsPipelineCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    info.stageCount = static_cast<std::uint32_t>(stages.size());
    info.pStages = stages.data();
    info.pVertexInputState = &vertex_input;
    info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport_state;
    info.pRasterizationState = &raster;
    info.pMultisampleState = &multisample;
    info.pDepthStencilState = &depth;
    info.pColorBlendState = &color_blend;
    info.pDynamicState = &dynamic;
    info.layout = layout;
    info.renderPass = pass;
    info.subpass = 0U;

    VkPipeline pipeline = VK_NULL_HANDLE;
    vk::check(vkCreateGraphicsPipelines(device_->device(), VK_NULL_HANDLE, 1U, &info, nullptr, &pipeline),
              "vkCreateGraphicsPipelines");
    vkDestroyShaderModule(device_->device(), fragment_module, nullptr);
    vkDestroyShaderModule(device_->device(), vertex_module, nullptr);
    return pipeline;
}

void VulkanRenderer::Impl::create_scene_pipelines() {
    scene_pipeline_ = build_pipeline(scene_render_pass_, scene_pipeline_layout_, "scene.vert", "scene.frag",
                                     InputKind::Mesh, true, true, false, true);
    alpha_pipeline_ = build_pipeline(scene_render_pass_, scene_pipeline_layout_, "scene.vert", "scene.frag",
                                     InputKind::Mesh, true, false, true, false);
    sky_pipeline_ = build_pipeline(scene_render_pass_, scene_pipeline_layout_, "sky.vert", "sky.frag",
                                   InputKind::None, false, false, false, false);
    ui_pipeline_ = build_pipeline(scene_render_pass_, scene_pipeline_layout_, "ui.vert", "ui.frag",
                                  InputKind::Ui, false, false, true, false);
}

void VulkanRenderer::Impl::create_post_pipeline() {
    if (output_pass() == VK_NULL_HANDLE) {
        return;
    }
    if (post_pipeline_ != VK_NULL_HANDLE) {
        device_->wait_idle();
        vkDestroyPipeline(device_->device(), post_pipeline_, nullptr);
        post_pipeline_ = VK_NULL_HANDLE;
    }
    post_pipeline_ = build_pipeline(output_pass(), post_pipeline_layout_, "post.vert", "post.frag",
                                    InputKind::None, false, false, false, false);
}

void VulkanRenderer::Impl::create_mesh_buffers(const MeshLibrary& library) {
    meshes_.reserve(library.size());
    for (const MeshLibrary::Entry& entry : library.entries()) {
        if (!entry.mesh.valid()) {
            throw EngineError(ErrorCode::AssetGeneration, "mesh is invalid: " + entry.name);
        }
        MeshResource resource{};
        const BufferResource vertex = upload_to_device(entry.mesh.vertices.data(),
                                                       sizeof(Vertex) * entry.mesh.vertices.size(),
                                                       VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        const BufferResource index = upload_to_device(entry.mesh.indices.data(),
                                                      sizeof(std::uint16_t) * entry.mesh.indices.size(),
                                                      VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        resource.vertex_buffer = vertex.buffer;
        resource.vertex_memory = vertex.memory;
        resource.index_buffer = index.buffer;
        resource.index_memory = index.memory;
        resource.index_count = static_cast<std::uint32_t>(entry.mesh.indices.size());
        meshes_.push_back(resource);
    }
}

auto VulkanRenderer::Impl::upload_to_device(const void* data, VkDeviceSize size, VkBufferUsageFlags usage)
    -> BufferResource {
    if (size == 0U || data == nullptr) {
        throw EngineError(ErrorCode::ResourceCreation, "cannot upload an empty buffer");
    }
    BufferResource staging{};
    create_buffer(device_->device(),
                  device_->physical_device(),
                  size,
                  VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  staging);
    void* mapped = nullptr;
    vk::check(vkMapMemory(device_->device(), staging.memory, 0, size, 0, &mapped), "vkMapMemory(staging)");
    std::memcpy(mapped, data, static_cast<std::size_t>(size));
    vkUnmapMemory(device_->device(), staging.memory);

    BufferResource result{};
    create_buffer(device_->device(),
                  device_->physical_device(),
                  size,
                  usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                  result);

    const VkCommandBuffer command = begin_single_time();
    VkBufferCopy copy{};
    copy.size = size;
    vkCmdCopyBuffer(command, staging.buffer, result.buffer, 1U, &copy);
    end_single_time(command);
    destroy_buffer(device_->device(), staging);
    return result;
}

auto VulkanRenderer::Impl::begin_single_time() -> VkCommandBuffer {
    VkCommandBufferAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocate.commandPool = device_->command_pool();
    allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocate.commandBufferCount = 1U;
    VkCommandBuffer command = VK_NULL_HANDLE;
    vk::check(vkAllocateCommandBuffers(device_->device(), &allocate, &command), "vkAllocateCommandBuffers");
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vk::check(vkBeginCommandBuffer(command, &begin), "vkBeginCommandBuffer(one time)");
    return command;
}

void VulkanRenderer::Impl::end_single_time(VkCommandBuffer command) {
    vk::check(vkEndCommandBuffer(command), "vkEndCommandBuffer(one time)");
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1U;
    submit.pCommandBuffers = &command;
    vk::check(vkQueueSubmit(device_->graphics_queue(), 1U, &submit, VK_NULL_HANDLE), "vkQueueSubmit(one time)");
    vk::check(vkQueueWaitIdle(device_->graphics_queue()), "vkQueueWaitIdle(one time)");
    vkFreeCommandBuffers(device_->device(), device_->command_pool(), 1U, &command);
}

void VulkanRenderer::Impl::transition_image(VkCommandBuffer command,
                                            VkImage image,
                                            VkImageLayout old_layout,
                                            VkImageLayout new_layout) {
    VkPipelineStageFlags source_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    VkPipelineStageFlags destination_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkAccessFlags source_access = 0U;
    VkAccessFlags destination_access = VK_ACCESS_TRANSFER_WRITE_BIT;

    if (old_layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        source_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        source_access = VK_ACCESS_TRANSFER_WRITE_BIT;
    }
    if (new_layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        destination_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        destination_access = VK_ACCESS_SHADER_READ_BIT;
    }

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = old_layout;
    barrier.newLayout = new_layout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1U;
    barrier.subresourceRange.layerCount = 1U;
    barrier.srcAccessMask = source_access;
    barrier.dstAccessMask = destination_access;
    vkCmdPipelineBarrier(command, source_stage, destination_stage, 0U, 0U, nullptr, 0U, nullptr, 1U, &barrier);
}

auto VulkanRenderer::Impl::create_texture(const TextureData& texture) -> TextureResource {
    if (!texture.valid()) {
        throw EngineError(ErrorCode::AssetGeneration, "texture data is invalid");
    }
    TextureResource result{};
    ImageResource image{};
    create_image(device_->device(),
                 device_->physical_device(),
                 texture.width,
                 texture.height,
                 VK_FORMAT_R8G8B8A8_UNORM,
                 VK_IMAGE_TILING_OPTIMAL,
                 VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 image);

    BufferResource staging{};
    create_buffer(device_->device(),
                  device_->physical_device(),
                  texture.pixels.size(),
                  VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  staging);
    void* mapped = nullptr;
    vk::check(vkMapMemory(device_->device(), staging.memory, 0, texture.pixels.size(), 0, &mapped),
              "vkMapMemory(texture)");
    std::memcpy(mapped, texture.pixels.data(), texture.pixels.size());
    vkUnmapMemory(device_->device(), staging.memory);

    const VkCommandBuffer command = begin_single_time();
    transition_image(command, image.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1U;
    region.imageExtent = {texture.width, texture.height, 1U};
    vkCmdCopyBufferToImage(command, staging.buffer, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1U, &region);
    transition_image(command, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    end_single_time(command);
    destroy_buffer(device_->device(), staging);

    image.view = create_image_view(device_->device(), image.image, VK_FORMAT_R8G8B8A8_UNORM,
                                   VK_IMAGE_ASPECT_COLOR_BIT);
    result.image = image.image;
    result.memory = image.memory;
    result.view = image.view;
    result.sampler = create_sampler(device_->device(), false);
    result.sampler_linear = create_sampler(device_->device(), true);
    return result;
}

void VulkanRenderer::Impl::destroy_texture(TextureResource& texture) {
    if (!device_) {
        return;
    }
    if (texture.sampler != VK_NULL_HANDLE) {
        vkDestroySampler(device_->device(), texture.sampler, nullptr);
        texture.sampler = VK_NULL_HANDLE;
    }
    if (texture.sampler_linear != VK_NULL_HANDLE) {
        vkDestroySampler(device_->device(), texture.sampler_linear, nullptr);
        texture.sampler_linear = VK_NULL_HANDLE;
    }
    ImageResource image{texture.image, texture.memory, texture.view};
    destroy_image(device_->device(), image);
    texture.image = VK_NULL_HANDLE;
    texture.memory = VK_NULL_HANDLE;
    texture.view = VK_NULL_HANDLE;
}

void VulkanRenderer::Impl::destroy_meshes() {
    if (!device_) {
        return;
    }
    for (MeshResource& mesh : meshes_) {
        BufferResource vertex{mesh.vertex_buffer, mesh.vertex_memory};
        BufferResource index{mesh.index_buffer, mesh.index_memory};
        destroy_buffer(device_->device(), vertex);
        destroy_buffer(device_->device(), index);
    }
    meshes_.clear();
}

void VulkanRenderer::Impl::create_scene_target(std::uint32_t width, std::uint32_t height) {
    if (width == 0U || height == 0U) {
        return;
    }
    destroy_scene_target();
    scene_width_ = width;
    scene_height_ = height;

    create_image(device_->device(),
                 device_->physical_device(),
                 width,
                 height,
                 scene_color_format_,
                 VK_IMAGE_TILING_OPTIMAL,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 scene_color_);
    scene_color_.view = create_image_view(device_->device(), scene_color_.image, scene_color_format_,
                                          VK_IMAGE_ASPECT_COLOR_BIT);
    create_image(device_->device(),
                 device_->physical_device(),
                 width,
                 height,
                 depth_format_,
                 VK_IMAGE_TILING_OPTIMAL,
                 VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 scene_depth_);
    scene_depth_.view = create_image_view(device_->device(), scene_depth_.image, depth_format_,
                                          VK_IMAGE_ASPECT_DEPTH_BIT);

    const std::array<VkImageView, 2> attachments{scene_color_.view, scene_depth_.view};
    VkFramebufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    info.renderPass = scene_render_pass_;
    info.attachmentCount = static_cast<std::uint32_t>(attachments.size());
    info.pAttachments = attachments.data();
    info.width = width;
    info.height = height;
    info.layers = 1U;
    vk::check(vkCreateFramebuffer(device_->device(), &info, nullptr, &scene_framebuffer_),
              "vkCreateFramebuffer(scene)");
    update_post_descriptor();
}

void VulkanRenderer::Impl::destroy_scene_target() {
    if (!device_) {
        return;
    }
    if (scene_framebuffer_ != VK_NULL_HANDLE) {
        vkDestroyFramebuffer(device_->device(), scene_framebuffer_, nullptr);
        scene_framebuffer_ = VK_NULL_HANDLE;
    }
    destroy_image(device_->device(), scene_color_);
    destroy_image(device_->device(), scene_depth_);
    scene_width_ = 0;
    scene_height_ = 0;
}

void VulkanRenderer::Impl::create_headless_output(std::uint32_t width, std::uint32_t height) {
    if (width == 0U || height == 0U) {
        return;
    }
    destroy_headless_output();
    output_width_ = width;
    output_height_ = height;
    output_format_ = kHeadlessOutputFormat;

    create_image(device_->device(),
                 device_->physical_device(),
                 width,
                 height,
                 output_format_,
                 VK_IMAGE_TILING_OPTIMAL,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                 headless_output_);
    headless_output_.view = create_image_view(device_->device(), headless_output_.image, output_format_,
                                              VK_IMAGE_ASPECT_COLOR_BIT);

    VkAttachmentDescription color{};
    color.format = output_format_;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    VkAttachmentReference color_ref{0U, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1U;
    subpass.pColorAttachments = &color_ref;
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0U;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo pass_info{};
    pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    pass_info.attachmentCount = 1U;
    pass_info.pAttachments = &color;
    pass_info.subpassCount = 1U;
    pass_info.pSubpasses = &subpass;
    pass_info.dependencyCount = 1U;
    pass_info.pDependencies = &dependency;
    vk::check(vkCreateRenderPass(device_->device(), &pass_info, nullptr, &headless_output_pass_),
              "vkCreateRenderPass(headless)");

    VkFramebufferCreateInfo framebuffer_info{};
    framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebuffer_info.renderPass = headless_output_pass_;
    framebuffer_info.attachmentCount = 1U;
    framebuffer_info.pAttachments = &headless_output_.view;
    framebuffer_info.width = width;
    framebuffer_info.height = height;
    framebuffer_info.layers = 1U;
    vk::check(vkCreateFramebuffer(device_->device(), &framebuffer_info, nullptr, &headless_output_framebuffer_),
              "vkCreateFramebuffer(headless)");

    readback_size_ = static_cast<VkDeviceSize>(width) * height * 4U;
    create_buffer(device_->device(),
                  device_->physical_device(),
                  readback_size_,
                  VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  readback_);
    vk::check(vkMapMemory(device_->device(), readback_.memory, 0, readback_size_, 0, &readback_mapped_),
              "vkMapMemory(readback)");
    last_pixels_.assign(static_cast<std::size_t>(readback_size_), 0U);
    has_capture_ = false;
}

void VulkanRenderer::Impl::destroy_headless_output() {
    if (!device_) {
        return;
    }
    if (headless_output_framebuffer_ != VK_NULL_HANDLE) {
        vkDestroyFramebuffer(device_->device(), headless_output_framebuffer_, nullptr);
        headless_output_framebuffer_ = VK_NULL_HANDLE;
    }
    if (headless_output_pass_ != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device_->device(), headless_output_pass_, nullptr);
        headless_output_pass_ = VK_NULL_HANDLE;
    }
    destroy_image(device_->device(), headless_output_);
    if (readback_mapped_ != nullptr) {
        vkUnmapMemory(device_->device(), readback_.memory);
        readback_mapped_ = nullptr;
    }
    destroy_buffer(device_->device(), readback_);
    readback_size_ = 0;
    output_width_ = 0;
    output_height_ = 0;
    has_capture_ = false;
}

void VulkanRenderer::Impl::create_swapchain() {
    swapchain_ = std::make_unique<vk::VulkanSwapchain>(*device_, config_.width, config_.height, config_.vsync);
    output_format_ = swapchain_->format();
    output_width_ = swapchain_->extent().width;
    output_height_ = swapchain_->extent().height;
    create_render_finished_semaphores();
}

void VulkanRenderer::Impl::recreate_swapchain() {
    if (!swapchain_ || !device_) {
        return;
    }
    device_->wait_idle();
    destroy_render_finished_semaphores();
    swapchain_->recreate(config_.width, config_.height, config_.vsync);
    output_format_ = swapchain_->format();
    output_width_ = swapchain_->extent().width;
    output_height_ = swapchain_->extent().height;
    create_render_finished_semaphores();
    create_post_pipeline();
}

void VulkanRenderer::Impl::create_render_finished_semaphores() {
    if (headless_ || !swapchain_) {
        return;
    }
    render_finished_.resize(swapchain_->image_count());
    VkSemaphoreCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    for (VkSemaphore& semaphore : render_finished_) {
        vk::check(vkCreateSemaphore(device_->device(), &info, nullptr, &semaphore), "vkCreateSemaphore");
    }
}

void VulkanRenderer::Impl::destroy_render_finished_semaphores() {
    if (!device_) {
        return;
    }
    for (VkSemaphore& semaphore : render_finished_) {
        if (semaphore != VK_NULL_HANDLE) {
            vkDestroySemaphore(device_->device(), semaphore, nullptr);
            semaphore = VK_NULL_HANDLE;
        }
    }
    render_finished_.clear();
}

void VulkanRenderer::Impl::create_command_resources() {
    VkCommandBufferAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocate.commandPool = device_->command_pool();
    allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocate.commandBufferCount = kFramesInFlight;
    vk::check(vkAllocateCommandBuffers(device_->device(), &allocate, command_buffers_.data()),
              "vkAllocateCommandBuffers");

    VkFenceCreateInfo fence_info{};
    fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    for (VkFence& fence : fences_) {
        vk::check(vkCreateFence(device_->device(), &fence_info, nullptr, &fence), "vkCreateFence");
    }
    VkSemaphoreCreateInfo semaphore_info{};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    for (VkSemaphore& semaphore : image_available_) {
        vk::check(vkCreateSemaphore(device_->device(), &semaphore_info, nullptr, &semaphore), "vkCreateSemaphore");
    }
}

void VulkanRenderer::Impl::create_ui_buffer(std::uint32_t vertex_capacity) {
    const std::uint32_t capacity = std::max(vertex_capacity, 1U);
    BufferResource resource{};
    create_buffer(device_->device(),
                  device_->physical_device(),
                  static_cast<VkDeviceSize>(capacity) * sizeof(UiVertex),
                  VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  resource);
    vk::check(vkMapMemory(device_->device(), resource.memory, 0,
                          static_cast<VkDeviceSize>(capacity) * sizeof(UiVertex), 0, &ui_mapped_),
              "vkMapMemory(ui)");
    ui_buffer_ = resource;
    ui_capacity_ = capacity;
}

void VulkanRenderer::Impl::ensure_ui_capacity(std::size_t vertex_count) {
    if (vertex_count <= ui_capacity_) {
        return;
    }
    device_->wait_idle();
    if (ui_mapped_ != nullptr) {
        vkUnmapMemory(device_->device(), ui_buffer_.memory);
        ui_mapped_ = nullptr;
    }
    destroy_buffer(device_->device(), ui_buffer_);
    const auto capacity = static_cast<std::uint32_t>(std::max<std::size_t>(ui_capacity_ * 2U, vertex_count));
    create_ui_buffer(std::max(capacity, 4096U));
}

void VulkanRenderer::Impl::update_uniforms(const Frame& frame) {
    const Scene& scene = frame.scene;
    UniformData data{};
    const f32 aspect = frame.context.aspect > 0.0001F ? frame.context.aspect : 1.0F;
    data.view_proj = scene.camera.view_projection(aspect);
    data.inv_view_proj = data.view_proj.inverse();
    data.camera_pos = Vec4{scene.camera.position, 1.0F};
    data.fog_color = Vec4{scene.fog.color.rgb(), 1.0F};
    data.fog_params = Vec4{scene.fog.start, scene.fog.end, 0.0F, 0.0F};
    data.ambient = Vec4{0.52F, 0.49F, 0.62F, 1.0F};
    data.sun_dir = Vec4{normalized(scene.sun.direction), 0.0F};
    data.sun_color = Vec4{scene.sun.color.rgb(), scene.sun.intensity};
    for (std::uint32_t index = 0; index < scene.light_count && index < kMaxPointLights; ++index) {
        const PointLight& light = scene.lights[index];
        data.lights[index] = Vec4{light.position, light.radius};
        data.light_colors[index] = Vec4{light.color.rgb(), light.intensity};
    }
    data.misc = Vec4{static_cast<f32>(scene.light_count),
                     frame.context.time,
                     static_cast<f32>(frame.context.virtual_width),
                     static_cast<f32>(frame.context.virtual_height)};
    data.misc2 = Vec4{static_cast<f32>(frame.context.virtual_width) * 0.5F,
                      static_cast<f32>(frame.context.virtual_height) * 0.5F,
                      frame.post.snap_strength,
                      frame.post.affine_strength};
    data.sky_zenith = Vec4{scene.sky_zenith.rgb(), frame.post.linear_filter ? 1.0F : 0.0F};

    auto* destination = static_cast<std::byte*>(uniform_mapped_) + (uniform_stride_ * current_frame_);
    std::memcpy(destination, &data, sizeof(UniformData));
}

void VulkanRenderer::Impl::record_scene(VkCommandBuffer command, const Frame& frame, const DrawList& draw_list) {
    std::array<VkClearValue, 2> clear_values{};
    clear_values[0].color = {{frame.scene.fog.color.r, frame.scene.fog.color.g, frame.scene.fog.color.b, 1.0F}};
    clear_values[1].depthStencil = {1.0F, 0U};
    VkRenderPassBeginInfo pass_info{};
    pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    pass_info.renderPass = scene_render_pass_;
    pass_info.framebuffer = scene_framebuffer_;
    pass_info.renderArea = {{0, 0}, {scene_width_, scene_height_}};
    pass_info.clearValueCount = static_cast<std::uint32_t>(clear_values.size());
    pass_info.pClearValues = clear_values.data();
    vkCmdBeginRenderPass(command, &pass_info, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{0.0F, 0.0F, static_cast<f32>(scene_width_), static_cast<f32>(scene_height_), 0.0F, 1.0F};
    VkRect2D scissor{{0, 0}, {scene_width_, scene_height_}};
    vkCmdSetViewport(command, 0U, 1U, &viewport);
    vkCmdSetScissor(command, 0U, 1U, &scissor);

    vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_GRAPHICS, scene_pipeline_layout_, 0U, 1U,
                            &scene_sets_[current_frame_], 0U, nullptr);

    if (sky_pipeline_ != VK_NULL_HANDLE) {
        vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS, sky_pipeline_);
        vkCmdDraw(command, 3U, 1U, 0U, 0U);
    }

    const auto draw_items = [&](const std::vector<DrawItem>& items, VkPipeline pipeline) {
        if (items.empty() || pipeline == VK_NULL_HANDLE) {
            return;
        }
        vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        MeshId last_mesh = kInvalidMesh;
        for (const DrawItem& item : items) {
            if (item.mesh >= meshes_.size() || item.instance_index >= frame.scene.instances.size()) {
                continue;
            }
            const MeshResource& mesh = meshes_[item.mesh];
            if (item.mesh != last_mesh) {
                const VkDeviceSize offset = 0U;
                vkCmdBindVertexBuffers(command, 0U, 1U, &mesh.vertex_buffer, &offset);
                vkCmdBindIndexBuffer(command, mesh.index_buffer, 0U, VK_INDEX_TYPE_UINT16);
                last_mesh = item.mesh;
            }
            const Instance& instance = frame.scene.instances[item.instance_index];
            ScenePush push{};
            push.model = instance.transform.matrix();
            push.tint = to_vec4(instance.material.tint);
            push.params = Vec4{static_cast<f32>(instance.material.tile),
                               instance.material.unlit ? 1.0F : 0.0F,
                               instance.material.uv_scale,
                               instance.material.emissive};
            vkCmdPushConstants(command, scene_pipeline_layout_,
                               VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0U, sizeof(ScenePush),
                               &push);
            vkCmdDrawIndexed(command, mesh.index_count, 1U, 0U, 0, 0U);
        }
    };
    draw_items(draw_list.opaque, scene_pipeline_);
    draw_items(draw_list.alpha, alpha_pipeline_);

    const auto& ui_vertices = frame.ui.vertices();
    if (!ui_vertices.empty() && ui_pipeline_ != VK_NULL_HANDLE) {
        ensure_ui_capacity(ui_vertices.size());
        std::memcpy(ui_mapped_, ui_vertices.data(), ui_vertices.size() * sizeof(UiVertex));
        vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS, ui_pipeline_);
        vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_GRAPHICS, scene_pipeline_layout_, 0U, 1U,
                                &font_sets_[current_frame_], 0U, nullptr);
        const VkDeviceSize offset = 0U;
        vkCmdBindVertexBuffers(command, 0U, 1U, &ui_buffer_.buffer, &offset);
        vkCmdDraw(command, static_cast<std::uint32_t>(ui_vertices.size()), 1U, 0U, 0U);
    }

    vkCmdEndRenderPass(command);
}

void VulkanRenderer::Impl::record_output(VkCommandBuffer command, const Frame& frame, std::uint32_t image_index) {
    const VkFramebuffer framebuffer = output_framebuffer(image_index);
    const VkExtent2D extent = output_extent();
    if (framebuffer == VK_NULL_HANDLE || extent.width == 0U || extent.height == 0U ||
        post_pipeline_ == VK_NULL_HANDLE) {
        return;
    }
    VkClearValue clear{};
    clear.color = {{0.0F, 0.0F, 0.0F, 1.0F}};
    VkRenderPassBeginInfo pass_info{};
    pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    pass_info.renderPass = output_pass();
    pass_info.framebuffer = framebuffer;
    pass_info.renderArea = {{0, 0}, {extent.width, extent.height}};
    pass_info.clearValueCount = 1U;
    pass_info.pClearValues = &clear;
    vkCmdBeginRenderPass(command, &pass_info, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{0.0F, 0.0F, static_cast<f32>(extent.width), static_cast<f32>(extent.height), 0.0F, 1.0F};
    VkRect2D scissor{{0, 0}, {extent.width, extent.height}};
    vkCmdSetViewport(command, 0U, 1U, &viewport);
    vkCmdSetScissor(command, 0U, 1U, &scissor);
    vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS, post_pipeline_);
    const VkDescriptorSet post_set = frame.post.linear_filter ? post_set_linear_ : post_set_;
    vkCmdBindDescriptorSets(command, VK_PIPELINE_BIND_POINT_GRAPHICS, post_pipeline_layout_, 0U, 1U, &post_set,
                            0U, nullptr);

    PostPush push{};
    push.params0 = Vec4{frame.context.time, frame.post.grain, frame.post.scanlines, frame.post.vignette};
    push.params1 = Vec4{frame.post.chromatic_aberration, frame.post.barrel, frame.post.bloom, frame.post.flash};
    push.params2 = Vec4{frame.post.exposure,
                        frame.post.fade,
                        static_cast<f32>(frame.post.color_levels),
                        frame.post.dither ? 1.0F : 0.0F};
    push.params3 = Vec4{static_cast<f32>(scene_width_), static_cast<f32>(scene_height_), 0.0F, 0.0F};
    push.params4 = Vec4{frame.post.saturation,
                        frame.post.contrast,
                        frame.post.sharpening,
                        frame.post.letterbox};
    push.params5 = Vec4{frame.post.tone_map ? 1.0F : 0.0F,
                        frame.post.fxaa,
                        0.0F,
                        0.0F};
    push.params6 = Vec4{frame.post.tint_r, frame.post.tint_g, frame.post.tint_b, 1.0F};
    vkCmdPushConstants(command, post_pipeline_layout_, VK_SHADER_STAGE_FRAGMENT_BIT, 0U, sizeof(PostPush), &push);
    vkCmdDraw(command, 3U, 1U, 0U, 0U);
    vkCmdEndRenderPass(command);

    if (headless_) {
        copy_headless_output(command);
    }
}

void VulkanRenderer::Impl::copy_headless_output(VkCommandBuffer command) {
    if (readback_.buffer == VK_NULL_HANDLE || readback_size_ == 0U || output_width_ == 0U ||
        output_height_ == 0U) {
        return;
    }
    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1U;
    region.imageExtent = {output_width_, output_height_, 1U};
    vkCmdCopyImageToBuffer(command, headless_output_.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback_.buffer,
                           1U, &region);
}

void VulkanRenderer::Impl::render(Frame& frame) {
    if (!initialized_ || !device_ || !library_) {
        return;
    }
    if (pending_resize_) {
        handle_pending_resize();
        return;
    }
    if (config_.width == 0U || config_.height == 0U) {
        return;
    }

    u32 virtual_width = frame.context.virtual_width;
    u32 virtual_height = frame.context.virtual_height;
    if (virtual_width == 0U || virtual_height == 0U) {
        f32 aspect = frame.context.aspect;
        if (aspect <= 0.0001F) {
            aspect = static_cast<f32>(config_.width) / static_cast<f32>(config_.height);
        }
        const VirtualSize size = compute_virtual_size(aspect,
                                                      frame.post.virtual_height,
                                                      config_.height,
                                                      frame.post.render_scale);
        virtual_width = size.width;
        virtual_height = size.height;
        frame.context.virtual_width = virtual_width;
        frame.context.virtual_height = virtual_height;
    }
    if (virtual_width != scene_width_ || virtual_height != scene_height_) {
        device_->wait_idle();
        create_scene_target(virtual_width, virtual_height);
    }

    const f32 aspect = frame.context.aspect > 0.0001F ? frame.context.aspect : 1.0F;
    const auto cull_start = std::chrono::steady_clock::now();
    static_cast<void>(build_draw_list(frame.scene, *library_, aspect, draw_list_));
    const auto cull_end = std::chrono::steady_clock::now();
    frame.stats.cpu_milliseconds =
        std::chrono::duration<f32, std::milli>(cull_end - cull_start).count();
    frame.stats.instances = draw_list_.stats.instances;
    frame.stats.visible = draw_list_.stats.visible;
    frame.stats.culled = draw_list_.stats.culled;
    frame.stats.triangles = draw_list_.stats.triangles + static_cast<u32>(frame.ui.quad_count() * 2U);
    frame.stats.draw_calls = 2U + static_cast<u32>(draw_list_.opaque.size()) +
                             static_cast<u32>(draw_list_.alpha.size()) + (frame.ui.empty() ? 0U : 1U);

    update_uniforms(frame);

    vk::check(vkWaitForFences(device_->device(), 1U, &fences_[current_frame_], VK_TRUE,
                              std::numeric_limits<std::uint64_t>::max()),
              "vkWaitForFences");

    std::uint32_t image_index = 0U;
    if (!headless_) {
        const VkResult acquire = vkAcquireNextImageKHR(device_->device(), swapchain_->handle(),
                                                       std::numeric_limits<std::uint64_t>::max(),
                                                       image_available_[current_frame_], VK_NULL_HANDLE,
                                                       &image_index);
        if (acquire == VK_ERROR_OUT_OF_DATE_KHR) {
            recreate_swapchain();
            return;
        }
        if (acquire != VK_SUCCESS && acquire != VK_SUBOPTIMAL_KHR) {
            vk::check(acquire, "vkAcquireNextImageKHR");
        }
    }

    vk::check(vkResetFences(device_->device(), 1U, &fences_[current_frame_]), "vkResetFences");
    vk::check(vkResetCommandBuffer(command_buffers_[current_frame_], 0U), "vkResetCommandBuffer");

    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vk::check(vkBeginCommandBuffer(command_buffers_[current_frame_], &begin), "vkBeginCommandBuffer");
    record_scene(command_buffers_[current_frame_], frame, draw_list_);
    record_output(command_buffers_[current_frame_], frame, image_index);
    vk::check(vkEndCommandBuffer(command_buffers_[current_frame_]), "vkEndCommandBuffer");

    std::array<VkSemaphore, 1> wait_semaphores{image_available_[current_frame_]};
    std::array<VkSemaphore, 1> signal_semaphores{
        render_finished_.empty() ? VK_NULL_HANDLE : render_finished_[image_index]};
    const VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = headless_ ? 0U : 1U;
    submit.pWaitSemaphores = headless_ ? nullptr : wait_semaphores.data();
    submit.pWaitDstStageMask = headless_ ? nullptr : &wait_stage;
    submit.commandBufferCount = 1U;
    submit.pCommandBuffers = &command_buffers_[current_frame_];
    submit.signalSemaphoreCount = headless_ || signal_semaphores[0] == VK_NULL_HANDLE ? 0U : 1U;
    submit.pSignalSemaphores = submit.signalSemaphoreCount == 0U ? nullptr : signal_semaphores.data();
    vk::check(vkQueueSubmit(device_->graphics_queue(), 1U, &submit, fences_[current_frame_]), "vkQueueSubmit");

    if (headless_) {
        vk::check(vkWaitForFences(device_->device(), 1U, &fences_[current_frame_], VK_TRUE,
                                  std::numeric_limits<std::uint64_t>::max()),
                  "vkWaitForFences(headless)");
        if (readback_mapped_ != nullptr && readback_size_ > 0U) {
            VkMappedMemoryRange range{};
            range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
            range.memory = readback_.memory;
            range.size = VK_WHOLE_SIZE;
            vkInvalidateMappedMemoryRanges(device_->device(), 1U, &range);
            std::memcpy(last_pixels_.data(), readback_mapped_, static_cast<std::size_t>(readback_size_));
            has_capture_ = true;
        }
    } else {
        VkPresentInfoKHR present{};
        present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present.waitSemaphoreCount = 1U;
        present.pWaitSemaphores = signal_semaphores.data();
        present.swapchainCount = 1U;
        const VkSwapchainKHR swapchain = swapchain_->handle();
        present.pSwapchains = &swapchain;
        present.pImageIndices = &image_index;
        const VkResult present_result = vkQueuePresentKHR(device_->present_queue(), &present);
        if (present_result == VK_ERROR_OUT_OF_DATE_KHR || present_result == VK_SUBOPTIMAL_KHR) {
            pending_resize_ = true;
            pending_width_ = config_.width;
            pending_height_ = config_.height;
        } else if (present_result != VK_SUCCESS) {
            vk::check(present_result, "vkQueuePresentKHR");
        }
    }

    current_frame_ = (current_frame_ + 1U) % kFramesInFlight;
}

auto VulkanRenderer::Impl::capture(std::vector<u8>& rgba, u32& width, u32& height) const -> bool {
    if (!headless_ || !has_capture_) {
        return false;
    }
    rgba = last_pixels_;
    width = output_width_;
    height = output_height_;
    return true;
}

VulkanRenderer::VulkanRenderer(void* native_window, Logger& logger)
    : impl_(std::make_unique<Impl>(native_window, logger)) {}

VulkanRenderer::~VulkanRenderer() = default;

void VulkanRenderer::initialize(const RendererConfig& config,
                                const MeshLibrary& library,
                                const TextureOverrides* overrides) {
    impl_->initialize(config, library, overrides);
}

void VulkanRenderer::shutdown() {
    impl_->shutdown();
}

void VulkanRenderer::resize(u32 width, u32 height) {
    impl_->resize(width, height);
}

void VulkanRenderer::render(Frame& frame) {
    impl_->render(frame);
}

auto VulkanRenderer::headless() const noexcept -> bool {
    return impl_->headless_;
}

auto VulkanRenderer::capture(std::vector<u8>& rgba, u32& width, u32& height) const -> bool {
    return impl_->capture(rgba, width, height);
}

}  // namespace dk
