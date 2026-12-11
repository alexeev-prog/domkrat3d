#pragma once

#include <memory>
#include <string>

#include "domkrat3d/core/log.hpp"
#include "domkrat3d/game/input.hpp"

namespace dk {

struct WindowConfig {
    u32 width{1280};
    u32 height{720};
    std::string title{"domkrat3d"};
    bool resizable{true};
};

class IWindow {
  public:
    virtual ~IWindow() = default;

    [[nodiscard]] virtual auto should_close() const noexcept -> bool = 0;
    virtual void poll_events() = 0;
    [[nodiscard]] virtual auto framebuffer_width() const noexcept -> u32 = 0;
    [[nodiscard]] virtual auto framebuffer_height() const noexcept -> u32 = 0;
    [[nodiscard]] virtual auto was_resized() noexcept -> bool = 0;
    [[nodiscard]] virtual auto input() noexcept -> InputState& = 0;
    virtual void set_cursor_captured(bool captured) = 0;
    [[nodiscard]] virtual auto cursor_captured() const noexcept -> bool = 0;
    [[nodiscard]] virtual auto native_handle() noexcept -> void* = 0;
    virtual void request_close() = 0;
};

[[nodiscard]] auto create_glfw_window(const WindowConfig& config, Logger& logger)
    -> std::unique_ptr<IWindow>;

}  // namespace dk
