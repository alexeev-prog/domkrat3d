#include <algorithm>
#include <array>
#include <cmath>

#include "domkrat3d/assets/texture.hpp"
#include "domkrat3d/core/random.hpp"

namespace dk {

namespace {

constexpr std::array<std::array<u8, 7>, 59> kGlyphs{{
    {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000},  // space
    {0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00000, 0b00100},  // !
    {0b01010, 0b01010, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000},  // "
    {0b01010, 0b01010, 0b11111, 0b01010, 0b11111, 0b01010, 0b01010},  // #
    {0b00100, 0b01111, 0b10100, 0b01110, 0b00101, 0b11110, 0b00100},  // $
    {0b11001, 0b11010, 0b00100, 0b01000, 0b10110, 0b01011, 0b00000},  // %
    {0b01100, 0b10010, 0b10100, 0b01000, 0b10101, 0b10010, 0b01101},  // &
    {0b00100, 0b00100, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000},  // '
    {0b00010, 0b00100, 0b01000, 0b01000, 0b01000, 0b00100, 0b00010},  // (
    {0b01000, 0b00100, 0b00010, 0b00010, 0b00010, 0b00100, 0b01000},  // )
    {0b00000, 0b00100, 0b10101, 0b01110, 0b10101, 0b00100, 0b00000},  // *
    {0b00000, 0b00100, 0b00100, 0b11111, 0b00100, 0b00100, 0b00000},  // +
    {0b00000, 0b00000, 0b00000, 0b00000, 0b00100, 0b00100, 0b01000},  // ,
    {0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000},  // -
    {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00100},  // .
    {0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b00000, 0b00000},  // /
    {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110},  // 0
    {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},  // 1
    {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111},  // 2
    {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110},  // 3
    {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010},  // 4
    {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110},  // 5
    {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110},  // 6
    {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000},  // 7
    {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110},  // 8
    {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100},  // 9
    {0b00000, 0b00100, 0b00000, 0b00000, 0b00100, 0b00000, 0b00000},  // :
    {0b00000, 0b00100, 0b00000, 0b00000, 0b00100, 0b00100, 0b01000},  // ;
    {0b00010, 0b00100, 0b01000, 0b10000, 0b01000, 0b00100, 0b00010},  // <
    {0b00000, 0b00000, 0b11111, 0b00000, 0b11111, 0b00000, 0b00000},  // =
    {0b01000, 0b00100, 0b00010, 0b00001, 0b00010, 0b00100, 0b01000},  // >
    {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b00000, 0b00100},  // ?
    {0b01110, 0b10001, 0b10111, 0b10101, 0b10111, 0b10000, 0b01110},  // @
    {0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},  // A
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110},  // B
    {0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110},  // C
    {0b11100, 0b10010, 0b10001, 0b10001, 0b10001, 0b10010, 0b11100},  // D
    {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111},  // E
    {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000},  // F
    {0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01111},  // G
    {0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001},  // H
    {0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110},  // I
    {0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100},  // J
    {0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001},  // K
    {0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111},  // L
    {0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001},  // M
    {0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001},  // N
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},  // O
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000},  // P
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101},  // Q
    {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001},  // R
    {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110},  // S
    {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100},  // T
    {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110},  // U
    {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100},  // V
    {0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b10101, 0b01010},  // W
    {0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001},  // X
    {0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100},  // Y
    {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111},  // Z
}};

auto put_pixel(TextureData& texture, u32 x, u32 y, u8 red, u8 green, u8 blue, u8 alpha) -> void {
    const usize offset = ((static_cast<usize>(y) * texture.width) + x) * 4U;
    texture.pixels[offset] = red;
    texture.pixels[offset + 1U] = green;
    texture.pixels[offset + 2U] = blue;
    texture.pixels[offset + 3U] = alpha;
}

}  // namespace

auto tile_pattern(TextureTile tile, u32 x, u32 y) -> u8 {
    const u32 noise = static_cast<u32>(hash_unit(((y * 197U) + (x * 9277U)) + (static_cast<u32>(tile) * 26699U)) *
                                       48.0F);
    switch (tile) {
        case TextureTile::Checker: {
            const bool light = (((x / 14U) + (y / 14U)) % 2U) == 0U;
            return static_cast<u8>(light ? 214U + noise : 150U + (noise / 2U));
        }
        case TextureTile::Grass: {
            const f32 wave = std::sin(static_cast<f32>(x) * 0.11F) + std::sin(static_cast<f32>(y) * 0.13F);
            u8 value = static_cast<u8>(183U + noise + (wave * 4.0F));
            if (hash_unit((x * 731U) + (y * 1759U) + 5U) < 0.05F) {
                value = static_cast<u8>(std::min<u32>(255U, value + 30U));
            }
            if (hash_unit((x * 449U) + (y * 2221U) + 11U) < 0.035F) {
                value = static_cast<u8>(value > 40U ? value - 32U : 0U);
            }
            return value;
        }
        case TextureTile::Stone: {
            const u32 row = y / 28U;
            const u32 offset = (row % 2U) * 22U;
            const u32 brick_x = (x + offset) % 42U;
            const bool mortar = (y % 28U) < 3U || brick_x < 3U;
            const f32 shade = std::sin(static_cast<f32>(y) * 0.22F) * 6.0F;
            return static_cast<u8>(mortar ? 118U + (noise / 4U) : 190U + noise + shade);
        }
        case TextureTile::Sand: {
            const f32 ripple = std::sin((static_cast<f32>(x) * 0.9F + static_cast<f32>(y) * 1.4F) * 0.11F) * 7.0F;
            u8 value = static_cast<u8>(215U + (noise / 2U) + ripple);
            if (hash_unit((x * 997U) + (y * 313U) + 17U) < 0.045F) {
                value = static_cast<u8>(value > 30U ? value - 30U : 0U);
            }
            return value;
        }
        case TextureTile::Shadow:
        case TextureTile::Solid:
            return 255U;
    }
    return 255U;
}

auto TextureData::valid() const noexcept -> bool {
    return width > 0U && height > 0U &&
           pixels.size() == static_cast<usize>(width) * static_cast<usize>(height) * 4U;
}

auto TextureData::pixel(u32 x, u32 y) const noexcept -> u32 {
    if (!valid() || x >= width || y >= height) {
        return 0U;
    }
    const usize offset = ((static_cast<usize>(y) * width) + x) * 4U;
    return (static_cast<u32>(pixels[offset]) << 24U) | (static_cast<u32>(pixels[offset + 1U]) << 16U) |
           (static_cast<u32>(pixels[offset + 2U]) << 8U) | static_cast<u32>(pixels[offset + 3U]);
}

auto TextureData::sample_rgba(u32 x, u32 y) const noexcept -> Rgba {
    const u32 packed = pixel(x, y);
    return {static_cast<f32>((packed >> 24U) & 0xFFU) / 255.0F,
            static_cast<f32>((packed >> 16U) & 0xFFU) / 255.0F,
            static_cast<f32>((packed >> 8U) & 0xFFU) / 255.0F,
            static_cast<f32>(packed & 0xFFU) / 255.0F};
}

auto TextureOverrides::empty() const noexcept -> bool {
    for (const auto& tile : tiles) {
        if (tile.has_value()) {
            return false;
        }
    }
    return true;
}

auto make_texture_atlas(const TextureOverrides* overrides) -> TextureData {
    TextureData texture;
    texture.width = kAtlasWidth;
    texture.height = kAtlasHeight;
    texture.pixels.assign(static_cast<usize>(kAtlasWidth) * kAtlasHeight * 4U, 0U);

    for (u32 row = 0; row < kAtlasRows; ++row) {
        for (u32 column = 0; column < kAtlasColumns; ++column) {
            const auto tile = static_cast<TextureTile>((row * kAtlasColumns) + column);
            for (u32 y = 0; y < kAtlasTileSize; ++y) {
                for (u32 x = 0; x < kAtlasTileSize; ++x) {
                    const u32 atlas_x = (column * kAtlasTileSize) + x;
                    const u32 atlas_y = (row * kAtlasTileSize) + y;
                    const u8 value = tile_pattern(tile, x, y);
                    if (overrides != nullptr && overrides->tiles[static_cast<usize>(tile)].has_value()) {
                        const TextureData& source = *overrides->tiles[static_cast<usize>(tile)];
                        const u32 source_x =
                            source.width > 0U ? (x * source.width) / kAtlasTileSize : 0U;
                        const u32 source_y =
                            source.height > 0U ? (y * source.height) / kAtlasTileSize : 0U;
                        if (source.valid()) {
                            const u32 pixel = source.pixel(source_x, source_y);
                            put_pixel(texture,
                                      atlas_x,
                                      atlas_y,
                                      static_cast<u8>((pixel >> 24U) & 0xFFU),
                                      static_cast<u8>((pixel >> 16U) & 0xFFU),
                                      static_cast<u8>((pixel >> 8U) & 0xFFU),
                                      static_cast<u8>(pixel & 0xFFU));
                        }
                    } else if (tile == TextureTile::Shadow) {
                        const f32 dx = (static_cast<f32>(x) - static_cast<f32>(kAtlasTileSize) * 0.5F) /
                                       (static_cast<f32>(kAtlasTileSize) * 0.5F);
                        const f32 dy = (static_cast<f32>(y) - static_cast<f32>(kAtlasTileSize) * 0.5F) /
                                       (static_cast<f32>(kAtlasTileSize) * 0.5F);
                        const f32 distance = std::sqrt((dx * dx) + (dy * dy));
                        const f32 alpha = saturate(1.0F - distance);
                        put_pixel(texture,
                                  atlas_x,
                                  atlas_y,
                                  255U,
                                  255U,
                                  255U,
                                  static_cast<u8>(alpha * alpha * 255.0F));
                    } else {
                        put_pixel(texture, atlas_x, atlas_y, value, value, value, 255U);
                    }
                }
            }
        }
    }
    return texture;
}  // GCOVR_EXCL_LINE

auto atlas_tile_uv(TextureTile tile) noexcept -> Vec2 {
    const u32 index = static_cast<u32>(tile);
    const u32 column = index % kAtlasColumns;
    const u32 row = index / kAtlasColumns;
    return {static_cast<f32>(column) / static_cast<f32>(kAtlasColumns),
            static_cast<f32>(row) / static_cast<f32>(kAtlasRows)};
}

auto make_font_atlas() -> TextureData {
    TextureData texture;
    texture.width = kFontAtlasWidth;
    texture.height = kFontAtlasHeight;
    texture.pixels.assign(static_cast<usize>(kFontAtlasWidth) * kFontAtlasHeight * 4U, 0U);

    for (usize glyph_index = 0; glyph_index < kGlyphs.size(); ++glyph_index) {
        const u32 base_x = static_cast<u32>(glyph_index) * kGlyphAdvance;
        for (u32 row = 0; row < kGlyphHeight; ++row) {
            const u8 bits = kGlyphs[glyph_index][row];
            for (u32 column = 0; column < kGlyphWidth; ++column) {
                const bool set = ((bits >> (4U - column)) & 1U) != 0U;
                if (set) {
                    put_pixel(texture, base_x + column, row, 255U, 255U, 255U, 255U);
                }
            }
        }
    }

    for (u32 y = 2; y < 6; ++y) {
        for (u32 x = 368; x < 372; ++x) {
            put_pixel(texture, x, y, 255U, 255U, 255U, 255U);
        }
    }
    return texture;
}  // GCOVR_EXCL_LINE

auto glyph_for(char character) noexcept -> Glyph {
    char code = character;
    if (code >= 'a' && code <= 'z') {
        code = static_cast<char>(code - ('a' - 'A'));
    }
    if (code < static_cast<char>(kFontFirstChar) || code > static_cast<char>(kFontLastChar)) {
        return {0U, kGlyphAdvance, false};
    }
    const u32 index = static_cast<u32>(code) - kFontFirstChar;
    return {index * kGlyphAdvance, kGlyphWidth, true};
}

auto glyph_uv(char character) noexcept -> Vec2 {
    const Glyph glyph = glyph_for(character);
    return {static_cast<f32>(glyph.x) / static_cast<f32>(kFontAtlasWidth), 0.0F};
}

auto font_atlas_width() noexcept -> f32 {
    return static_cast<f32>(kFontAtlasWidth);
}

}  // namespace dk
