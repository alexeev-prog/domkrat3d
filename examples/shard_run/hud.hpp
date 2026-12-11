#pragma once

#include <string>

#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/render/frame.hpp"
#include "domkrat3d/render/ui.hpp"
#include "game_logic.hpp"

namespace shard_run {

struct HudInfo {
    const char* level_name{"SHARD RUN"};
    dk::Rgba accent{dk::palette::kShard};
    dk::FrameStats stats{};
    dk::f32 fps{0.0F};
    bool show_fps{false};
    bool show_debug{false};
    bool captured{true};
    dk::Vec3 player_position{};
    dk::Vec3 camera_position{};
    bool climbing{false};
    dk::f32 dash_cooldown{0.0F};
    bool show_end_panel{true};
};

[[nodiscard]] auto hud_score_text(const ShardRunLogic& logic) -> std::string;
[[nodiscard]] auto hud_timer_text(const ShardRunLogic& logic) -> std::string;
[[nodiscard]] auto hud_phase_title(GamePhase phase) -> const char*;
auto build_hud(dk::UiBatch& ui,
               const ShardRunLogic& logic,
               dk::f32 virtual_width,
               dk::f32 virtual_height,
               const HudInfo& info = {}) -> void;

}  // namespace shard_run
