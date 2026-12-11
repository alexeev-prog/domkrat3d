#include <cmath>
#include <string>

#include "domkrat3d/render/post_fx.hpp"

namespace dk {

auto to_string(Ps2Preset preset) noexcept -> const char* {
    switch (preset) {
        case Ps2Preset::Ps2Classic:
            return "ps2-classic";
        case Ps2Preset::Ps2Wide:
            return "ps2-wide";
        case Ps2Preset::Ps2Hd:
            return "ps2-hd";
        case Ps2Preset::CleanLowPoly:
            return "clean-lowpoly";
        case Ps2Preset::ModernFhd:
            return "modern-fhd";
        case Ps2Preset::ModernQhd:
            return "modern-qhd";
        case Ps2Preset::ModernUhd:
            return "modern-uhd";
        case Ps2Preset::Cinematic:
            return "cinematic";
        case Ps2Preset::Ps1:
            return "ps1";
        case Ps2Preset::N64:
            return "n64";
        case Ps2Preset::Dreamcast:
            return "dreamcast";
        case Ps2Preset::Crt:
            return "crt";
        case Ps2Preset::Vhs:
            return "vhs";
        case Ps2Preset::GameBoy:
            return "gameboy";
    }
    return "ps2-wide";
}

auto parse_preset(std::string_view name) noexcept -> Ps2Preset {
    if (name == "ps2-classic") {
        return Ps2Preset::Ps2Classic;
    }
    if (name == "ps2-hd" || name == "ps2-720p") {
        return Ps2Preset::Ps2Hd;
    }
    if (name == "clean-lowpoly" || name == "clean") {
        return Ps2Preset::CleanLowPoly;
    }
    if (name == "modern-fhd" || name == "modern" || name == "fhd" || name == "1080p") {
        return Ps2Preset::ModernFhd;
    }
    if (name == "modern-qhd" || name == "qhd" || name == "1440p" || name == "2k") {
        return Ps2Preset::ModernQhd;
    }
    if (name == "modern-uhd" || name == "uhd" || name == "4k" || name == "2160p") {
        return Ps2Preset::ModernUhd;
    }
    if (name == "cinematic" || name == "film") {
        return Ps2Preset::Cinematic;
    }
    if (name == "ps1" || name == "playstation") {
        return Ps2Preset::Ps1;
    }
    if (name == "n64" || name == "nintendo64") {
        return Ps2Preset::N64;
    }
    if (name == "dreamcast" || name == "dc") {
        return Ps2Preset::Dreamcast;
    }
    if (name == "crt" || name == "crt-tv") {
        return Ps2Preset::Crt;
    }
    if (name == "vhs" || name == "vhs-tape") {
        return Ps2Preset::Vhs;
    }
    if (name == "gameboy" || name == "gb") {
        return Ps2Preset::GameBoy;
    }
    return Ps2Preset::Ps2Wide;
}

auto preset_index(Ps2Preset preset) noexcept -> u32 {
    return static_cast<u32>(preset);
}

auto preset_at(u32 index) noexcept -> Ps2Preset {
    return static_cast<Ps2Preset>(index < kStylePresetCount ? index : static_cast<u32>(Ps2Preset::Ps2Wide));
}

auto PostFxSettings::preset(Ps2Preset selected) noexcept -> PostFxSettings {
    PostFxSettings settings{};
    settings.style = selected;
    switch (selected) {
        case Ps2Preset::Ps2Classic:
            settings.virtual_height = 448U;
            settings.snap_strength = 0.65F;
            settings.affine_strength = 0.22F;
            settings.scanlines = 0.10F;
            settings.vignette = 0.34F;
            settings.grain = 0.06F;
            settings.chromatic_aberration = 0.7F;
            settings.barrel = 0.045F;
            settings.bloom = 0.14F;
            settings.exposure = 1.10F;
            break;
        case Ps2Preset::Ps2Wide:
            settings.virtual_height = 360U;
            settings.snap_strength = 0.55F;
            settings.affine_strength = 0.16F;
            settings.scanlines = 0.08F;
            settings.vignette = 0.30F;
            settings.grain = 0.05F;
            settings.chromatic_aberration = 0.6F;
            settings.barrel = 0.035F;
            settings.bloom = 0.12F;
            settings.exposure = 1.14F;
            break;
        case Ps2Preset::Ps2Hd:
            settings.virtual_height = 720U;
            settings.snap_strength = 0.45F;
            settings.affine_strength = 0.10F;
            settings.scanlines = 0.05F;
            settings.vignette = 0.27F;
            settings.grain = 0.04F;
            settings.chromatic_aberration = 0.38F;
            settings.barrel = 0.022F;
            settings.bloom = 0.13F;
            settings.exposure = 1.10F;
            break;
        case Ps2Preset::CleanLowPoly:
            settings.virtual_height = 540U;
            settings.snap_strength = 0.0F;
            settings.affine_strength = 0.0F;
            settings.scanlines = 0.0F;
            settings.vignette = 0.16F;
            settings.grain = 0.02F;
            settings.chromatic_aberration = 0.0F;
            settings.barrel = 0.0F;
            settings.bloom = 0.05F;
            settings.exposure = 1.04F;
            settings.dither = false;
            settings.fxaa = 0.35F;
            settings.sharpening = 0.12F;
            settings.linear_filter = true;
            break;
        case Ps2Preset::ModernFhd:
            settings.virtual_height = 1080U;
            settings.snap_strength = 0.0F;
            settings.affine_strength = 0.0F;
            settings.scanlines = 0.0F;
            settings.vignette = 0.10F;
            settings.grain = 0.015F;
            settings.chromatic_aberration = 0.0F;
            settings.barrel = 0.0F;
            settings.bloom = 0.10F;
            settings.exposure = 1.0F;
            settings.color_levels = 256U;
            settings.dither = false;
            settings.fxaa = 0.75F;
            settings.sharpening = 0.25F;
            settings.saturation = 1.06F;
            settings.contrast = 1.03F;
            settings.linear_filter = true;
            break;
        case Ps2Preset::ModernQhd:
            settings = PostFxSettings::preset(Ps2Preset::ModernFhd);
            settings.style = Ps2Preset::ModernQhd;
            settings.virtual_height = 1440U;
            break;
        case Ps2Preset::ModernUhd:
            settings = PostFxSettings::preset(Ps2Preset::ModernFhd);
            settings.style = Ps2Preset::ModernUhd;
            settings.virtual_height = 2160U;
            break;
        case Ps2Preset::Ps1:
            settings.virtual_height = 240U;
            settings.snap_strength = 0.80F;
            settings.affine_strength = 0.50F;
            settings.scanlines = 0.12F;
            settings.vignette = 0.28F;
            settings.grain = 0.06F;
            settings.chromatic_aberration = 0.9F;
            settings.barrel = 0.05F;
            settings.bloom = 0.04F;
            settings.exposure = 1.05F;
            settings.color_levels = 16U;
            settings.dither = true;
            settings.tint_r = 1.0F;
            settings.tint_g = 0.96F;
            settings.tint_b = 0.90F;
            break;
        case Ps2Preset::N64:
            settings.virtual_height = 360U;
            settings.snap_strength = 0.35F;
            settings.affine_strength = 0.04F;
            settings.scanlines = 0.0F;
            settings.vignette = 0.18F;
            settings.grain = 0.02F;
            settings.chromatic_aberration = 0.2F;
            settings.barrel = 0.01F;
            settings.bloom = 0.08F;
            settings.exposure = 1.08F;
            settings.color_levels = 64U;
            settings.dither = true;
            settings.tint_r = 1.0F;
            settings.tint_g = 0.98F;
            settings.tint_b = 0.95F;
            break;
        case Ps2Preset::Dreamcast:
            settings.virtual_height = 480U;
            settings.snap_strength = 0.20F;
            settings.affine_strength = 0.0F;
            settings.scanlines = 0.02F;
            settings.vignette = 0.15F;
            settings.grain = 0.015F;
            settings.chromatic_aberration = 0.1F;
            settings.barrel = 0.005F;
            settings.bloom = 0.09F;
            settings.exposure = 1.05F;
            settings.color_levels = 128U;
            settings.dither = false;
            break;
        case Ps2Preset::Crt:
            settings.virtual_height = 720U;
            settings.snap_strength = 0.30F;
            settings.affine_strength = 0.05F;
            settings.scanlines = 0.18F;
            settings.vignette = 0.35F;
            settings.grain = 0.03F;
            settings.chromatic_aberration = 0.7F;
            settings.barrel = 0.08F;
            settings.bloom = 0.12F;
            settings.exposure = 1.10F;
            settings.color_levels = 64U;
            settings.dither = true;
            break;
        case Ps2Preset::Vhs:
            settings.virtual_height = 360U;
            settings.snap_strength = 0.40F;
            settings.affine_strength = 0.10F;
            settings.scanlines = 0.10F;
            settings.vignette = 0.22F;
            settings.grain = 0.12F;
            settings.chromatic_aberration = 2.4F;
            settings.barrel = 0.02F;
            settings.bloom = 0.10F;
            settings.exposure = 1.06F;
            settings.color_levels = 64U;
            settings.dither = true;
            settings.tint_r = 0.94F;
            settings.tint_g = 0.98F;
            settings.tint_b = 1.0F;
            break;
        case Ps2Preset::GameBoy:
            settings.virtual_height = 240U;
            settings.snap_strength = 0.70F;
            settings.affine_strength = 0.35F;
            settings.scanlines = 0.08F;
            settings.vignette = 0.20F;
            settings.grain = 0.05F;
            settings.chromatic_aberration = 0.2F;
            settings.barrel = 0.02F;
            settings.bloom = 0.04F;
            settings.exposure = 1.0F;
            settings.color_levels = 16U;
            settings.dither = false;
            settings.tint_r = 0.55F;
            settings.tint_g = 0.85F;
            settings.tint_b = 0.45F;
            break;
        case Ps2Preset::Cinematic:
            settings.virtual_height = 1080U;
            settings.snap_strength = 0.0F;
            settings.affine_strength = 0.0F;
            settings.scanlines = 0.0F;
            settings.vignette = 0.28F;
            settings.grain = 0.05F;
            settings.chromatic_aberration = 0.18F;
            settings.barrel = 0.0F;
            settings.bloom = 0.18F;
            settings.exposure = 1.08F;
            settings.color_levels = 256U;
            settings.dither = false;
            settings.fxaa = 0.5F;
            settings.sharpening = 0.18F;
            settings.saturation = 1.10F;
            settings.contrast = 1.06F;
            settings.letterbox = 0.10F;
            settings.tone_map = true;
            settings.linear_filter = true;
            break;
    }
    return settings;
}

auto PostFxSettings::validate(std::string* error) const -> bool {
    const auto reject = [error](const char* message) {
        if (error != nullptr) {
            *error = message;
        }
        return false;
    };

    if (virtual_height < 180U || virtual_height > 2160U) {
        return reject("virtual height must be between 180 and 2160");
    }
    if (!std::isfinite(render_scale) || render_scale < 0.5F || render_scale > 2.0F) {
        return reject("render scale must be in [0.5, 2]");
    }
    if (!std::isfinite(snap_strength) || snap_strength < 0.0F || snap_strength > 1.0F) {
        return reject("snap strength must be in [0, 1]");
    }
    if (!std::isfinite(affine_strength) || affine_strength < 0.0F || affine_strength > 1.0F) {
        return reject("affine strength must be in [0, 1]");
    }
    if (!std::isfinite(scanlines) || scanlines < 0.0F || scanlines > 1.0F) {
        return reject("scanlines must be in [0, 1]");
    }
    if (!std::isfinite(vignette) || vignette < 0.0F || vignette > 1.0F) {
        return reject("vignette must be in [0, 1]");
    }
    if (!std::isfinite(grain) || grain < 0.0F || grain > 1.0F) {
        return reject("grain must be in [0, 1]");
    }
    if (!std::isfinite(chromatic_aberration) || chromatic_aberration < 0.0F || chromatic_aberration > 8.0F) {
        return reject("chromatic aberration must be in [0, 8]");
    }
    if (!std::isfinite(barrel) || barrel < 0.0F || barrel > 0.3F) {
        return reject("barrel distortion must be in [0, 0.3]");
    }
    if (!std::isfinite(bloom) || bloom < 0.0F || bloom > 1.0F) {
        return reject("bloom must be in [0, 1]");
    }
    if (!std::isfinite(exposure) || exposure < 0.1F || exposure > 4.0F) {
        return reject("exposure must be in [0.1, 4]");
    }
    if (!std::isfinite(flash) || flash < 0.0F || flash > 1.0F) {
        return reject("flash must be in [0, 1]");
    }
    if (!std::isfinite(fade) || fade < 0.0F || fade > 1.0F) {
        return reject("fade must be in [0, 1]");
    }
    if (!std::isfinite(fxaa) || fxaa < 0.0F || fxaa > 1.0F) {
        return reject("fxaa must be in [0, 1]");
    }
    if (!std::isfinite(sharpening) || sharpening < 0.0F || sharpening > 2.0F) {
        return reject("sharpening must be in [0, 2]");
    }
    if (!std::isfinite(saturation) || saturation < 0.0F || saturation > 2.0F) {
        return reject("saturation must be in [0, 2]");
    }
    if (!std::isfinite(contrast) || contrast < 0.5F || contrast > 2.0F) {
        return reject("contrast must be in [0.5, 2]");
    }
    if (!std::isfinite(letterbox) || letterbox < 0.0F || letterbox > 0.3F) {
        return reject("letterbox must be in [0, 0.3]");
    }
    if (!std::isfinite(tint_r) || !std::isfinite(tint_g) || !std::isfinite(tint_b) || tint_r < 0.0F ||
        tint_r > 2.0F || tint_g < 0.0F || tint_g > 2.0F || tint_b < 0.0F || tint_b > 2.0F) {
        return reject("tint channels must be in [0, 2]");
    }
    if (!std::isfinite(music_volume) || music_volume < 0.0F || music_volume > 1.0F ||
        !std::isfinite(sfx_volume) || sfx_volume < 0.0F || sfx_volume > 1.0F) {
        return reject("audio volumes must be in [0, 1]");
    }
    if (color_levels < 2U || color_levels > 256U) {
        return reject("color levels must be in [2, 256]");
    }
    if (error != nullptr) {
        error->clear();
    }
    return true;
}

auto compute_virtual_size(f32 aspect,
                          u32 requested_height,
                          u32 max_height,
                          f32 render_scale) noexcept -> VirtualSize {
    const f32 safe_aspect = clamp(aspect, 0.5F, 3.6F);
    const u32 limit = clamp(max_height, 180U, 2160U);
    const u32 base = requested_height == 0U ? limit : clamp(requested_height, 180U, limit);
    const f32 scale = clamp(render_scale, 0.5F, 2.0F);
    u32 height = static_cast<u32>(std::lround(static_cast<f32>(base) * scale));
    height = (height + 1U) & ~1U;
    height = clamp(height, 180U, 2160U);
    u32 width = static_cast<u32>(std::lround(static_cast<f32>(height) * safe_aspect));
    width = (width + 1U) & ~1U;
    width = clamp(width, 240U, 5120U);
    return {width, height};
}

}  // namespace dk
