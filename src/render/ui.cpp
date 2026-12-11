#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

#include "domkrat3d/render/ui.hpp"

namespace dk {

namespace {

constexpr f32 kLineHeight = 8.0F;
constexpr f32 kWhiteU = 370.0F / static_cast<f32>(kFontAtlasWidth);
constexpr f32 kWhiteV = 4.0F / static_cast<f32>(kFontAtlasHeight);

}  // namespace

UiBatch::UiBatch(usize initial_quads) {
    reserve(initial_quads);
}

void UiBatch::clear() noexcept {
    vertices_.clear();
    quad_count_ = 0;
}

void UiBatch::reserve(usize quad_count) {
    vertices_.reserve(quad_count * 6U);
}

void UiBatch::push_quad(Vec2 min, Vec2 max, Vec2 uv_min, Vec2 uv_max, Rgba color) {
    const auto add = [this, color](Vec2 position, Vec2 uv) {
        vertices_.push_back({position, uv, color});
    };
    add(min, uv_min);
    add({max.x, min.y}, {uv_max.x, uv_min.y});
    add(max, uv_max);
    add(min, uv_min);
    add(max, uv_max);
    add({min.x, max.y}, {uv_min.x, uv_max.y});
    ++quad_count_;
}

void UiBatch::add_quad(const Rect& rect, const Rect& uv_rect, Rgba color) {
    if (rect.width <= 0.0F || rect.height <= 0.0F) {
        return;
    }
    const Vec2 uv_min{uv_rect.x, uv_rect.y};
    const Vec2 uv_max{uv_rect.right(), uv_rect.bottom()};
    push_quad({rect.x, rect.y}, {rect.right(), rect.bottom()}, uv_min, uv_max, color);
}

void UiBatch::add_quad(const Rect& rect, Rgba color) {
    add_quad(rect, {kWhiteU, kWhiteV, 0.0F, 0.0F}, color);
}

void UiBatch::add_rect(const Rect& rect, Rgba color) {
    add_quad(rect, color);
}

void UiBatch::push_glyph(Vec2 position, char character, f32 scale, Rgba color) {
    const Glyph glyph = glyph_for(character);
    if (!glyph.supported || character == ' ') {
        return;
    }
    const f32 u = static_cast<f32>(glyph.x) / static_cast<f32>(kFontAtlasWidth);
    const f32 v = 0.0F;
    const f32 u_width = static_cast<f32>(kGlyphWidth) / static_cast<f32>(kFontAtlasWidth);
    const f32 v_height = static_cast<f32>(kGlyphHeight) / static_cast<f32>(kFontAtlasHeight);
    const Rect rect{position.x,
                    position.y,
                    static_cast<f32>(kGlyphWidth) * scale,
                    static_cast<f32>(kGlyphHeight) * scale};
    push_quad({rect.x, rect.y},
              {rect.right(), rect.bottom()},
              {u, v},
              {u + u_width, v + v_height},
              color);
}

void UiBatch::add_text(Vec2 position, std::string_view text, f32 scale, Rgba color) {
    if (scale <= 0.0F) {
        return;
    }
    f32 cursor_x = position.x;
    f32 cursor_y = position.y;
    for (const char character : text) {
        if (character == '\n') {
            cursor_x = position.x;
            cursor_y += kLineHeight * scale;
            continue;
        }
        push_glyph({cursor_x, cursor_y}, character, scale, color);
        cursor_x += static_cast<f32>(kGlyphAdvance) * scale;
    }
}

void UiBatch::add_text_centered(Vec2 center, std::string_view text, f32 scale, Rgba color) {
    const Vec2 size = measure_text(text, scale);
    add_text({center.x - (size.x * 0.5F), center.y - (size.y * 0.5F)}, text, scale, color);
}

void UiBatch::add_text_right(Vec2 right_baseline, std::string_view text, f32 scale, Rgba color) {
    const Vec2 size = measure_text(text, scale);
    add_text({right_baseline.x - size.x, right_baseline.y}, text, scale, color);
}

void UiBatch::add_text_shadow(Vec2 position, std::string_view text, f32 scale, Rgba color, Rgba shadow_color) {
    add_text({position.x + scale, position.y + scale}, text, scale, shadow_color);
    add_text(position, text, scale, color);
}

auto UiBatch::measure_text(std::string_view text, f32 scale) -> Vec2 {
    if (scale <= 0.0F || text.empty()) {
        return {};
    }
    f32 longest = 0.0F;
    f32 current = 0.0F;
    u32 lines = 1;
    for (const char character : text) {
        if (character == '\n') {
            longest = std::max(longest, current);
            current = 0.0F;
            ++lines;
        } else {
            current += static_cast<f32>(kGlyphAdvance) * scale;
        }
    }
    longest = std::max(longest, current);
    if (longest > 0.0F) {
        longest -= scale;
    }
    return {longest, static_cast<f32>(lines) * kLineHeight * scale};
}

auto UiBatch::vertices() const noexcept -> const std::vector<UiVertex>& {
    return vertices_;
}

auto UiBatch::quad_count() const noexcept -> usize {
    return quad_count_;
}

auto UiBatch::empty() const noexcept -> bool {
    return quad_count_ == 0U;
}

auto format_time(f32 seconds) -> std::string {
    const f32 safe = std::isfinite(seconds) ? std::max(seconds, 0.0F) : 0.0F;
    const u32 total_minutes = static_cast<u32>(safe / 60.0F);
    const f32 remaining = safe - (static_cast<f32>(total_minutes) * 60.0F);
    std::ostringstream stream;
    stream << std::setfill('0') << std::setw(2) << total_minutes << ':' << std::setw(4) << std::fixed
           << std::setprecision(1) << remaining;
    return stream.str();
}

auto digit_count(u32 value) noexcept -> u32 {
    u32 count = 1;
    while (value >= 10U) {
        value /= 10U;
        ++count;
    }
    return count;
}

}  // namespace dk
