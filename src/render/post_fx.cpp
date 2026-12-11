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
