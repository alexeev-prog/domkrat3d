#pragma once

#include <vector>

#include "domkrat3d/core/types.hpp"
#include "domkrat3d/game/particles.hpp"
#include "domkrat3d/game/player.hpp"
#include "domkrat3d/scene/camera.hpp"
#include "domkrat3d/scene/camera_rig.hpp"
#include "world_layout.hpp"

namespace shard_run {

enum class GamePhase : dk::u8 { Title = 0, Playing, Won, Lost };

enum class GameEvent : dk::u32 {
    None = 0,
    Jump = 1U << 0U,
    Land = 1U << 1U,
    Collect = 1U << 2U,
    Win = 1U << 3U,
    Lose = 1U << 4U,
    Climb = 1U << 5U,
    Dash = 1U << 6U,
    Restart = 1U << 7U
};

[[nodiscard]] auto to_string(GamePhase phase) noexcept -> const char*;

struct GameConfig {
    dk::f32 duration{90.0F};
    dk::u32 shard_count{8U};
    WorldStyle style{};
};

struct Shard {
    dk::Vec3 position{};
    dk::f32 phase{0.0F};
    bool collected{false};
};

struct GameInput {
    dk::PlayerInput player{};
    dk::Vec2 look{};
    bool restart{false};
    bool confirm{false};
};

class ShardRunLogic {
  public:
    explicit ShardRunLogic(dk::u64 seed = 0x5EED5EEDULL, GameConfig config = {});

    void reset_to_title();
    void start();
    void update(dk::f32 delta_seconds, const GameInput& input);
    void teleport_player(dk::Vec3 position);

    [[nodiscard]] auto phase() const noexcept -> GamePhase {
        return phase_;
    }
    [[nodiscard]] auto layout() const noexcept -> const WorldLayout& {
        return layout_;
    }
    [[nodiscard]] auto player() const noexcept -> const dk::Player& {
        return player_;
    }
    [[nodiscard]] auto rig() noexcept -> dk::CameraRig& {
        return rig_;
    }
    [[nodiscard]] auto rig() const noexcept -> const dk::CameraRig& {
        return rig_;
    }
    [[nodiscard]] auto shards() const noexcept -> const std::vector<Shard>& {
        return shards_;
    }
    [[nodiscard]] auto particles() const noexcept -> const dk::ParticleSystem& {
        return particles_;
    }
    [[nodiscard]] auto collected() const noexcept -> dk::u32 {
        return collected_;
    }
    [[nodiscard]] auto total() const noexcept -> dk::u32 {
        return static_cast<dk::u32>(shards_.size());
    }
    [[nodiscard]] auto elapsed() const noexcept -> dk::f32 {
        return elapsed_;
    }
    [[nodiscard]] auto time_left() const noexcept -> dk::f32 {
        return time_left_;
    }
    [[nodiscard]] auto duration() const noexcept -> dk::f32 {
        return config_.duration;
    }
    [[nodiscard]] auto flash() const noexcept -> dk::f32 {
        return flash_;
    }
    [[nodiscard]] auto fade() const noexcept -> dk::f32 {
        return fade_;
    }
    [[nodiscard]] auto title_time() const noexcept -> dk::f32 {
        return title_time_;
    }
    [[nodiscard]] auto best_elapsed() const noexcept -> dk::f32 {
        return best_elapsed_;
    }
    [[nodiscard]] auto seed() const noexcept -> dk::u64 {
        return seed_;
    }
    [[nodiscard]] auto title_camera() const -> dk::Camera;
    [[nodiscard]] auto consume_events() noexcept -> dk::u32;

  private:
    void reset_run_state();
    void collect_shards();
    void finish(GamePhase phase);

    dk::u64 seed_{0};
    GameConfig config_{};
    WorldLayout layout_{};
    std::vector<Shard> shards_;
    dk::Player player_;
    dk::CameraRig rig_;
    dk::ParticleSystem particles_;
    GamePhase phase_{GamePhase::Title};
    dk::f32 elapsed_{0.0F};
    dk::f32 time_left_{0.0F};
    dk::f32 flash_{0.0F};
    dk::f32 fade_{1.0F};
    dk::f32 title_time_{0.0F};
    dk::f32 best_elapsed_{0.0F};
    dk::u32 collected_{0};
    dk::u32 events_{0};
};

}  // namespace shard_run
