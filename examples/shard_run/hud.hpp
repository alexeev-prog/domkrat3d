#pragma once

#include <string>

#include "domkrat3d/render/ui.hpp"
#include "game_logic.hpp"

namespace shard_run {

[[nodiscard]] auto hud_score_text(const ShardRunLogic& logic) -> std::string;
[[nodiscard]] auto hud_timer_text(const ShardRunLogic& logic) -> std::string;
[[nodiscard]] auto hud_phase_title(GamePhase phase) -> const char*;
auto build_hud(dk::UiBatch& ui,
               const ShardRunLogic& logic,
               dk::f32 virtual_width,
               dk::f32 virtual_height) -> void;

}  // namespace shard_run
