#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "domkrat3d/core/error.hpp"
#include "domkrat3d/platform/window.hpp"

namespace dk {

namespace {

auto map_key(int key) -> std::optional<Key> {
    switch (key) {
        case GLFW_KEY_W:
            return Key::W;
        case GLFW_KEY_A:
            return Key::A;
        case GLFW_KEY_S:
            return Key::S;
        case GLFW_KEY_D:
            return Key::D;
        case GLFW_KEY_Q:
            return Key::Q;
        case GLFW_KEY_E:
            return Key::E;
        case GLFW_KEY_R:
            return Key::R;
        case GLFW_KEY_F:
            return Key::F;
        case GLFW_KEY_SPACE:
            return Key::Space;
        case GLFW_KEY_LEFT_SHIFT:
            return Key::LeftShift;
        case GLFW_KEY_ESCAPE:
            return Key::Escape;
        case GLFW_KEY_ENTER:
            return Key::Enter;
        case GLFW_KEY_UP:
            return Key::Up;
        case GLFW_KEY_DOWN:
            return Key::Down;
        case GLFW_KEY_LEFT:
            return Key::Left;
        case GLFW_KEY_RIGHT:
            return Key::Right;
        case GLFW_KEY_F12:
            return Key::F12;
        case GLFW_KEY_TAB:
            return Key::Tab;
        case GLFW_KEY_P:
            return Key::P;
        case GLFW_KEY_M:
            return Key::M;
        case GLFW_KEY_F1:
            return Key::F1;
        case GLFW_KEY_1:
            return Key::Num1;
        case GLFW_KEY_2:
            return Key::Num2;
        case GLFW_KEY_3:
            return Key::Num3;
        case GLFW_KEY_4:
            return Key::Num4;
        case GLFW_KEY_C:
            return Key::C;
        default:
            return std::nullopt;
    }
}

auto map_mouse(int button) -> std::optional<MouseButton> {
    switch (button) {
        case GLFW_MOUSE_BUTTON_LEFT:
            return MouseButton::Left;
        case GLFW_MOUSE_BUTTON_RIGHT:
            return MouseButton::Right;
        case GLFW_MOUSE_BUTTON_MIDDLE:
            return MouseButton::Middle;
        default:
            return std::nullopt;
    }
}

class GlfwWindow final : public IWindow {
  public:
    GlfwWindow(const WindowConfig& config, Logger& logger)
        : captured_(false)
        , last_cursor_x_(0.0)
        , last_cursor_y_(0.0) {
        static_cast<void>(logger);
        if (glfwInit() == GLFW_FALSE) {
            throw EngineError(ErrorCode::WindowCreation, "glfwInit failed");
        }
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, config.resizable ? GLFW_TRUE : GLFW_FALSE);
        window_ = glfwCreateWindow(static_cast<int>(config.width),
                                   static_cast<int>(config.height),
                                   config.title.c_str(),
                                   nullptr,
                                   nullptr);
        if (window_ == nullptr) {
            glfwTerminate();
            throw EngineError(ErrorCode::WindowCreation, "glfwCreateWindow failed");
        }
        glfwSetWindowUserPointer(window_, this);
        glfwSetKeyCallback(window_, &GlfwWindow::key_callback);
        glfwSetMouseButtonCallback(window_, &GlfwWindow::mouse_button_callback);
        glfwSetCursorPosCallback(window_, &GlfwWindow::cursor_callback);
        glfwSetScrollCallback(window_, &GlfwWindow::scroll_callback);
        glfwSetFramebufferSizeCallback(window_, &GlfwWindow::resize_callback);
        glfwSetWindowSizeLimits(window_, 320, 240, GLFW_DONT_CARE, GLFW_DONT_CARE);
        glfwGetCursorPos(window_, &last_cursor_x_, &last_cursor_y_);
    }

    ~GlfwWindow() override {
        if (window_ != nullptr) {
            glfwDestroyWindow(window_);
            window_ = nullptr;
        }
        glfwTerminate();
    }

    [[nodiscard]] auto should_close() const noexcept -> bool override {
        return window_ == nullptr || glfwWindowShouldClose(window_) == GLFW_TRUE;
    }

    void poll_events() override {
        input_.new_frame();
        glfwPollEvents();
    }

    [[nodiscard]] auto framebuffer_width() const noexcept -> u32 override {
        int width = 0;
        int height = 0;
        if (window_ != nullptr) {
            glfwGetFramebufferSize(window_, &width, &height);
        }
        return static_cast<u32>(std::max(width, 0));
    }

    [[nodiscard]] auto framebuffer_height() const noexcept -> u32 override {
        int width = 0;
        int height = 0;
        if (window_ != nullptr) {
            glfwGetFramebufferSize(window_, &width, &height);
        }
        return static_cast<u32>(std::max(height, 0));
    }

    [[nodiscard]] auto was_resized() noexcept -> bool override {
        const bool resized = resized_;
        resized_ = false;
        return resized;
    }

    [[nodiscard]] auto input() noexcept -> InputState& override {
        return input_;
    }

    void set_cursor_captured(bool captured) override {
        if (window_ == nullptr || captured_ == captured) {
            return;
        }
        captured_ = captured;
        if (captured_) {
            glfwGetCursorPos(window_, &last_cursor_x_, &last_cursor_y_);
            glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            if (glfwRawMouseMotionSupported() == GLFW_TRUE) {
                glfwSetInputMode(window_, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
            }
        } else {
            glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            if (glfwRawMouseMotionSupported() == GLFW_TRUE) {
                glfwSetInputMode(window_, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
            }
            glfwGetCursorPos(window_, &last_cursor_x_, &last_cursor_y_);
        }
        input_.cursor_captured = captured_;
    }

    [[nodiscard]] auto cursor_captured() const noexcept -> bool override {
        return captured_;
    }

    [[nodiscard]] auto native_handle() noexcept -> void* override {
        return window_;
    }

    void request_close() override {
        if (window_ != nullptr) {
            glfwSetWindowShouldClose(window_, GLFW_TRUE);
        }
    }

  private:
    static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
        static_cast<void>(scancode);
        static_cast<void>(mods);
        auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
        if (self == nullptr) {
            return;
        }
        const auto mapped = map_key(key);
        if (!mapped.has_value()) {
            return;
        }
        if (action == GLFW_PRESS) {
            self->input_.set_key(*mapped, true);
        } else if (action == GLFW_RELEASE) {
            self->input_.set_key(*mapped, false);
        }
    }

    static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
        static_cast<void>(mods);
        auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
        if (self == nullptr) {
            return;
        }
        const auto mapped = map_mouse(button);
        if (mapped.has_value()) {
            self->input_.set_mouse(*mapped, action == GLFW_PRESS);
        }
    }

    static void cursor_callback(GLFWwindow* window, double x, double y) {
        auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
        if (self == nullptr) {
            return;
        }
        const double delta_x = x - self->last_cursor_x_;
        const double delta_y = y - self->last_cursor_y_;
        self->last_cursor_x_ = x;
        self->last_cursor_y_ = y;
        self->input_.mouse_x = static_cast<f32>(x);
        self->input_.mouse_y = static_cast<f32>(y);
        if (self->captured_) {
            self->input_.mouse_delta_x += static_cast<f32>(delta_x);
            self->input_.mouse_delta_y += static_cast<f32>(delta_y);
        }
    }

    static void scroll_callback(GLFWwindow* window, double x_offset, double y_offset) {
        static_cast<void>(x_offset);
        auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
        if (self != nullptr) {
            self->input_.wheel += static_cast<f32>(y_offset);
        }
    }

    static void resize_callback(GLFWwindow* window, int width, int height) {
        static_cast<void>(width);
        static_cast<void>(height);
        auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
        if (self != nullptr) {
            self->resized_ = true;
        }
    }

    GLFWwindow* window_{nullptr};
    InputState input_{};
    bool captured_{false};
    bool resized_{false};
    double last_cursor_x_{0.0};
    double last_cursor_y_{0.0};
};

}  // namespace

auto create_glfw_window(const WindowConfig& config, Logger& logger) -> std::unique_ptr<IWindow> {
    return std::make_unique<GlfwWindow>(config, logger);
}

}  // namespace dk
