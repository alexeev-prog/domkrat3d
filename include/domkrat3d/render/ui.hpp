#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "domkrat3d/assets/texture.hpp"
#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/core/types.hpp"

namespace dk {

struct Rect {
    f32 x{0.0F};
    f32 y{0.0F};
    f32 width{0.0F};
    f32 height{0.0F};

    [[nodiscard]] constexpr auto right() const noexcept -> f32 {
        return x + width;
    }
    [[nodiscard]] constexpr auto bottom() const noexcept -> f32 {
        return y + height;
    }
};

struct UiVertex {
    Vec2 position{};
    Vec2 uv{};
    Rgba color{};
};

class UiBatch {
  public:
    explicit UiBatch(usize initial_quads = 512);

    void clear() noexcept;
    void reserve(usize quad_count);
    void add_quad(const Rect& rect, const Rect& uv_rect, Rgba color);
    void add_quad(const Rect& rect, Rgba color);
    void add_rect(const Rect& rect, Rgba color);
    void add_text(Vec2 position, std::string_view text, f32 scale, Rgba color);
    void add_text_centered(Vec2 center, std::string_view text, f32 scale, Rgba color);
    void add_text_right(Vec2 right_baseline, std::string_view text, f32 scale, Rgba color);
    void add_text_shadow(Vec2 position, std::string_view text, f32 scale, Rgba color, Rgba shadow_color);

    [[nodiscard]] static auto measure_text(std::string_view text, f32 scale) -> Vec2;
    [[nodiscard]] auto vertices() const noexcept -> const std::vector<UiVertex>&;
    [[nodiscard]] auto quad_count() const noexcept -> usize;
    [[nodiscard]] auto empty() const noexcept -> bool;

  private:
    void push_quad(Vec2 min, Vec2 max, Vec2 uv_min, Vec2 uv_max, Rgba color);
    void push_glyph(Vec2 position, char character, f32 scale, Rgba color);

    std::vector<UiVertex> vertices_;
    usize quad_count_{0};
};

[[nodiscard]] auto format_time(f32 seconds) -> std::string;
[[nodiscard]] auto digit_count(u32 value) noexcept -> u32;

}  // namespace dk
