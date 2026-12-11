#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>

#include "domkrat3d/assets/palette.hpp"
#include "hud.hpp"

namespace shard_run {

namespace {

auto ui_scale(dk::f32 virtual_height) noexcept -> dk::f32 {
    if (virtual_height < 300.0F) {
        return 1.1F;
    }
    return dk::clamp(virtual_height / 480.0F, 1.0F, 4.0F);
}

auto panel(const dk::Rect& rect, dk::UiBatch& ui, dk::Rgba accent) -> void {
    ui.add_rect(rect, dk::Rgba{0.055F, 0.04F, 0.08F, 0.62F});
    ui.add_rect({rect.x, rect.y, rect.width, 1.5F}, accent.with_alpha(0.55F));
    ui.add_rect({rect.x, rect.bottom() - 1.5F, rect.width, 1.5F}, dk::palette::kFog.with_alpha(0.35F));
}

auto instruction_line(bool compact) -> const char* {
    if (compact) {
        return "WASD MOVE  SPACE JUMP  C CLIMB  F DASH  ESC PAUSE";
    }
    return "WASD MOVE  SPACE JUMP  C CLIMB  F DASH  SHIFT SPRINT  F1 STATS  ESC PAUSE";
}

auto wrap_angle(dk::f32 angle) noexcept -> dk::f32 {
    return std::remainder(angle, dk::kTau);
}

auto nearest_shard(const ShardRunLogic& logic) -> const Shard* {
    const dk::Vec3 player = logic.player().position();
    const Shard* nearest = nullptr;
    dk::f32 best = 1.0e30F;
    for (const Shard& shard : logic.shards()) {
        if (shard.collected) {
            continue;
        }
        const dk::f32 dx = shard.position.x - player.x;
        const dk::f32 dz = shard.position.z - player.z;
        const dk::f32 distance = (dx * dx) + (dz * dz);
        if (distance < best) {
            best = distance;
            nearest = &shard;
        }
    }
    return nearest;
}

auto draw_compass(dk::UiBatch& ui,
                  const ShardRunLogic& logic,
                  const HudInfo& info,
                  dk::f32 virtual_width,
                  dk::f32 virtual_height,
                  dk::f32 scale) -> void {
    const dk::f32 bar_width = std::min(virtual_width - (220.0F * scale), 300.0F * scale);
    const dk::f32 bar_height = 16.0F * scale;
    const dk::Rect bar{(virtual_width - bar_width) * 0.5F, 84.0F * scale, bar_width, bar_height};
    ui.add_rect(bar, dk::palette::kInk.with_alpha(0.55F));
    ui.add_rect({bar.x, bar.y, bar.width, 1.0F * scale}, info.accent.with_alpha(0.55F));
    ui.add_rect({bar.x, bar.bottom() - 1.0F * scale, bar.width, 1.0F * scale},
                dk::palette::kFog.with_alpha(0.35F));

    const dk::f32 center = bar.x + (bar.width * 0.5F);
    ui.add_rect({center - (1.0F * scale), bar.bottom() - (6.0F * scale), 2.0F * scale, 4.0F * scale},
                dk::palette::kPaper.with_alpha(0.6F));

    const dk::f32 camera_angle = logic.rig().yaw() + dk::kPi;
    const dk::f32 half = (bar.width * 0.5F) - (8.0F * scale);
    for (dk::u32 index = 0; index < 8U; ++index) {
        const dk::f32 world_angle = (static_cast<dk::f32>(index) / 8.0F) * dk::kTau;
        const dk::f32 relative = wrap_angle(world_angle - camera_angle);
        if (std::abs(relative) > dk::kHalfPi) {
            continue;
        }
        const dk::f32 x = center + (relative / dk::kHalfPi) * half;
        const bool cardinal = (index % 2U) == 0U;
        ui.add_rect({x - (0.5F * scale), bar.bottom() - (5.0F * scale), 1.0F * scale,
                     (cardinal ? 4.0F : 2.0F) * scale},
                    dk::palette::kPaper.with_alpha(cardinal ? 0.75F : 0.4F));
        if (cardinal) {
            static constexpr const char* kCompassLabels[4]{"N", "E", "S", "W"};
            ui.add_text_centered({x, bar.y + (4.0F * scale)}, kCompassLabels[index / 2U], 0.8F * scale,
                                 dk::palette::kPaper.with_alpha(0.62F));
        }
    }

    const Shard* shard = nearest_shard(logic);
    if (shard != nullptr) {
        const dk::Vec3 player = logic.player().position();
        const dk::f32 dx = shard->position.x - player.x;
        const dk::f32 dz = shard->position.z - player.z;
        const dk::f32 world_angle = std::atan2(dx, dz);
        const dk::f32 relative = wrap_angle(world_angle - camera_angle);
        const dk::f32 x = center + (dk::clamp(relative / dk::kHalfPi, -1.0F, 1.0F) * half);
        const dk::f32 marker_size = 5.0F * scale;
        ui.add_rect({x - (marker_size * 0.5F), bar.y + (2.0F * scale), marker_size, bar.height - (4.0F * scale)},
                    info.accent.with_alpha(0.95F));
        std::ostringstream objective;
        objective << "NEAREST SHARD " << static_cast<dk::i32>(std::sqrt((dx * dx) + (dz * dz)) + 0.5F) << " M";
        ui.add_text_centered({center, bar.bottom() + (8.0F * scale)},
                             objective.str(),
                             0.9F * scale,
                             info.accent.with_alpha(0.9F));
    }
}

}  // namespace

auto hud_score_text(const ShardRunLogic& logic) -> std::string {
    return "SHARDS " + std::to_string(logic.collected()) + "/" + std::to_string(logic.total());
}

auto hud_timer_text(const ShardRunLogic& logic) -> std::string {
    return "TIME " + dk::format_time(logic.time_left());
}

auto hud_phase_title(GamePhase phase) -> const char* {
    switch (phase) {
        case GamePhase::Title:
            return "SHARD RUN";
        case GamePhase::Playing:
            return "SHARD RUN";
        case GamePhase::Won:
            return "ALL SHARDS FOUND";
        case GamePhase::Lost:
            return "TIME UP";
    }
    return "SHARD RUN";
}

auto build_hud(dk::UiBatch& ui,
               const ShardRunLogic& logic,
               dk::f32 virtual_width,
               dk::f32 virtual_height,
               const HudInfo& info) -> void {
    const dk::f32 scale = ui_scale(virtual_height);
    const bool compact = virtual_height < 300.0F;
    const dk::Rgba paper = dk::palette::kPaper;
    const dk::Rgba shadow = dk::palette::kInk.with_alpha(0.75F);
    const dk::Vec2 center{virtual_width * 0.5F, virtual_height * 0.5F};

    if (logic.phase() == GamePhase::Title) {
        const dk::f32 panel_width = std::min(virtual_width - (32.0F * scale), 500.0F * scale);
        const dk::f32 panel_height = std::min(virtual_height * 0.62F, 250.0F * scale);
        const dk::Rect box{(virtual_width - panel_width) * 0.5F,
                           (virtual_height - panel_height) * 0.5F - (8.0F * scale),
                           panel_width,
                           panel_height};
        panel(box, ui, info.accent);
        const dk::Vec2 title_size = dk::UiBatch::measure_text("SHARD RUN", 5.0F * scale);
        ui.add_text_shadow({center.x - (title_size.x * 0.5F), box.y + (22.0F * scale)},
                           "SHARD RUN",
                           5.0F * scale,
                           paper,
                           shadow);
        ui.add_text_centered({center.x, box.y + (88.0F * scale)},
                             "A LOW-POLY FLIGHT",
                             2.0F * scale,
                             info.accent.with_alpha(0.95F));
        if (std::fmod(logic.title_time(), 1.1F) < 0.75F) {
            ui.add_text_centered({center.x, box.y + (122.0F * scale)}, "PRESS ENTER", 2.0F * scale, paper);
        }
        ui.add_text_centered({center.x, box.y + (158.0F * scale)},
                             instruction_line(compact),
                             compact ? 1.1F : 0.9F * scale,
                             paper.with_alpha(0.75F));
        ui.add_text_centered({center.x, box.y + (176.0F * scale)},
                             "CLICK TO CAPTURE MOUSE  R RESTART  ESC MENU",
                             compact ? 1.1F : 0.9F * scale,
                             paper.with_alpha(0.55F));
        ui.add_text_centered({center.x, virtual_height - (18.0F * scale)},
                             "DOMKRAT3D 0.2  //  VULKAN",
                             compact ? 1.1F : 0.9F * scale,
                             paper.with_alpha(0.38F));
        return;
    }

    ui.add_text_shadow({14.0F * scale, 12.0F * scale}, hud_score_text(logic), 2.0F * scale, paper, shadow);
    const dk::Rgba timer_color = logic.time_left() <= 15.0F ? dk::palette::kDanger : paper;
    ui.add_text_shadow({14.0F * scale, 34.0F * scale},
                       "TIME " + dk::format_time(logic.time_left()),
                       2.0F * scale,
                       timer_color,
                       shadow);

    const dk::f32 pip_y = 62.0F * scale;
    const dk::f32 pip_step = 12.0F * scale;
    for (dk::u32 index = 0; index < logic.total(); ++index) {
        const bool filled = index < logic.collected();
        const dk::f32 pip_x = 13.0F * scale + (static_cast<dk::f32>(index) * pip_step);
        const dk::Rect frame{pip_x, pip_y - (1.0F * scale), 10.0F * scale, 10.0F * scale};
        const dk::Rect pip{frame.x + (1.0F * scale), frame.y + (1.0F * scale), 8.0F * scale, 8.0F * scale};
        ui.add_rect(frame, dk::palette::kInk.with_alpha(0.55F));
        ui.add_rect(pip, filled ? info.accent : dk::palette::kPaper.with_alpha(0.28F));
    }

    ui.add_text_right({virtual_width - (14.0F * scale), 12.0F * scale},
                      info.level_name,
                      1.3F * scale,
                      paper.with_alpha(0.85F));
    if (logic.best_elapsed() > 0.0F) {
        ui.add_text_right({virtual_width - (14.0F * scale), 28.0F * scale},
                          "BEST " + dk::format_time(logic.best_elapsed()),
                          1.0F * scale,
                          paper.with_alpha(0.65F));
    }

    if (virtual_height >= 300.0F) {
        draw_compass(ui, logic, info, virtual_width, virtual_height, scale);
    }

    if (info.show_fps) {
        std::ostringstream fps_line;
        fps_line << "FPS " << static_cast<dk::i32>(info.fps + 0.5F);
        ui.add_text_right({virtual_width - (14.0F * scale), 46.0F * scale},
                          fps_line.str(),
                          1.0F * scale,
                          paper.with_alpha(0.65F));
    }

    if (info.show_debug) {
        std::ostringstream debug;
        debug << "DRAWS " << info.stats.draw_calls << "  TRIS " << info.stats.triangles << "  VISIBLE "
              << info.stats.visible << "  CULLED " << info.stats.culled;
        ui.add_text({14.0F * scale, virtual_height - (48.0F * scale)},
                    debug.str(),
                    compact ? 1.1F : 0.85F * scale,
                    paper.with_alpha(0.55F));
        std::ostringstream frame_line;
        frame_line << "CULL " << info.stats.cpu_milliseconds << " MS  RES " << virtual_width << "X"
                   << virtual_height;
        ui.add_text({14.0F * scale, virtual_height - (38.0F * scale)},
                    frame_line.str(),
                    compact ? 1.1F : 0.85F * scale,
                    paper.with_alpha(0.55F));
        std::ostringstream pose_line;
        pose_line << "P " << static_cast<dk::i32>(info.player_position.x) << " "
                  << static_cast<dk::i32>(info.player_position.y) << " "
                  << static_cast<dk::i32>(info.player_position.z) << "  C "
                  << static_cast<dk::i32>(info.camera_position.x) << " "
                  << static_cast<dk::i32>(info.camera_position.y) << " "
                  << static_cast<dk::i32>(info.camera_position.z) << "  DASH "
                  << static_cast<dk::i32>(info.dash_cooldown * 100.0F) << "%  CLIMB "
                  << (info.climbing ? "ON" : "OFF");
        ui.add_text({14.0F * scale, virtual_height - (70.0F * scale)},
                    pose_line.str(),
                    compact ? 1.1F : 0.8F * scale,
                    paper.with_alpha(0.55F));
    }

    ui.add_rect({0.0F, virtual_height - (26.0F * scale), virtual_width, 26.0F * scale},
                dk::palette::kInk.with_alpha(0.28F));
    const dk::f32 hint_scale = compact ? 1.1F : 0.85F * scale;
    const dk::f32 instruction_width = dk::UiBatch::measure_text(instruction_line(compact), hint_scale).x;
    ui.add_text_shadow({virtual_width - (14.0F * scale) - instruction_width, virtual_height - (18.0F * scale)},
                       instruction_line(compact),
                       hint_scale,
                       paper.with_alpha(0.82F),
                       shadow);

    if (!info.captured) {
        ui.add_rect({center.x - (120.0F * scale), virtual_height - (52.0F * scale), 240.0F * scale, 20.0F * scale},
                    dk::palette::kInk.with_alpha(0.65F));
        ui.add_text_centered({center.x, virtual_height - (42.0F * scale)},
                             "CLICK TO CAPTURE MOUSE",
                             compact ? 1.1F : 1.0F * scale,
                             info.accent);
    }

    if (logic.phase() == GamePhase::Won || logic.phase() == GamePhase::Lost) {
        const dk::f32 panel_width = std::min(virtual_width - (32.0F * scale), 440.0F * scale);
        const dk::f32 panel_height = 132.0F * scale;
        const dk::Rect box{(virtual_width - panel_width) * 0.5F,
                           (virtual_height - panel_height) * 0.5F,
                           panel_width,
                           panel_height};
        panel(box, ui, info.accent);
        const dk::Rgba title_color = logic.phase() == GamePhase::Won ? info.accent : dk::palette::kDanger;
        ui.add_text_centered({center.x, box.y + (24.0F * scale)}, hud_phase_title(logic.phase()), 3.0F * scale,
                             title_color);
        const std::string time_line = logic.phase() == GamePhase::Won
                                          ? "TIME " + dk::format_time(logic.elapsed())
                                          : "COLLECTED " + std::to_string(logic.collected()) + "/" +
                                                std::to_string(logic.total());
        ui.add_text_centered({center.x, box.y + (62.0F * scale)}, time_line, 2.0F * scale, paper);
        if (logic.phase() == GamePhase::Won && logic.best_elapsed() > 0.0F) {
            ui.add_text_centered({center.x, box.y + (82.0F * scale)},
                                 "BEST " + dk::format_time(logic.best_elapsed()),
                                 1.0F * scale,
                                 paper.with_alpha(0.7F));
        }
        ui.add_text_centered({center.x, box.y + (108.0F * scale)},
                             "PRESS R OR ENTER TO RUN AGAIN",
                             1.0F * scale,
                             paper.with_alpha(0.85F));
    }
}

}  // namespace shard_run
