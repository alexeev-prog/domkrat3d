#include <algorithm>
#include <cmath>

#include "domkrat3d/game/player.hpp"

namespace dk {

namespace {

constexpr f32 kMinMoveSpeed = 0.15F;
constexpr f32 kMaxStep = 0.1F;

auto approach_angle(f32 current, f32 target, f32 amount) noexcept -> f32 {
    const f32 delta = std::remainder(target - current, kTau);
    if (std::abs(delta) <= amount) {
        return target;
    }
    return current + (sign_of(delta) * amount);
}

}  // namespace

Player::Player(PlayerConfig config)
    : config_(config) {}

void Player::spawn(Vec3 position) noexcept {
    position_ = position;
    velocity_ = {};
    facing_yaw_ = 0.0F;
    walk_phase_ = 0.0F;
    lean_ = 0.0F;
    jump_buffer_ = 0.0F;
    coyote_timer_ = config_.coyote_time;
    landing_impact_ = 0.0F;
    grounded_ = true;
}

auto Player::horizontal_speed() const noexcept -> f32 {
    return std::sqrt((velocity_.x * velocity_.x) + (velocity_.z * velocity_.z));
}

auto Player::consume_landing_impact() noexcept -> f32 {
    const f32 impact = landing_impact_;
    landing_impact_ = 0.0F;
    return impact;
}

void Player::update(f32 delta_seconds,
                    const PlayerInput& input,
                    f32 camera_yaw,
                    f32 arena_radius,
                    std::span<const CircleObstacle> obstacles) noexcept {
    const f32 delta = std::isfinite(delta_seconds) ? clamp(delta_seconds, 0.0F, kMaxStep) : 0.0F;

    if (input.jump) {
        jump_buffer_ = config_.jump_buffer_time;
    }

    if (grounded_) {
        coyote_timer_ = config_.coyote_time;
    } else {
        coyote_timer_ = std::max(0.0F, coyote_timer_ - delta);
    }

    if (jump_buffer_ > 0.0F && coyote_timer_ > 0.0F) {
        velocity_.y = config_.jump_speed;
        grounded_ = false;
        jump_buffer_ = 0.0F;
        coyote_timer_ = 0.0F;
    } else {
        jump_buffer_ = std::max(0.0F, jump_buffer_ - delta);
    }

    const Vec3 forward{-std::sin(camera_yaw), 0.0F, -std::cos(camera_yaw)};
    const Vec3 right{std::cos(camera_yaw), 0.0F, -std::sin(camera_yaw)};
    Vec3 wish = (forward * input.move.y) + (right * input.move.x);
    const f32 wish_length = length(wish);
    if (wish_length > 1.0F) {
        wish = wish / wish_length;
    }

    Vec3 horizontal{velocity_.x, 0.0F, velocity_.z};
    const f32 target_speed = input.sprint ? config_.sprint_speed : config_.walk_speed;
    f32 lean_target = 0.0F;

    if (wish_length > kMinMoveSpeed) {
        const Vec3 target = normalized(wish) * target_speed;
        const f32 blend = std::min(1.0F, config_.acceleration * delta);
        horizontal = horizontal + ((target - horizontal) * blend);
        lean_target = dot(normalized(wish), right) * 0.16F;
    } else {
        const f32 damping = std::min(1.0F, config_.friction * delta);
        horizontal = horizontal - (horizontal * damping);
    }

    if (horizontal_speed() > kMinMoveSpeed) {
        const f32 desired_yaw = std::atan2(horizontal.x, horizontal.z);
        facing_yaw_ = approach_angle(facing_yaw_, desired_yaw, 10.0F * delta);
        walk_phase_ += horizontal_speed() * delta * 2.4F;
    }
    lean_ = lerp(lean_, lean_target, 1.0F - std::exp(-10.0F * delta));

    velocity_.x = horizontal.x;
    velocity_.z = horizontal.z;

    if (!grounded_) {
        velocity_.y -= config_.gravity * delta;
        position_.y += velocity_.y * delta;
        if (position_.y <= 0.0F) {
            if (velocity_.y < 0.0F) {
                landing_impact_ = -velocity_.y;
            }
            position_.y = 0.0F;
            velocity_.y = 0.0F;
            grounded_ = true;
        }
    } else {
        position_.y = 0.0F;
        velocity_.y = 0.0F;
    }

    move_horizontal(delta, arena_radius, obstacles);
}

void Player::move_horizontal(f32 delta_seconds,
                             f32 arena_radius,
                             std::span<const CircleObstacle> obstacles) noexcept {
    Vec2 position_2d{position_.x, position_.z};
    Vec2 velocity_2d{velocity_.x, velocity_.z};
    position_2d = position_2d + (velocity_2d * delta_seconds);

    const f32 boundary = std::max(0.0F, arena_radius - config_.radius);
    const f32 radial_distance = length(position_2d);
    if (radial_distance > boundary) {
        const Vec2 outward = radial_distance > kEpsilon ? position_2d / radial_distance : Vec2{1.0F, 0.0F};
        position_2d = outward * boundary;
        const f32 outward_speed = dot(velocity_2d, outward);
        if (outward_speed > 0.0F) {
            velocity_2d = velocity_2d - (outward * outward_speed);
        }
    }

    for (const CircleObstacle& obstacle : obstacles) {
        const Vec2 offset = position_2d - obstacle.center;
        const f32 minimum = obstacle.radius + config_.radius;
        const f32 distance_to_obstacle = length(offset);
        if (distance_to_obstacle < minimum) {
            const Vec2 normal = distance_to_obstacle > kEpsilon ? offset / distance_to_obstacle : Vec2{1.0F, 0.0F};
            position_2d = obstacle.center + (normal * minimum);
            const f32 inward_speed = dot(velocity_2d, normal);
            if (inward_speed < 0.0F) {
                velocity_2d = velocity_2d - (normal * inward_speed);
            }
        }
    }

    position_.x = position_2d.x;
    position_.z = position_2d.y;
    velocity_.x = velocity_2d.x;
    velocity_.z = velocity_2d.y;
}

}  // namespace dk
