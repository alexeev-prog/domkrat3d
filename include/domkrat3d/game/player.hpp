#pragma once

#include <span>

#include "domkrat3d/core/math.hpp"
#include "domkrat3d/game/input.hpp"

namespace dk {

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
};

struct PlayerInput {
    Vec2 move{};
    bool jump{false};
    bool sprint{false};
};

struct CircleObstacle {
    Vec2 center{};
    f32 radius{0.5F};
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
};

}  // namespace dk
