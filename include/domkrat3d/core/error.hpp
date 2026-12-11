#pragma once

#include <stdexcept>
#include <string>

#include "domkrat3d/core/types.hpp"

namespace dk {

enum class ErrorCode : u8 {
    InvalidArgument = 0,
    WindowCreation,
    VulkanUnavailable,
    VulkanInitialization,
    SurfaceCreation,
    DeviceSelection,
    SwapchainCreation,
    ShaderCompilation,
    ResourceCreation,
    AssetGeneration,
};

[[nodiscard]] auto to_string(ErrorCode code) noexcept -> const char*;

class EngineError final : public std::runtime_error {
  public:
    EngineError(ErrorCode code, const std::string& message);

    [[nodiscard]] auto code() const noexcept -> ErrorCode {
        return code_;
    }

  private:
    ErrorCode code_;
};

}  // namespace dk
