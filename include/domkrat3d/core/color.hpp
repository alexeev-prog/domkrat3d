#pragma once

#include "domkrat3d/core/math.hpp"

namespace dk {

struct Rgba {
    f32 r{1.0F};
    f32 g{1.0F};
    f32 b{1.0F};
    f32 a{1.0F};

    constexpr Rgba() noexcept = default;
    constexpr Rgba(f32 red, f32 green, f32 blue, f32 alpha = 1.0F) noexcept
        : r(red)
        , g(green)
        , b(blue)
        , a(alpha) {}

    [[nodiscard]] static constexpr auto from_hex(u32 hex, f32 alpha = 1.0F) noexcept -> Rgba {
        return {static_cast<f32>((hex >> 16U) & 0xFFU) / 255.0F,
                static_cast<f32>((hex >> 8U) & 0xFFU) / 255.0F,
                static_cast<f32>(hex & 0xFFU) / 255.0F,
                alpha};
    }

    [[nodiscard]] constexpr auto rgb() const noexcept -> Vec3 {
        return {r, g, b};
    }

    [[nodiscard]] auto to_rgba8() const noexcept -> u32 {
        const auto channel = [](f32 value) {
            return static_cast<u32>(saturate(value) * 255.0F + 0.5F) & 0xFFU;
        };
        return (channel(r) << 24U) | (channel(g) << 16U) | (channel(b) << 8U) | channel(a);
    }

    [[nodiscard]] constexpr auto with_alpha(f32 alpha) const noexcept -> Rgba {
        return {r, g, b, alpha};
    }
};

[[nodiscard]] constexpr auto operator*(Rgba color, f32 scalar) noexcept -> Rgba {
    return {color.r * scalar, color.g * scalar, color.b * scalar, color.a};
}

[[nodiscard]] constexpr auto operator*(Rgba a, Rgba b) noexcept -> Rgba {
    return {a.r * b.r, a.g * b.g, a.b * b.b, a.a * b.a};
}

[[nodiscard]] constexpr auto lerp(Rgba a, Rgba b, f32 t) noexcept -> Rgba {
    return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t), lerp(a.a, b.a, t)};
}

}  // namespace dk
