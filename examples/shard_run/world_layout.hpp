#pragma once

#include <string>
#include <vector>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/game/player.hpp"

namespace shard_run {

enum class PropKind : dk::u8 { Pillar = 0, Rock, Tree, Arch, Crystal, DistantIsland };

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
    [[nodiscard]] static auto generate(dk::u64 seed, dk::u32 shard_count) -> WorldLayout;
};

[[nodiscard]] auto to_string(PropKind kind) noexcept -> const char*;
[[nodiscard]] auto inside_circle(dk::Vec2 point, dk::f32 radius) noexcept -> bool;

}  // namespace shard_run
