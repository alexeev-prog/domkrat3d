#pragma once

#include <string>
#include <string_view>

#include "domkrat3d/core/types.hpp"

namespace dk {

enum class Ps2Preset : u8 {
    Ps2Classic = 0,
    Ps2Wide = 1,
    Ps2Hd = 2,
    CleanLowPoly = 3,
    ModernFhd = 4,
    ModernQhd = 5,
    ModernUhd = 6,
    Cinematic = 7,
    Ps1 = 8,
    N64 = 9,
    Dreamcast = 10,
    Crt = 11,
    Vhs = 12,
    GameBoy = 13
};

[[nodiscard]] auto to_string(Ps2Preset preset) noexcept -> const char*;
[[nodiscard]] auto parse_preset(std::string_view name) noexcept -> Ps2Preset;

struct PostFxSettings {
    Ps2Preset style{Ps2Preset::Ps2Wide};
    u32 virtual_height{360};
    f32 render_scale{1.0F};
    f32 snap_strength{0.55F};
    f32 affine_strength{0.35F};
    f32 scanlines{0.08F};
    f32 vignette{0.30F};
    f32 grain{0.05F};
    f32 chromatic_aberration{0.60F};
    f32 barrel{0.035F};
    f32 bloom{0.12F};
    f32 exposure{1.0F};
    f32 flash{0.0F};
    f32 fade{0.0F};
    f32 fxaa{0.0F};
    f32 sharpening{0.0F};
    f32 saturation{1.0F};
    f32 contrast{1.0F};
    f32 letterbox{0.0F};
    f32 tint_r{1.0F};
    f32 tint_g{1.0F};
    f32 tint_b{1.0F};
    f32 music_volume{0.45F};
    f32 sfx_volume{0.8F};
    u32 color_levels{32};
    bool dither{true};
    bool interlace{false};
    bool tone_map{false};
    bool linear_filter{false};
    bool mute{false};

    [[nodiscard]] static auto preset(Ps2Preset selected) noexcept -> PostFxSettings;
    [[nodiscard]] auto validate(std::string* error = nullptr) const -> bool;
};

struct VirtualSize {
    u32 width{640};
    u32 height{360};
};

[[nodiscard]] auto compute_virtual_size(f32 aspect,
                                        u32 requested_height,
                                        u32 max_height = 2160U,
                                        f32 render_scale = 1.0F) noexcept -> VirtualSize;
[[nodiscard]] auto preset_index(Ps2Preset preset) noexcept -> u32;
[[nodiscard]] auto preset_at(u32 index) noexcept -> Ps2Preset;
inline constexpr u32 kStylePresetCount = 14U;

}  // namespace dk
