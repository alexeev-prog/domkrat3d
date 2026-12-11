#pragma once

#include <array>
#include <optional>
#include <string>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/render/post_fx.hpp"
#include "domkrat3d/render/ui.hpp"
#include "levels.hpp"

namespace shard_run {

enum class Screen : dk::u8 { Title = 0, LevelSelect, Settings, Playing, Paused, Won, Lost };

struct CameraSettings {
    dk::f32 sensitivity{1.0F};
    dk::f32 distance{6.2F};
    dk::f32 fov{58.0F};
    bool invert_x{false};
    bool invert_y{false};
    bool shake{true};
};

enum class SettingId : dk::u8 {
    StylePreset = 0,
    RenderScale,
    Fxaa,
    Sharpening,
    Bloom,
    Vignette,
    Grain,
    Scanlines,
    Dither,
    ColorLevels,
    Chromatic,
    Letterbox,
    ToneMap,
    LinearFilter,
    CameraDistance,
    CameraFov,
    MouseSensitivity,
    InvertX,
    InvertY,
    CameraShake,
    ShowFps,
    MusicVolume,
    SfxVolume,
    Mute,
    Count
};

inline constexpr dk::usize kSettingCount = static_cast<dk::usize>(SettingId::Count);
inline constexpr dk::usize kMaxMenuItems = 32U;

struct MenuList {
    std::array<dk::Rect, kMaxMenuItems> items{};
    dk::usize count{0};

    void add(const dk::Rect& rect) noexcept;
};

[[nodiscard]] auto menu_item_count(Screen screen) noexcept -> dk::usize;
[[nodiscard]] auto menu_layout(Screen screen, dk::f32 virtual_width, dk::f32 virtual_height) -> MenuList;
[[nodiscard]] auto menu_item_label(Screen screen, dk::usize index, dk::u32 selected_level) noexcept -> const char*;
[[nodiscard]] auto menu_hit_test(const MenuList& menu, dk::Vec2 point) -> std::optional<dk::usize>;

[[nodiscard]] auto setting_label(SettingId setting) noexcept -> const char*;
[[nodiscard]] auto settings_value_text(SettingId setting,
                                       const dk::PostFxSettings& post,
                                       const CameraSettings& camera,
                                       bool show_fps) -> std::string;
void apply_setting_delta(SettingId setting,
                         dk::i32 delta,
                         dk::PostFxSettings& post,
                         CameraSettings& camera,
                         bool& show_fps);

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
               dk::f32 virtual_height);

}  // namespace shard_run
