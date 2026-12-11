#include "domkrat3d/game/input.hpp"

namespace dk {

void InputState::new_frame() noexcept {
    pressed.fill(false);
    released.fill(false);
    mouse_pressed.fill(false);
    mouse_delta_x = 0.0F;
    mouse_delta_y = 0.0F;
    wheel = 0.0F;
}

void InputState::set_key(Key key, bool is_down) noexcept {
    const usize index = key_index(key);
    if (index >= kKeyCount) {
        return;
    }
    if (is_down) {
        if (!down[index]) {
            pressed[index] = true;
        }
    } else if (down[index]) {
        released[index] = true;
    }
    down[index] = is_down;
}

void InputState::set_mouse(MouseButton button, bool is_down) noexcept {
    const usize index = mouse_index(button);
    if (index >= kMouseButtonCount) {
        return;
    }
    if (is_down && !mouse_down[index]) {
        mouse_pressed[index] = true;
    }
    mouse_down[index] = is_down;
}

auto InputState::is_down(Key key) const noexcept -> bool {
    const usize index = key_index(key);
    return index < kKeyCount ? down[index] : false;
}

auto InputState::was_pressed(Key key) const noexcept -> bool {
    const usize index = key_index(key);
    return index < kKeyCount ? pressed[index] : false;
}

auto InputState::was_released(Key key) const noexcept -> bool {
    const usize index = key_index(key);
    return index < kKeyCount ? released[index] : false;
}

auto InputState::is_mouse_down(MouseButton button) const noexcept -> bool {
    const usize index = mouse_index(button);
    return index < kMouseButtonCount ? mouse_down[index] : false;
}

auto InputState::was_mouse_pressed(MouseButton button) const noexcept -> bool {
    const usize index = mouse_index(button);
    return index < kMouseButtonCount ? mouse_pressed[index] : false;
}

auto InputState::axis(Key negative, Key positive) const noexcept -> f32 {
    const f32 low = is_down(negative) ? 1.0F : 0.0F;
    const f32 high = is_down(positive) ? 1.0F : 0.0F;
    return high - low;
}

}  // namespace dk
