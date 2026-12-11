#pragma once

#include "domkrat3d/assets/texture.hpp"
#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/types.hpp"

namespace dk {

struct Material {
    TextureTile tile{TextureTile::Stone};
    Rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
    f32 emissive{0.0F};
    f32 uv_scale{1.0F};
    bool unlit{false};
    bool alpha_blend{false};

    [[nodiscard]] static constexpr auto lit(TextureTile texture_tile = TextureTile::Stone) noexcept -> Material {
        Material material{};
        material.tile = texture_tile;
        return material;
    }

    [[nodiscard]] static constexpr auto glow(Rgba color) noexcept -> Material {
        Material material{};
        material.unlit = true;
        material.emissive = 1.0F;
        material.tile = TextureTile::Solid;
        material.tint = color;
        return material;
    }
};

}  // namespace dk
