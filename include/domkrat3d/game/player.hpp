#pragma once

#include <span>

#include "domkrat3d/core/math.hpp"
#include "domkrat3d/game/input.hpp"

namespace dk {

inline constexpr u32 kPlayerActionClimb = 1U << 0U;
inline constexpr u32 kPlayerActionDash = 1U << 1U;

struct PlayerConfig {
    f32 walk_speed{4.2F};
    f32 sprint_speed{7.0F};
    f32 acceleration{28.0F};
    f32 friction{14.0F};
    f32 gravity{18.0F};
    f32 jump_speed{6.4F};
    f32 radius{0.38F};
    f32 coyote_time{0.10F};
    f32 jump_buffer_time{0.12F};
    f32 height{1.7F};
    f32 climb_speed{2.2F};
    f32 dash_speed{10.0F};
    f32 dash_time{0.16F};
    f32 dash_cooldown{0.8F};
};

struct PlayerInput {
    Vec2 move{};
    bool jump{false};
    bool sprint{false};
    bool climb{false};
    bool dash{false};
};

struct CircleObstacle {
    Vec2 center{};
    f32 radius{0.5F};
    f32 height{0.0F};
    bool climbable{false};
};

class Player {
  public:
    explicit Player(PlayerConfig config = {});

    void spawn(Vec3 position) noexcept;
    void update(f32 delta_seconds,
                const PlayerInput& input,
                f32 camera_yaw,
                f32 arena_radius,
                std::span<const CircleObstacle> obstacles) noexcept;

    [[nodiscard]] auto position() const noexcept -> Vec3 {
        return position_;
    }
    [[nodiscard]] auto velocity() const noexcept -> Vec3 {
        return velocity_;
    }
    [[nodiscard]] auto config() const noexcept -> const PlayerConfig& {
        return config_;
    }
    [[nodiscard]] auto grounded() const noexcept -> bool {
        return grounded_;
    }
    [[nodiscard]] auto facing_yaw() const noexcept -> f32 {
        return facing_yaw_;
    }
    [[nodiscard]] auto walk_phase() const noexcept -> f32 {
        return walk_phase_;
    }
    [[nodiscard]] auto lean() const noexcept -> f32 {
        return lean_;
    }
    [[nodiscard]] auto horizontal_speed() const noexcept -> f32;
    [[nodiscard]] auto consume_landing_impact() noexcept -> f32;
    [[nodiscard]] auto jump_buffer() const noexcept -> f32 {
        return jump_buffer_;
    }
    [[nodiscard]] auto coyote_timer() const noexcept -> f32 {
        return coyote_timer_;
    }
    [[nodiscard]] auto climbing() const noexcept -> bool {
        return climbing_;
    }
    [[nodiscard]] auto dashing() const noexcept -> bool {
        return dashing_;
    }
    [[nodiscard]] auto climb_progress() const noexcept -> f32 {
        return climb_progress_;
    }
    [[nodiscard]] auto dash_cooldown() const noexcept -> f32 {
        return dash_cooldown_;
    }
    [[nodiscard]] auto consume_action_flags() noexcept -> u32;

  private:
    void move_horizontal(f32 delta_seconds, f32 arena_radius, std::span<const CircleObstacle> obstacles) noexcept;

    PlayerConfig config_;
    Vec3 position_{0.0F, 0.0F, 0.0F};
    Vec3 velocity_{};
    f32 facing_yaw_{0.0F};
    f32 walk_phase_{0.0F};
    f32 lean_{0.0F};
    f32 jump_buffer_{0.0F};
    f32 coyote_timer_{0.0F};
    f32 landing_impact_{0.0F};
    bool grounded_{true};
    bool climbing_{false};
    bool dashing_{false};
    f32 climb_height_{0.0F};
    f32 climb_progress_{0.0F};
    Vec2 climb_center_{};
    Vec2 climb_normal_{};
    f32 climb_radius_{0.0F};
    f32 dash_timer_{0.0F};
    f32 dash_cooldown_{0.0F};
    Vec2 dash_direction_{};
    u32 action_flags_{0U};
};

}  // namespace dk
