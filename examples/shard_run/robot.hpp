#pragma once

#include <array>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/game/player.hpp"

namespace shard_run {

struct RobotPart {
    dk::Transform transform{};
    dk::Rgba color{1.0F, 1.0F, 1.0F, 1.0F};
    bool glow{false};
};

struct RobotPose {
    std::array<RobotPart, 9> parts{};
};

[[nodiscard]] auto build_robot_pose(const dk::Player& player, dk::f32 time) -> RobotPose;

}  // namespace shard_run
