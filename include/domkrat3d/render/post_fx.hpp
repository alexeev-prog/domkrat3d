#pragma once

#include <string>
#include <string_view>

#include "domkrat3d/core/types.hpp"

namespace dk {

enum class Ps2Preset : u8 { Ps2Classic = 0, Ps2Wide = 1, CleanLowPoly = 2 };

[[nodiscard]] auto to_string(Ps2Preset preset) noexcept -> const char*;
[[nodiscard]] auto parse_preset(std::string_view name) noexcept -> Ps2Preset;

struct PostFxSettings {
    u32 virtual_height{360};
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
    u32 color_levels{32};
    bool dither{true};
    bool interlace{false};

    [[nodiscard]] static auto preset(Ps2Preset selected) noexcept -> PostFxSettings;
    [[nodiscard]] auto validate(std::string* error = nullptr) const -> bool;
};

struct VirtualSize {
    u32 width{640};
    u32 height{360};
};

[[nodiscard]] auto compute_virtual_size(f32 aspect, u32 requested_height) noexcept -> VirtualSize;

}  // namespace dk
