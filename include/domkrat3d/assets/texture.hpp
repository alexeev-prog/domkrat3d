#pragma once

#include <array>
#include <optional>
#include <vector>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/core/types.hpp"

namespace dk {

struct TextureData {
    u32 width{0};
    u32 height{0};
    std::vector<u8> pixels;

    [[nodiscard]] auto valid() const noexcept -> bool;
    [[nodiscard]] auto pixel(u32 x, u32 y) const noexcept -> u32;
    [[nodiscard]] auto sample_rgba(u32 x, u32 y) const noexcept -> Rgba;
};

enum class TextureTile : u8 { Checker = 0, Grass = 1, Stone = 2, Sand = 3, Shadow = 4, Solid = 5 };

inline constexpr u32 kAtlasTileSize = 128;
inline constexpr u32 kAtlasColumns = 2;
inline constexpr u32 kAtlasRows = 3;
inline constexpr u32 kAtlasWidth = kAtlasTileSize * kAtlasColumns;
inline constexpr u32 kAtlasHeight = kAtlasTileSize * kAtlasRows;

struct TextureOverrides {
    std::array<std::optional<TextureData>, 6> tiles{};

    [[nodiscard]] auto empty() const noexcept -> bool;
};

[[nodiscard]] auto tile_pattern(TextureTile tile, u32 x, u32 y) -> u8;
[[nodiscard]] auto make_texture_atlas(const TextureOverrides* overrides = nullptr) -> TextureData;
[[nodiscard]] auto atlas_tile_uv(TextureTile tile) noexcept -> Vec2;

struct Glyph {
    u32 x{0};
    u32 width{5};
    bool supported{false};
};

inline constexpr u32 kGlyphWidth = 5;
inline constexpr u32 kGlyphHeight = 7;
inline constexpr u32 kGlyphAdvance = 6;
inline constexpr u32 kFontFirstChar = 32;
inline constexpr u32 kFontLastChar = 90;
inline constexpr u32 kFontAtlasWidth = 384;
inline constexpr u32 kFontAtlasHeight = 8;

[[nodiscard]] auto make_font_atlas() -> TextureData;
[[nodiscard]] auto glyph_for(char character) noexcept -> Glyph;
[[nodiscard]] auto glyph_uv(char character) noexcept -> Vec2;
[[nodiscard]] auto font_atlas_width() noexcept -> f32;

}  // namespace dk
