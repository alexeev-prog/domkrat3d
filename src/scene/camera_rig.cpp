#include <cmath>

#include "domkrat3d/core/random.hpp"
#include "domkrat3d/scene/camera_rig.hpp"

namespace dk {

namespace {

auto smoothing_factor(f32 rate, f32 delta_seconds) noexcept -> f32 {
    return 1.0F - std::exp(-rate * delta_seconds);
}

auto wrap_angle(f32 angle) noexcept -> f32 {
    return std::remainder(angle, kTau);
}

}  // namespace

CameraRig::CameraRig(CameraRigConfig config)
    : config_(config) {}

auto CameraRig::desired_offset() const noexcept -> Vec3 {
    const f32 horizontal = std::cos(pitch_) * config_.distance;
    return {std::sin(yaw_) * horizontal,
            config_.height + (std::sin(pitch_) * config_.distance),
            std::cos(yaw_) * horizontal};
}

void CameraRig::reset(Vec3 target, f32 yaw) noexcept {
    yaw_ = wrap_angle(yaw);
    pitch_ = 0.18F;
    trauma_ = 0.0F;
    shake_time_ = 0.0F;
    target_fov_ = config_.fov;
    smoothed_look_ahead_ = {};
    smoothed_position_ = target + desired_offset();
    camera_.position = smoothed_position_;
    camera_.target = target + Vec3{0.0F, config_.look_height, 0.0F};
    camera_.fov_y_degrees = config_.fov;
    camera_.roll_degrees = 0.0F;
}

void CameraRig::add_trauma(f32 amount) noexcept {
    trauma_ = clamp(trauma_ + amount, 0.0F, 1.0F);
}

void CameraRig::update(f32 delta_seconds,
                       Vec3 target,
                       Vec2 look_delta,
                       bool sprint,
                       bool grounded,
                       Vec3 target_velocity) noexcept {
    const f32 delta = std::isfinite(delta_seconds) ? clamp(delta_seconds, 0.0F, 0.1F) : 0.0F;

    const f32 yaw_delta = config_.invert_x ? -look_delta.x : look_delta.x;
    yaw_ = wrap_angle(yaw_ + (yaw_delta * config_.yaw_sensitivity));
    const f32 pitch_delta = config_.invert_y ? -look_delta.y : look_delta.y;
    pitch_ = clamp(pitch_ + (pitch_delta * config_.pitch_sensitivity), config_.min_pitch, config_.max_pitch);

    const Vec3 desired = target + desired_offset();
    smoothed_position_ = lerp(smoothed_position_, desired, smoothing_factor(config_.position_smoothing, delta));

    const Vec3 velocity_flat{target_velocity.x, 0.0F, target_velocity.z};
    Vec3 desired_look_ahead{};
    const f32 speed = length(velocity_flat);
    if (speed > 0.2F) {
        desired_look_ahead = (velocity_flat / speed) * config_.look_ahead;
    }
    smoothed_look_ahead_ = lerp(smoothed_look_ahead_, desired_look_ahead, smoothing_factor(4.0F, delta));

    target_fov_ = sprint ? config_.sprint_fov : config_.fov;
    camera_.fov_y_degrees =
        lerp(camera_.fov_y_degrees, target_fov_, smoothing_factor(config_.fov_smoothing, delta));

    trauma_ = std::max(0.0F, trauma_ - (config_.trauma_decay * delta));
    const f32 shake = config_.shake_enabled ? trauma_ * trauma_ : 0.0F;
    shake_time_ += delta * (6.0F + (10.0F * shake));

    const Vec3 shake_offset{(value_noise(shake_time_ * 1.7F, 11U) - 0.5F) * 2.0F * config_.shake_translation * shake,
                            (value_noise(shake_time_ * 1.3F, 23U) - 0.5F) * 2.0F * config_.shake_translation * shake,
                            (value_noise(shake_time_ * 1.9F, 37U) - 0.5F) * 2.0F * config_.shake_translation * shake};
    const Vec3 look_offset{(value_noise(shake_time_ * 2.1F, 53U) - 0.5F) * 2.0F * config_.shake_rotation * shake,
                           (value_noise(shake_time_ * 1.5F, 71U) - 0.5F) * 2.0F * config_.shake_rotation * shake,
                           (value_noise(shake_time_ * 2.3F, 89U) - 0.5F) * 2.0F * config_.shake_rotation * shake};

    camera_.position = smoothed_position_ + shake_offset;
    camera_.position.y = std::max(camera_.position.y, config_.min_height);
    camera_.target = target + Vec3{0.0F, config_.look_height, 0.0F} + smoothed_look_ahead_ + look_offset;

    const f32 lateral = dot(target_velocity, Vec3{std::cos(yaw_), 0.0F, -std::sin(yaw_)});
    const f32 roll_target = (grounded ? 0.0F : 0.8F) + (lateral * 0.10F);
    camera_.roll_degrees = lerp(camera_.roll_degrees,
                                (roll_target * 0.5F) + ((value_noise(shake_time_ * 2.7F, 101U) - 0.5F) * 2.0F * shake),
                                smoothing_factor(5.0F, delta));
    camera_.near_plane = 0.1F;
    camera_.far_plane = 200.0F;
}

void CameraRig::zoom(f32 steps) noexcept {
    if (!std::isfinite(steps)) {
        return;
    }
    set_distance(config_.distance - (steps * 0.45F));
}

void CameraRig::set_distance(f32 distance) noexcept {
    if (!std::isfinite(distance)) {
        return;
    }
    config_.distance = clamp(distance, config_.min_distance, config_.max_distance);
}

void CameraRig::set_fov(f32 fov) noexcept {
    if (!std::isfinite(fov)) {
        return;
    }
    config_.fov = clamp(fov, 35.0F, 90.0F);
    config_.sprint_fov = clamp(config_.sprint_fov, config_.fov, 100.0F);
    target_fov_ = config_.fov;
}

void CameraRig::set_sensitivity(f32 yaw_sensitivity, f32 pitch_sensitivity) noexcept {
    if (std::isfinite(yaw_sensitivity) && yaw_sensitivity > 0.0F) {
        config_.yaw_sensitivity = yaw_sensitivity;
    }
    if (std::isfinite(pitch_sensitivity) && pitch_sensitivity > 0.0F) {
        config_.pitch_sensitivity = pitch_sensitivity;
    }
}

void CameraRig::set_invert_x(bool invert) noexcept {
    config_.invert_x = invert;
}

void CameraRig::set_invert_y(bool invert) noexcept {
    config_.invert_y = invert;
}

void CameraRig::set_shake_enabled(bool enabled) noexcept {
    config_.shake_enabled = enabled;
    if (!enabled) {
        trauma_ = 0.0F;
    }
}

}  // namespace dk
