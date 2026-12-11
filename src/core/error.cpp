#include "domkrat3d/core/error.hpp"

namespace dk {

auto to_string(ErrorCode code) noexcept -> const char* {
    switch (code) {
        case ErrorCode::InvalidArgument:
            return "invalid_argument";
        case ErrorCode::WindowCreation:
            return "window_creation";
        case ErrorCode::VulkanUnavailable:
            return "vulkan_unavailable";
        case ErrorCode::VulkanInitialization:
            return "vulkan_initialization";
        case ErrorCode::SurfaceCreation:
            return "surface_creation";
        case ErrorCode::DeviceSelection:
            return "device_selection";
        case ErrorCode::SwapchainCreation:
            return "swapchain_creation";
        case ErrorCode::ShaderCompilation:
            return "shader_compilation";
        case ErrorCode::ResourceCreation:
            return "resource_creation";
        case ErrorCode::AssetGeneration:
            return "asset_generation";
    }
    return "unknown";
}

EngineError::EngineError(ErrorCode code, const std::string& message)
    : std::runtime_error(std::string(to_string(code)) + ": " + message)
    , code_(code) {}

}  // namespace dk
