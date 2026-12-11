#pragma once

#include <string>
#include <vector>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/game/player.hpp"

namespace shard_run {

inline constexpr dk::f32 kShardCollectRadius = 1.9F;
inline constexpr dk::f32 kShardCollectHeight = 2.6F;
inline constexpr dk::f32 kPlayerCollisionRadius = 0.38F;

enum class PropKind : dk::u8 { Pillar = 0, Rock, Tree, Arch, Crystal, DistantIsland };

struct WorldStyle {
    dk::f32 island_radius{14.0F};
    dk::f32 arena_radius{12.0F};
    dk::f32 shard_radius_base{4.6F};
    dk::f32 shard_radius_step{1.7F};
    dk::f32 shard_radius_jitter{0.35F};
    dk::f32 rock_radius_min{3.2F};
    dk::f32 rock_radius_max{11.5F};
    dk::u32 rock_count{10U};
    dk::u32 tree_count{5U};
    dk::u32 pillar_count{6U};
};

struct PropPlacement {
    PropKind kind{PropKind::Rock};
    dk::Vec3 position{};
    dk::f32 scale{1.0F};
    dk::f32 yaw{0.0F};
    dk::Rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
};

struct WorldLayout {
    dk::f32 island_radius{14.0F};
    dk::f32 arena_radius{12.0F};
    dk::Vec3 player_start{0.0F, 0.0F, 5.5F};
    std::vector<dk::CircleObstacle> obstacles;
    std::vector<PropPlacement> props;
    std::vector<dk::Vec3> shard_positions;

    [[nodiscard]] auto valid() const -> bool;
    [[nodiscard]] static auto generate(dk::u64 seed, dk::u32 shard_count, WorldStyle style = {}) -> WorldLayout;
};

[[nodiscard]] auto to_string(PropKind kind) noexcept -> const char*;
[[nodiscard]] auto inside_circle(dk::Vec2 point, dk::f32 radius) noexcept -> bool;

}  // namespace shard_run
