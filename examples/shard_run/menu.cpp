#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>

#include "domkrat3d/assets/palette.hpp"
#include "menu.hpp"

namespace shard_run {

using dk::f32;
using dk::i32;
using dk::u32;

namespace {

constexpr std::array<f32, 7> kRenderScales{0.5F, 0.67F, 0.75F, 1.0F, 1.25F, 1.5F, 2.0F};
constexpr std::array<f32, 5> kFxaaLevels{0.0F, 0.35F, 0.5F, 0.75F, 1.0F};
constexpr std::array<const char*, 8> kPresetNames{
    "PS2 CLASSIC", "PS2 WIDE", "PS2 HD", "CLEAN LOWPOLY", "MODERN FHD", "MODERN QHD", "MODERN UHD", "CINEMATIC"};

auto ui_scale(f32 virtual_height) noexcept -> f32 {
    return dk::clamp(virtual_height / 360.0F, 1.0F, 2.4F);
}

auto panel_rect(Screen screen, f32 vw, f32 vh) noexcept -> dk::Rect {
    const f32 s = ui_scale(vh);
    const bool settings = screen == Screen::Settings;
    const f32 width = std::min(vw - (32.0F * s), (settings ? 760.0F : 560.0F) * s);
    f32 height = 300.0F * s;
    if (settings) {
        height = 430.0F * s;
    } else if (screen == Screen::Paused) {
        height = 270.0F * s;
    } else if (screen == Screen::Lost) {
        height = 280.0F * s;
    } else if (screen == Screen::LevelSelect) {
        height = 340.0F * s;
    }
    height = std::min(height, vh - (32.0F * s));
    return {(vw - width) * 0.5F, (vh - height) * 0.5F, width, height};
}

auto button_count(Screen screen) noexcept -> dk::usize {
    switch (screen) {
        case Screen::Title:
            return 4U;
        case Screen::LevelSelect:
            return 4U;
        case Screen::Paused:
            return 4U;
        case Screen::Won:
            return 4U;
        case Screen::Lost:
            return 3U;
        case Screen::Settings:
            return kSettingCount + 1U;
        case Screen::Playing:
            return 0U;
    }
    return 0U;
}

auto button_list(Screen screen, f32 vw, f32 vh) -> MenuList {
    MenuList list;
    const dk::Rect panel = panel_rect(screen, vw, vh);
    const f32 s = ui_scale(vh);
    const dk::usize count = button_count(screen);
    if (count == 0U) {
        return list;
    }
    const f32 button_width = std::min(panel.width - (80.0F * s), 320.0F * s);
    const f32 button_height = 26.0F * s;
    const f32 gap = 9.0F * s;
    f32 top = panel.y + (screen == Screen::Won ? 118.0F : (screen == Screen::LevelSelect ? 74.0F : 92.0F)) * s;
    if (screen == Screen::Paused) {
        top = panel.y + 82.0F * s;
    } else if (screen == Screen::Lost) {
        top = panel.y + 92.0F * s;
    }
    for (dk::usize index = 0; index < count; ++index) {
        list.add({panel.x + (panel.width - button_width) * 0.5F,
                  top + (static_cast<f32>(index) * (button_height + gap)),
                  button_width,
                  button_height});
    }
    return list;
}

auto settings_list(f32 vw, f32 vh) -> MenuList {
    MenuList list;
    const dk::Rect panel = panel_rect(Screen::Settings, vw, vh);
    const f32 s = ui_scale(vh);
    const f32 inset = 24.0F * s;
    const f32 column_gap = 18.0F * s;
    const f32 column_width = (panel.width - (inset * 2.0F) - column_gap) * 0.5F;
    const f32 row_height = 20.0F * s;
    const f32 top = panel.y + 58.0F * s;
    for (dk::usize index = 0; index < kSettingCount; ++index) {
        const bool right = index >= 9U;
        const dk::usize row = right ? index - 9U : index;
        const f32 x = right ? panel.x + inset + column_width + column_gap : panel.x + inset;
        list.add({x, top + (static_cast<f32>(row) * row_height), column_width, row_height - (2.0F * s)});
    }
    const f32 back_height = 26.0F * s;
    list.add({panel.x + inset,
              panel.bottom() - back_height - (14.0F * s),
              panel.width - (inset * 2.0F),
              back_height});
    return list;
}

auto format_number(f32 value, int precision) -> std::string {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

auto toggle_text(bool enabled) -> const char* {
    return enabled ? "ON" : "OFF";
}

auto nearest_index(const std::array<f32, 7>& values, f32 value) -> dk::usize {
    dk::usize best = 0;
    f32 distance = std::abs(values[0] - value);
    for (dk::usize index = 1; index < values.size(); ++index) {
        const f32 candidate = std::abs(values[index] - value);
        if (candidate < distance) {
            distance = candidate;
            best = index;
        }
    }
    return best;
}

auto nearest_index(const std::array<f32, 5>& values, f32 value) -> dk::usize {
    dk::usize best = 0;
    f32 distance = std::abs(values[0] - value);
    for (dk::usize index = 1; index < values.size(); ++index) {
        const f32 candidate = std::abs(values[index] - value);
        if (candidate < distance) {
            distance = candidate;
            best = index;
        }
    }
    return best;
}

auto draw_button(dk::UiBatch& ui,
                 const dk::Rect& rect,
                 const char* label,
                 bool selected,
                 dk::Rgba accent,
                 f32 scale) -> void {
    if (selected) {
        ui.add_rect(rect, accent.with_alpha(0.20F));
        ui.add_rect({rect.x, rect.y, 3.0F * scale, rect.height}, accent.with_alpha(0.9F));
    } else {
        ui.add_rect(rect, dk::palette::kInk.with_alpha(0.35F));
    }
    ui.add_text_centered({rect.x + (rect.width * 0.5F), rect.y + (rect.height * 0.5F)},
                         label,
                         1.7F * scale,
                         selected ? dk::palette::kPaper : dk::palette::kPaper.with_alpha(0.72F));
}

}  // namespace

void MenuList::add(const dk::Rect& rect) noexcept {
    if (count < items.size()) {
        items[count] = rect;
        ++count;
    }
}

auto menu_item_count(Screen screen) noexcept -> dk::usize {
    return button_count(screen);
}

auto menu_layout(Screen screen, dk::f32 virtual_width, dk::f32 virtual_height) -> MenuList {
    if (screen == Screen::Settings) {
        return settings_list(virtual_width, virtual_height);
    }
    return button_list(screen, virtual_width, virtual_height);
}

auto menu_item_label(Screen screen, dk::usize index, dk::u32 selected_level) noexcept -> const char* {
    static constexpr std::array<const char*, 4> kTitle{"START RUN", "LEVELS", "SETTINGS", "QUIT"};
    static constexpr std::array<const char*, 4> kPause{"RESUME", "SETTINGS", "RESTART", "QUIT TO TITLE"};
    static constexpr std::array<const char*, 4> kWon{"NEXT LEVEL", "RETRY", "LEVELS", "TITLE"};
    static constexpr std::array<const char*, 3> kLost{"RETRY", "LEVELS", "TITLE"};
    static_cast<void>(selected_level);
    switch (screen) {
        case Screen::Title:
            return index < kTitle.size() ? kTitle[index] : "";
        case Screen::LevelSelect:
            return index < kLevelCount ? level_at(static_cast<dk::u32>(index)).name : "BACK";
        case Screen::Paused:
            return index < kPause.size() ? kPause[index] : "";
        case Screen::Won:
            return index < kWon.size() ? kWon[index] : "";
        case Screen::Lost:
            return index < kLost.size() ? kLost[index] : "";
        case Screen::Settings:
            return index < kSettingCount ? setting_label(static_cast<SettingId>(index)) : "BACK";
        case Screen::Playing:
            return "";
    }
    return "";
}

auto menu_hit_test(const MenuList& menu, dk::Vec2 point) -> std::optional<dk::usize> {
    for (dk::usize index = 0; index < menu.count; ++index) {
        const dk::Rect& rect = menu.items[index];
        if (point.x >= rect.x && point.x <= rect.right() && point.y >= rect.y && point.y <= rect.bottom()) {
            return index;
        }
    }
    return std::nullopt;
}

auto setting_label(SettingId setting) noexcept -> const char* {
    static constexpr std::array<const char*, kSettingCount> kLabels{
        "STYLE PRESET", "RENDER SCALE", "FXAA",       "SHARPEN",     "BLOOM",        "VIGNETTE",
        "GRAIN",        "SCANLINES",    "CHROMATIC",  "LETTERBOX",   "TONE MAP",     "CAMERA DISTANCE",
        "CAMERA FOV",   "MOUSE SENS",   "INVERT Y",   "CAMERA SHAKE", "SHOW FPS"};
    const auto index = static_cast<dk::usize>(setting);
    return index < kLabels.size() ? kLabels[index] : "";
}

auto settings_value_text(SettingId setting,
                         const dk::PostFxSettings& post,
                         const CameraSettings& camera,
                         bool show_fps) -> std::string {
    switch (setting) {
        case SettingId::StylePreset: {
            const auto index = static_cast<dk::usize>(post.style);
            return index < kPresetNames.size() ? kPresetNames[index] : "PS2 WIDE";
        }
        case SettingId::RenderScale:
            return format_number(post.render_scale, 2) + "X";
        case SettingId::Fxaa:
            return post.fxaa <= 0.0F ? "OFF" : format_number(post.fxaa, 2);
        case SettingId::Sharpening:
            return format_number(post.sharpening, 2);
        case SettingId::Bloom:
            return format_number(post.bloom, 2);
        case SettingId::Vignette:
            return format_number(post.vignette, 2);
        case SettingId::Grain:
            return format_number(post.grain, 2);
        case SettingId::Scanlines:
            return format_number(post.scanlines, 2);
        case SettingId::Chromatic:
            return format_number(post.chromatic_aberration, 2);
        case SettingId::Letterbox:
            return format_number(post.letterbox, 2);
        case SettingId::ToneMap:
            return toggle_text(post.tone_map);
        case SettingId::CameraDistance:
            return format_number(camera.distance, 2);
        case SettingId::CameraFov:
            return format_number(camera.fov, 1) + " DEG";
        case SettingId::MouseSensitivity:
            return format_number(camera.sensitivity, 2) + "X";
        case SettingId::InvertY:
            return toggle_text(camera.invert_y);
        case SettingId::CameraShake:
            return toggle_text(camera.shake);
        case SettingId::ShowFps:
            return toggle_text(show_fps);
        case SettingId::Count:
            break;
    }
    return {};
}

void apply_setting_delta(SettingId setting,
                         dk::i32 delta,
                         dk::PostFxSettings& post,
                         CameraSettings& camera,
                         bool& show_fps) {
    if (delta == 0) {
        return;
    }
    const f32 direction = static_cast<f32>(delta);
    switch (setting) {
        case SettingId::StylePreset: {
            const dk::i32 count = static_cast<dk::i32>(dk::kStylePresetCount);
            const dk::i32 current = static_cast<dk::i32>(post.style);
            const dk::i32 next = (current + delta + count) % count;
            post = dk::PostFxSettings::preset(dk::preset_at(static_cast<dk::u32>(next)));
            break;
        }
        case SettingId::RenderScale: {
            const auto index = nearest_index(kRenderScales, post.render_scale);
            const dk::i32 next = std::clamp(static_cast<dk::i32>(index) + delta,
                                            0,
                                            static_cast<dk::i32>(kRenderScales.size() - 1U));
            post.render_scale = kRenderScales[static_cast<dk::usize>(next)];
            break;
        }
        case SettingId::Fxaa: {
            const auto index = nearest_index(kFxaaLevels, post.fxaa);
            const dk::i32 next = std::clamp(static_cast<dk::i32>(index) + delta,
                                            0,
                                            static_cast<dk::i32>(kFxaaLevels.size() - 1U));
            post.fxaa = kFxaaLevels[static_cast<dk::usize>(next)];
            break;
        }
        case SettingId::Sharpening:
            post.sharpening = dk::clamp(post.sharpening + (direction * 0.05F), 0.0F, 1.0F);
            break;
        case SettingId::Bloom:
            post.bloom = dk::clamp(post.bloom + (direction * 0.02F), 0.0F, 1.0F);
            break;
        case SettingId::Vignette:
            post.vignette = dk::clamp(post.vignette + (direction * 0.02F), 0.0F, 1.0F);
            break;
        case SettingId::Grain:
            post.grain = dk::clamp(post.grain + (direction * 0.01F), 0.0F, 0.3F);
            break;
        case SettingId::Scanlines:
            post.scanlines = dk::clamp(post.scanlines + (direction * 0.02F), 0.0F, 1.0F);
            break;
        case SettingId::Chromatic:
            post.chromatic_aberration = dk::clamp(post.chromatic_aberration + (direction * 0.1F), 0.0F, 2.0F);
            break;
        case SettingId::Letterbox:
            post.letterbox = dk::clamp(post.letterbox + (direction * 0.01F), 0.0F, 0.2F);
            break;
        case SettingId::ToneMap:
            post.tone_map = !post.tone_map;
            break;
        case SettingId::CameraDistance:
            camera.distance = dk::clamp(camera.distance - (direction * 0.25F), 3.0F, 10.0F);
            break;
        case SettingId::CameraFov:
            camera.fov = dk::clamp(camera.fov - direction, 45.0F, 85.0F);
            break;
        case SettingId::MouseSensitivity:
            camera.sensitivity = dk::clamp(camera.sensitivity + (direction * 0.1F), 0.3F, 3.0F);
            break;
        case SettingId::InvertY:
            camera.invert_y = !camera.invert_y;
            break;
        case SettingId::CameraShake:
            camera.shake = !camera.shake;
            break;
        case SettingId::ShowFps:
            show_fps = !show_fps;
            break;
        case SettingId::Count:
            break;
    }
    if (!post.validate()) {
        post = dk::PostFxSettings::preset(post.style);
    }
}

void draw_menu(dk::UiBatch& ui,
               Screen screen,
               dk::usize selected,
               dk::u32 selected_level,
               const std::array<dk::f32, kLevelCount>& best_times,
               const dk::PostFxSettings& post,
               const CameraSettings& camera,
               bool show_fps,
               dk::f32 fps,
               dk::f32 virtual_width,
               dk::f32 virtual_height) {
    const f32 s = ui_scale(virtual_height);
    const dk::Rect panel = panel_rect(screen, virtual_width, virtual_height);
    const dk::Rgba accent = level_at(selected_level).accent;
    const dk::Rgba paper = dk::palette::kPaper;
    const dk::Rgba ink = dk::palette::kInk;

    ui.add_rect({0.0F, 0.0F, virtual_width, virtual_height}, ink.with_alpha(0.32F));
    ui.add_rect(panel, ink.with_alpha(0.82F));
    ui.add_rect({panel.x, panel.y, panel.width, 2.0F * s}, accent.with_alpha(0.75F));
    ui.add_rect({panel.x, panel.bottom() - 2.0F * s, panel.width, 2.0F * s}, accent.with_alpha(0.35F));

    if (screen == Screen::Settings) {
        ui.add_text({panel.x + 24.0F * s, panel.y + 18.0F * s}, "SETTINGS", 3.0F * s, paper);
        const MenuList list = settings_list(virtual_width, virtual_height);
        for (dk::usize index = 0; index < kSettingCount; ++index) {
            const dk::Rect rect = list.items[index];
            const bool is_selected = index == selected;
            if (is_selected) {
                ui.add_rect(rect, accent.with_alpha(0.18F));
                ui.add_rect({rect.x, rect.y, 2.0F * s, rect.height}, accent.with_alpha(0.8F));
            }
            const auto setting = static_cast<SettingId>(index);
            ui.add_text({rect.x + 6.0F * s, rect.y + 4.0F * s},
                        setting_label(setting),
                        1.0F * s,
                        is_selected ? paper : paper.with_alpha(0.68F));
            ui.add_text_right({rect.right() - 6.0F * s, rect.y + 4.0F * s},
                              settings_value_text(setting, post, camera, show_fps),
                              1.0F * s,
                              is_selected ? accent : paper.with_alpha(0.9F));
        }
        const dk::Rect back = list.items[kSettingCount];
        draw_button(ui, back, "BACK", selected == kSettingCount, accent, s);
        ui.add_text_centered({panel.x + (panel.width * 0.5F), panel.bottom() - 50.0F * s},
                             "UP/DOWN SELECT   LEFT/RIGHT CHANGE   ESC BACK",
                             0.85F * s,
                             paper.with_alpha(0.55F));
        return;
    }

    const char* heading = "SHARD RUN";
    const char* subheading = "";
    if (screen == Screen::Title) {
        heading = "SHARD RUN";
        subheading = "A LOW-POLY FLIGHT";
    } else if (screen == Screen::LevelSelect) {
        heading = "SELECT LEVEL";
        subheading = "THREE ISLANDS / THREE LIGHTS";
    } else if (screen == Screen::Paused) {
        heading = "PAUSED";
        subheading = "THE ISLAND WAITS";
    } else if (screen == Screen::Won) {
        heading = "ALL SHARDS FOUND";
    } else if (screen == Screen::Lost) {
        heading = "TIME UP";
    }

    ui.add_text_centered({panel.x + (panel.width * 0.5F), panel.y + 28.0F * s}, heading, 3.4F * s, paper);
    if (subheading[0] != '\0') {
        ui.add_text_centered({panel.x + (panel.width * 0.5F), panel.y + 52.0F * s},
                             subheading,
                             1.1F * s,
                             accent.with_alpha(0.95F));
    }

    if (screen == Screen::Won || screen == Screen::Lost) {
        std::ostringstream line;
        if (screen == Screen::Won) {
            line << "BEST " << format_number(best_times[selected_level], 1) << " S";
        } else {
            line << "FIND THE LIGHT / TRY AGAIN";
        }
        ui.add_text_centered({panel.x + (panel.width * 0.5F), panel.y + 82.0F * s},
                             line.str(),
                             1.1F * s,
                             paper.with_alpha(0.8F));
    }

    const MenuList list = button_list(screen, virtual_width, virtual_height);
    for (dk::usize index = 0; index < list.count; ++index) {
        const char* label = menu_item_label(screen, index, selected_level);
        draw_button(ui, list.items[index], label, index == selected, accent, s);
        if (screen == Screen::LevelSelect && index < kLevelCount) {
            const dk::f32 best = best_times[index];
            if (best > 0.0F) {
                const dk::Rect rect = list.items[index];
                ui.add_text_right({rect.right() - 8.0F * s, rect.y + 5.0F * s},
                                  format_number(best, 1) + " S",
                                  0.9F * s,
                                  paper.with_alpha(0.6F));
            }
        }
    }

    const char* hint = "UP/DOWN SELECT   ENTER CONFIRM   ESC BACK";
    if (screen == Screen::Title) {
        hint = "WASD MOVE   MOUSE LOOK   WHEEL ZOOM   F1 STATS";
    } else if (screen == Screen::Won) {
        hint = "ENTER NEXT   R RETRY   ESC TITLE";
    }
    ui.add_text_centered({panel.x + (panel.width * 0.5F), panel.bottom() - 22.0F * s},
                         hint,
                         0.9F * s,
                         paper.with_alpha(0.55F));

    if (show_fps) {
        std::ostringstream stats;
        stats << "FPS " << static_cast<dk::i32>(fps + 0.5F);
        ui.add_text_right({virtual_width - 12.0F * s, 10.0F * s}, stats.str(), 1.0F * s, paper.with_alpha(0.6F));
    }
}

}  // namespace shard_run
