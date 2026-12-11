#pragma once

#include <array>

#include "domkrat3d/core/types.hpp"

namespace dk {

enum class Key : u8 {
    W = 0,
    A,
    S,
    D,
    Q,
    E,
    R,
    F,
    Space,
    LeftShift,
    Escape,
    Enter,
    Up,
    Down,
    Left,
    Right,
    F12,
    Tab,
    P,
    M,
    F1,
    Num1,
    Num2,
    Num3,
    Num4,
    C,
    Count
};

enum class MouseButton : u8 { Left = 0, Right, Middle, Count };

inline constexpr usize kKeyCount = static_cast<usize>(Key::Count);
inline constexpr usize kMouseButtonCount = static_cast<usize>(MouseButton::Count);

[[nodiscard]] constexpr auto key_index(Key key) noexcept -> usize {
    return static_cast<usize>(key);
}

[[nodiscard]] constexpr auto mouse_index(MouseButton button) noexcept -> usize {
    return static_cast<usize>(button);
}

struct InputState {
    std::array<bool, kKeyCount> down{};
    std::array<bool, kKeyCount> pressed{};
    std::array<bool, kKeyCount> released{};
    std::array<bool, kMouseButtonCount> mouse_down{};
    std::array<bool, kMouseButtonCount> mouse_pressed{};

    f32 mouse_delta_x{0.0F};
    f32 mouse_delta_y{0.0F};
    f32 mouse_x{0.0F};
    f32 mouse_y{0.0F};
    f32 wheel{0.0F};
    u32 viewport_width{0};
    u32 viewport_height{0};
    bool cursor_captured{false};
    bool quit{false};

    void new_frame() noexcept;
    void set_key(Key key, bool is_down) noexcept;
    void set_mouse(MouseButton button, bool is_down) noexcept;

    [[nodiscard]] auto is_down(Key key) const noexcept -> bool;
    [[nodiscard]] auto was_pressed(Key key) const noexcept -> bool;
    [[nodiscard]] auto was_released(Key key) const noexcept -> bool;
    [[nodiscard]] auto is_mouse_down(MouseButton button) const noexcept -> bool;
    [[nodiscard]] auto was_mouse_pressed(MouseButton button) const noexcept -> bool;
    [[nodiscard]] auto axis(Key negative, Key positive) const noexcept -> f32;
};

}  // namespace dk
