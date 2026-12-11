#pragma once

#include <cstddef>
#include <cstdint>

namespace dk {

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using f32 = float;
using f64 = double;
using usize = std::size_t;

inline constexpr f32 kPi = 3.14159265358979323846F;
inline constexpr f32 kTau = 6.28318530717958647692F;
inline constexpr f32 kEpsilon = 1.0e-6F;
inline constexpr f32 kHalfPi = 1.57079632679489661923F;

[[nodiscard]] constexpr auto radians(f32 value) noexcept -> f32 {
    return value * (kPi / 180.0F);
}

[[nodiscard]] constexpr auto degrees(f32 value) noexcept -> f32 {
    return value * (180.0F / kPi);
}

[[nodiscard]] constexpr auto clamp(f32 value, f32 low, f32 high) noexcept -> f32 {
    return value < low ? low : (value > high ? high : value);
}

[[nodiscard]] constexpr auto clamp(u32 value, u32 low, u32 high) noexcept -> u32 {
    return value < low ? low : (value > high ? high : value);
}

[[nodiscard]] constexpr auto saturate(f32 value) noexcept -> f32 {
    return clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] constexpr auto lerp(f32 a, f32 b, f32 t) noexcept -> f32 {
    return a + ((b - a) * t);
}

[[nodiscard]] constexpr auto smoothstep(f32 edge0, f32 edge1, f32 value) noexcept -> f32 {
    const f32 t = saturate((value - edge0) / (edge1 - edge0));
    return t * t * (3.0F - (2.0F * t));
}

[[nodiscard]] constexpr auto approx_equal(f32 a, f32 b, f32 epsilon = 1.0e-5F) noexcept -> bool {
    const f32 delta = a > b ? a - b : b - a;
    return delta <= epsilon;
}

[[nodiscard]] constexpr auto sign_of(f32 value) noexcept -> f32 {
    return value < 0.0F ? -1.0F : 1.0F;
}

}  // namespace dk
