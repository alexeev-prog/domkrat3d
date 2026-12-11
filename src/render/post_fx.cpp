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
        case Ps2Preset::CleanLowPoly:
            return "clean-lowpoly";
    }
    return "ps2-wide";
}

auto parse_preset(std::string_view name) noexcept -> Ps2Preset {
    if (name == "ps2-classic") {
        return Ps2Preset::Ps2Classic;
    }
    if (name == "clean-lowpoly") {
        return Ps2Preset::CleanLowPoly;
    }
    return Ps2Preset::Ps2Wide;
}

auto PostFxSettings::preset(Ps2Preset selected) noexcept -> PostFxSettings {
    PostFxSettings settings{};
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

    if (virtual_height < 180U || virtual_height > 1080U) {
        return reject("virtual height must be between 180 and 1080");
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
    if (color_levels < 2U || color_levels > 256U) {
        return reject("color levels must be in [2, 256]");
    }
    if (error != nullptr) {
        error->clear();
    }
    return true;
}

auto compute_virtual_size(f32 aspect, u32 requested_height) noexcept -> VirtualSize {
    const f32 safe_aspect = clamp(aspect, 0.5F, 3.0F);
    const u32 height = clamp(requested_height, 180U, 1080U);
    u32 width = static_cast<u32>(std::lround(static_cast<f32>(height) * safe_aspect));
    width = (width + 1U) & ~1U;
    width = clamp(width, 240U, 1024U);
    return {width, height};
}

}  // namespace dk
