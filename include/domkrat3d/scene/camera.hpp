#pragma once

#include "domkrat3d/core/math.hpp"

namespace dk {

struct Camera {
    Vec3 position{0.0F, 3.0F, 8.0F};
    Vec3 target{0.0F, 1.0F, 0.0F};
    Vec3 up{0.0F, 1.0F, 0.0F};
    f32 fov_y_degrees{60.0F};
    f32 near_plane{0.1F};
    f32 far_plane{200.0F};
    f32 roll_degrees{0.0F};

    [[nodiscard]] auto forward() const noexcept -> Vec3;
    [[nodiscard]] auto right() const noexcept -> Vec3;
    [[nodiscard]] auto view() const noexcept -> Mat4;
    [[nodiscard]] auto projection(f32 aspect) const noexcept -> Mat4;
    [[nodiscard]] auto view_projection(f32 aspect) const noexcept -> Mat4;
    [[nodiscard]] auto aspect_safe(f32 aspect) const noexcept -> f32;
};

}  // namespace dk
