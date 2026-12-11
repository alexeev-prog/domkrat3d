#include <array>
#include <cstring>
#include <string>
#include <vector>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "domkrat3d/core/error.hpp"
#include "vulkan_device.hpp"

namespace dk::vk {

namespace {

constexpr const char* kValidationLayer = "VK_LAYER_KHRONOS_validation";

auto validation_layer_available() -> bool {
    std::uint32_t count = 0;
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    for (const VkLayerProperties& layer : layers) {
        if (std::strcmp(layer.layerName, kValidationLayer) == 0) {
            return true;
        }
    }
    return false;
}

auto debug_messenger_create_info() -> VkDebugUtilsMessengerCreateInfoEXT {
    VkDebugUtilsMessengerCreateInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    info.pfnUserCallback = &debug_callback;
    return info;
}

}  // namespace

VulkanDevice::VulkanDevice(void* native_window, bool headless, bool validation, Logger& logger)
    : window_(native_window)
    , headless_(headless)
    , validation_requested_(validation)
    , logger_(logger) {
    if (!headless_ && window_ == nullptr) {
        throw EngineError(ErrorCode::InvalidArgument, "windowed Vulkan renderer requires a native window");
    }
    try {
        create_instance();
        if (validation_enabled_) {
            setup_debug_messenger();
        }
        if (!headless_) {
            create_surface();
        }
        pick_physical_device();
        create_device();
        create_command_pool();
    } catch (...) {
        destroy();
        throw;
    }
}

VulkanDevice::~VulkanDevice() {
    destroy();
}

void VulkanDevice::create_instance() {
    if (validation_requested_) {
        validation_enabled_ = validation_layer_available();
        if (!validation_enabled_) {
            logger_.warning("Vulkan validation requested, but VK_LAYER_KHRONOS_validation is not installed");
        }
    }

    VkApplicationInfo application{};
    application.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    application.pApplicationName = "shard_run";
    application.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    application.pEngineName = "domkrat3d";
    application.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    application.apiVersion = VK_API_VERSION_1_1;

    std::vector<const char*> extensions;
    if (!headless_) {
        std::uint32_t glfw_count = 0;
        const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&glfw_count);
        if (glfw_extensions == nullptr || glfw_count == 0U) {
            throw EngineError(ErrorCode::VulkanUnavailable, "GLFW did not provide Vulkan surface extensions");
        }
        extensions.assign(glfw_extensions, glfw_extensions + glfw_count);
    }
    if (validation_enabled_) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    VkInstanceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.pApplicationInfo = &application;
    create_info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
    create_info.ppEnabledExtensionNames = extensions.empty() ? nullptr : extensions.data();

    VkDebugUtilsMessengerCreateInfoEXT debug_info{};
    if (validation_enabled_) {
        create_info.enabledLayerCount = 1U;
        create_info.ppEnabledLayerNames = &kValidationLayer;
        debug_info = debug_messenger_create_info();
        debug_info.pUserData = &logger_;
        create_info.pNext = &debug_info;
    }

    check(vkCreateInstance(&create_info, nullptr, &instance_), "vkCreateInstance");
}

void VulkanDevice::setup_debug_messenger() {
    VkDebugUtilsMessengerCreateInfoEXT info = debug_messenger_create_info();
    info.pUserData = &logger_;
    auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance_, "vkCreateDebugUtilsMessengerEXT"));
    if (create == nullptr) {
        throw EngineError(ErrorCode::VulkanInitialization, "vkCreateDebugUtilsMessengerEXT is not available");
    }
    check(create(instance_, &info, nullptr, &debug_messenger_), "vkCreateDebugUtilsMessengerEXT");
}

void VulkanDevice::create_surface() {
    check(glfwCreateWindowSurface(instance_, static_cast<GLFWwindow*>(window_), nullptr, &surface_),
          "glfwCreateWindowSurface");
}

void VulkanDevice::pick_physical_device() {
    std::uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance_, &count, nullptr);
    if (count == 0U) {
        throw EngineError(ErrorCode::DeviceSelection, "no Vulkan physical devices found");
    }
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance_, &count, devices.data());

    std::int32_t best_score = -1;
    for (const VkPhysicalDevice candidate : devices) {
        const QueueFamilies families = find_queue_families(candidate, surface_);
        if (!families.complete(!headless_)) {
            continue;
        }
        if (!headless_) {
            const SwapchainSupport support = query_swapchain_support(candidate, surface_);
            if (support.formats.empty() || support.present_modes.empty()) {
                continue;
            }
        }
        if (!headless_ && !device_supports_extensions(candidate, {VK_KHR_SWAPCHAIN_EXTENSION_NAME})) {
            continue;
        }

        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(candidate, &properties);
        std::int32_t score = 50;
        if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            score = 1000;
        } else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
            score = 500;
        } else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
            score = 100;
        }
        if (score > best_score) {
            best_score = score;
            physical_ = candidate;
            graphics_family_ = *families.graphics;
            present_family_ = families.present.value_or(*families.graphics);
        }
    }

    if (physical_ == VK_NULL_HANDLE) {
        throw EngineError(ErrorCode::DeviceSelection, "no usable Vulkan device with a graphics queue");
    }

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(physical_, &properties);
    logger_.info("Vulkan device: ", properties.deviceName);
}

void VulkanDevice::create_device() {
    const float priority = 1.0F;
    std::array<VkDeviceQueueCreateInfo, 2> queue_infos{};
    std::uint32_t queue_count = 0;
    queue_infos[queue_count].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_infos[queue_count].queueFamilyIndex = graphics_family_;
    queue_infos[queue_count].queueCount = 1U;
    queue_infos[queue_count].pQueuePriorities = &priority;
    ++queue_count;
    if (present_family_ != graphics_family_) {
        queue_infos[queue_count].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_infos[queue_count].queueFamilyIndex = present_family_;
        queue_infos[queue_count].queueCount = 1U;
        queue_infos[queue_count].pQueuePriorities = &priority;
        ++queue_count;
    }

    std::vector<const char*> extensions;
    if (!headless_) {
        extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    }
    if (!device_supports_extensions(physical_, extensions)) {
        throw EngineError(ErrorCode::DeviceSelection, "Vulkan device is missing required extensions");
    }

    VkPhysicalDeviceFeatures features{};
    VkDeviceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    create_info.queueCreateInfoCount = queue_count;
    create_info.pQueueCreateInfos = queue_infos.data();
    create_info.pEnabledFeatures = &features;
    create_info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
    create_info.ppEnabledExtensionNames = extensions.empty() ? nullptr : extensions.data();

    check(vkCreateDevice(physical_, &create_info, nullptr, &device_), "vkCreateDevice");
    vkGetDeviceQueue(device_, graphics_family_, 0U, &graphics_queue_);
    if (present_family_ == graphics_family_) {
        present_queue_ = graphics_queue_;
    } else {
        vkGetDeviceQueue(device_, present_family_, 0U, &present_queue_);
    }
}

void VulkanDevice::create_command_pool() {
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex = graphics_family_;
    check(vkCreateCommandPool(device_, &info, nullptr, &command_pool_), "vkCreateCommandPool");
}

void VulkanDevice::wait_idle() const {
    if (device_ != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device_);
    }
}

void VulkanDevice::destroy() {
    if (device_ != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device_);
    }
    if (command_pool_ != VK_NULL_HANDLE) {
        vkDestroyCommandPool(device_, command_pool_, nullptr);
        command_pool_ = VK_NULL_HANDLE;
    }
    if (device_ != VK_NULL_HANDLE) {
        vkDestroyDevice(device_, nullptr);
        device_ = VK_NULL_HANDLE;
    }
    if (surface_ != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance_, surface_, nullptr);
        surface_ = VK_NULL_HANDLE;
    }
    if (debug_messenger_ != VK_NULL_HANDLE) {
        auto destroy_messenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance_, "vkDestroyDebugUtilsMessengerEXT"));
        if (destroy_messenger != nullptr) {
            destroy_messenger(instance_, debug_messenger_, nullptr);
        }
        debug_messenger_ = VK_NULL_HANDLE;
    }
    if (instance_ != VK_NULL_HANDLE) {
        vkDestroyInstance(instance_, nullptr);
        instance_ = VK_NULL_HANDLE;
    }
}

}  // namespace dk::vk
