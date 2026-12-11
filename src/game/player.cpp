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

auto support_height(Vec2 point, f32 height, std::span<const CircleObstacle> obstacles) noexcept -> f32 {
    f32 support = 0.0F;
    for (const CircleObstacle& obstacle : obstacles) {
        if (obstacle.height <= 0.0F || height < obstacle.height - 0.06F) {
            continue;
        }
        const f32 radius = obstacle.radius * 0.92F;
        if (length_squared(point - obstacle.center) <= radius * radius) {
            support = std::max(support, obstacle.height);
        }
    }
    return support;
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
    climbing_ = false;
    dashing_ = false;
    climb_height_ = 0.0F;
    climb_progress_ = 0.0F;
    climb_center_ = {};
    climb_normal_ = {};
    climb_radius_ = 0.0F;
    dash_timer_ = 0.0F;
    dash_cooldown_ = 0.0F;
    dash_direction_ = {};
    action_flags_ = 0U;
}

auto Player::horizontal_speed() const noexcept -> f32 {
    return std::sqrt((velocity_.x * velocity_.x) + (velocity_.z * velocity_.z));
}

auto Player::consume_landing_impact() noexcept -> f32 {
    const f32 impact = landing_impact_;
    landing_impact_ = 0.0F;
    return impact;
}

auto Player::consume_action_flags() noexcept -> u32 {
    const u32 flags = action_flags_;
    action_flags_ = 0U;
    return flags;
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

    if (jump_buffer_ > 0.0F && coyote_timer_ > 0.0F && !climbing_) {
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
    const Vec3 wish_direction = normalized(wish);

    dash_cooldown_ = std::max(0.0F, dash_cooldown_ - delta);

    if (climbing_) {
        if (input.jump) {
            climbing_ = false;
            grounded_ = false;
            velocity_.y = config_.jump_speed * 0.85F;
            jump_buffer_ = 0.0F;
        } else if (input.climb) {
            position_.y += config_.climb_speed * delta;
            climb_progress_ = climb_height_ > 0.0F ? clamp(position_.y / climb_height_, 0.0F, 1.0F) : 1.0F;
            const Vec2 side = climb_center_ + (climb_normal_ * (climb_radius_ + (config_.radius * 0.72F)));
            position_.x = side.x;
            position_.z = side.y;
            velocity_ = {};
            if (position_.y >= climb_height_) {
                position_.y = climb_height_;
                climbing_ = false;
                grounded_ = true;
                const Vec2 top = climb_center_ + (climb_normal_ * (climb_radius_ * 0.35F));
                position_.x = top.x;
                position_.z = top.y;
                climb_progress_ = 1.0F;
            }
        } else {
            climbing_ = false;
            grounded_ = false;
            velocity_ = {};
        }
        lean_ = lerp(lean_, 0.0F, 1.0F - std::exp(-10.0F * delta));
        return;
    }

    if (input.climb && !dashing_) {
        const Vec2 point{position_.x, position_.z};
        for (const CircleObstacle& obstacle : obstacles) {
            if (!obstacle.climbable || obstacle.height <= 0.1F || position_.y >= obstacle.height - 0.05F) {
                continue;
            }
            const Vec2 offset = point - obstacle.center;
            const f32 distance_to_obstacle = length(offset);
            if (distance_to_obstacle > obstacle.radius + config_.radius + 0.35F) {
                continue;
            }
            climbing_ = true;
            grounded_ = false;
            dashing_ = false;
            velocity_ = {};
            climb_center_ = obstacle.center;
            climb_radius_ = obstacle.radius;
            climb_height_ = obstacle.height;
            climb_normal_ = distance_to_obstacle > kEpsilon ? offset / distance_to_obstacle : Vec2{1.0F, 0.0F};
            const Vec2 side = climb_center_ + (climb_normal_ * (climb_radius_ + (config_.radius * 0.72F)));
            position_.x = side.x;
            position_.z = side.y;
            climb_progress_ = clamp(position_.y / climb_height_, 0.0F, 1.0F);
            action_flags_ |= kPlayerActionClimb;
            return;
        }
    }

    if (input.dash && !dashing_ && dash_cooldown_ <= 0.0F) {
        dashing_ = true;
        dash_timer_ = config_.dash_time;
        dash_cooldown_ = config_.dash_cooldown;
        dash_direction_ = length_squared(wish_direction) > kEpsilon
                              ? Vec2{wish_direction.x, wish_direction.z}
                              : Vec2{std::sin(facing_yaw_), std::cos(facing_yaw_)};
        action_flags_ |= kPlayerActionDash;
    }

    Vec3 horizontal{velocity_.x, 0.0F, velocity_.z};
    const f32 target_speed = input.sprint ? config_.sprint_speed : config_.walk_speed;
    f32 lean_target = 0.0F;

    if (dashing_) {
        dash_timer_ -= delta;
        horizontal = Vec3{dash_direction_.x, 0.0F, dash_direction_.y} * config_.dash_speed;
        if (dash_timer_ <= 0.0F) {
            dashing_ = false;
            horizontal = horizontal * 0.45F;
        }
    } else if (wish_length > kMinMoveSpeed) {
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

    move_horizontal(delta, arena_radius, obstacles);

    const Vec2 point{position_.x, position_.z};
    const f32 support = support_height(point, position_.y, obstacles);
    if (grounded_) {
        if (position_.y > support + 0.06F) {
            grounded_ = false;
            velocity_.y = 0.0F;
        } else {
            position_.y = support;
            velocity_.y = 0.0F;
        }
    }
    if (!grounded_) {
        velocity_.y -= config_.gravity * delta;
        position_.y += velocity_.y * delta;
        const f32 landing = support_height(point, position_.y, obstacles);
        if (position_.y <= landing) {
            if (velocity_.y < 0.0F) {
                landing_impact_ = -velocity_.y;
            }
            position_.y = landing;
            velocity_.y = 0.0F;
            grounded_ = true;
        }
    }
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
        if (obstacle.height > 0.1F && position_.y >= obstacle.height - 0.05F) {
            continue;
        }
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
