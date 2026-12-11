#include <algorithm>
#include <cmath>
#include <string>

#include "domkrat3d/assets/palette.hpp"
#include "hud.hpp"

namespace shard_run {

namespace {

auto panel(const dk::Rect& rect, dk::UiBatch& ui) -> void {
    ui.add_rect(rect, dk::Rgba{0.055F, 0.04F, 0.08F, 0.62F});
    ui.add_rect({rect.x, rect.y, rect.width, 1.5F}, dk::palette::kShard.with_alpha(0.55F));
    ui.add_rect({rect.x, rect.bottom() - 1.5F, rect.width, 1.5F}, dk::palette::kFog.with_alpha(0.35F));
}

auto instruction_line() -> const char* {
    return "WASD MOVE  SPACE JUMP  SHIFT SPRINT  Q/E CAM";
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

auto build_hud(dk::UiBatch& ui, const ShardRunLogic& logic, dk::f32 virtual_width, dk::f32 virtual_height) -> void {
    const dk::Rgba paper = dk::palette::kPaper;
    const dk::Rgba shadow = dk::palette::kInk.with_alpha(0.75F);
    const dk::Vec2 center{virtual_width * 0.5F, virtual_height * 0.5F};

    if (logic.phase() == GamePhase::Title) {
        const dk::f32 panel_width = std::min(virtual_width - 32.0F, 500.0F);
        const dk::f32 panel_height = std::min(virtual_height * 0.62F, 250.0F);
        const dk::Rect box{(virtual_width - panel_width) * 0.5F,
                           (virtual_height - panel_height) * 0.5F - 8.0F,
                           panel_width,
                           panel_height};
        panel(box, ui);
        const dk::Vec2 title_size = dk::UiBatch::measure_text("SHARD RUN", 5.0F);
        ui.add_text_shadow({center.x - (title_size.x * 0.5F), box.y + 22.0F},
                           "SHARD RUN",
                           5.0F,
                           paper,
                           shadow);
        ui.add_text_centered({center.x, box.y + 88.0F},
                             "A LOW-POLY FLIGHT",
                             2.0F,
                             dk::palette::kShard.with_alpha(0.95F));
        if (std::fmod(logic.title_time(), 1.1F) < 0.75F) {
            ui.add_text_centered({center.x, box.y + 122.0F}, "PRESS ENTER", 2.0F, paper);
        }
        ui.add_text_centered({center.x, box.y + 158.0F}, instruction_line(), 1.0F, paper.with_alpha(0.75F));
        ui.add_text_centered({center.x, box.y + 174.0F},
                             "HOLD LMB TO LOOK  R RESTART  ESC QUIT",
                             1.0F,
                             paper.with_alpha(0.55F));
        ui.add_text_centered({center.x, virtual_height - 18.0F},
                             "DOMKRAT3D 0.1  //  VULKAN",
                             1.0F,
                             paper.with_alpha(0.38F));
        return;
    }

    ui.add_text_shadow({14.0F, 12.0F}, hud_score_text(logic), 2.0F, paper, shadow);
    const dk::Rgba timer_color = logic.time_left() <= 15.0F ? dk::palette::kDanger : paper;
    ui.add_text_shadow({14.0F, 34.0F}, "TIME " + dk::format_time(logic.time_left()), 2.0F, timer_color, shadow);

    const dk::f32 pip_y = 62.0F;
    for (dk::u32 index = 0; index < logic.total(); ++index) {
        const bool filled = index < logic.collected();
        const dk::Rect frame{13.0F + (static_cast<dk::f32>(index) * 12.0F), pip_y - 1.0F, 10.0F, 10.0F};
        const dk::Rect pip{frame.x + 1.0F, frame.y + 1.0F, 8.0F, 8.0F};
        ui.add_rect(frame, dk::palette::kInk.with_alpha(0.55F));
        ui.add_rect(pip, filled ? dk::palette::kShard : dk::palette::kPaper.with_alpha(0.28F));
    }

    if (logic.best_elapsed() > 0.0F) {
        ui.add_text_right({virtual_width - 14.0F, 12.0F},
                          "BEST " + dk::format_time(logic.best_elapsed()),
                          1.0F,
                          paper.with_alpha(0.65F));
    }
    ui.add_rect({0.0F, virtual_height - 26.0F, virtual_width, 26.0F},
                dk::palette::kInk.with_alpha(0.28F));
    ui.add_text_shadow({virtual_width - 14.0F - dk::UiBatch::measure_text(instruction_line(), 1.0F).x,
                        virtual_height - 18.0F},
                       instruction_line(),
                       1.0F,
                       paper.with_alpha(0.82F),
                       shadow);

    if (logic.phase() == GamePhase::Won || logic.phase() == GamePhase::Lost) {
        const dk::f32 panel_width = std::min(virtual_width - 32.0F, 440.0F);
        const dk::f32 panel_height = 132.0F;
        const dk::Rect box{(virtual_width - panel_width) * 0.5F,
                           (virtual_height - panel_height) * 0.5F,
                           panel_width,
                           panel_height};
        panel(box, ui);
        const dk::Rgba title_color = logic.phase() == GamePhase::Won ? dk::palette::kShard : dk::palette::kDanger;
        ui.add_text_centered({center.x, box.y + 24.0F}, hud_phase_title(logic.phase()), 3.0F, title_color);
        const std::string time_line = logic.phase() == GamePhase::Won
                                          ? "TIME " + dk::format_time(logic.elapsed())
                                          : "COLLECTED " + std::to_string(logic.collected()) + "/" +
                                                std::to_string(logic.total());
        ui.add_text_centered({center.x, box.y + 62.0F}, time_line, 2.0F, paper);
        if (logic.phase() == GamePhase::Won && logic.best_elapsed() > 0.0F) {
            ui.add_text_centered({center.x, box.y + 82.0F},
                                 "BEST " + dk::format_time(logic.best_elapsed()),
                                 1.0F,
                                 paper.with_alpha(0.7F));
        }
        ui.add_text_centered({center.x, box.y + 108.0F},
                             "PRESS R OR ENTER TO RUN AGAIN",
                             1.0F,
                             paper.with_alpha(0.85F));
    }
}

}  // namespace shard_run
