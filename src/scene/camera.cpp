#include <cmath>

#include "domkrat3d/scene/camera.hpp"

namespace dk {

auto Camera::forward() const noexcept -> Vec3 {
    const Vec3 direction = target - position;
    const f32 magnitude = length(direction);
    return magnitude > kEpsilon ? direction / magnitude : Vec3{0.0F, 0.0F, -1.0F};
}

auto Camera::right() const noexcept -> Vec3 {
    Vec3 right_vector = normalized(cross(forward(), up));
    if (length_squared(right_vector) < kEpsilon) {
        right_vector = normalized(cross(forward(), {0.0F, 0.0F, 1.0F}));
    }
    if (length_squared(right_vector) < kEpsilon) {
        right_vector = {1.0F, 0.0F, 0.0F};
    }
    return right_vector;
}

auto Camera::view() const noexcept -> Mat4 {
    const Vec3 forward_vector = forward();
    Vec3 up_vector = up;
    if (std::abs(roll_degrees) > kEpsilon) {
        const Quat roll = from_axis_angle(forward_vector, radians(roll_degrees));
        up_vector = rotate(roll, up_vector);
    }
    return Mat4::look_at(position, target, up_vector);
}

auto Camera::aspect_safe(f32 aspect) const noexcept -> f32 {
    return aspect > kEpsilon ? aspect : 1.0F;
}

auto Camera::projection(f32 aspect) const noexcept -> Mat4 {
    const f32 field_of_view = radians(clamp(fov_y_degrees, 1.0F, 179.0F));
    const f32 near_value = std::max(near_plane, 1.0e-4F);
    const f32 far_value = std::max(far_plane, near_value + 1.0e-3F);
    return Mat4::perspective(field_of_view, aspect_safe(aspect), near_value, far_value);
}

auto Camera::view_projection(f32 aspect) const noexcept -> Mat4 {
    return projection(aspect) * view();
}

}  // namespace dk
