#include <cmath>

#include "domkrat3d/core/random.hpp"

namespace dk {

namespace {
constexpr u64 kMultiplier = 6364136223846793005ULL;
}  // namespace

Random::Random(u64 seed, u64 sequence) noexcept {
    reset(seed, sequence);
}

void Random::reset(u64 seed, u64 sequence) noexcept {
    state_ = 0U;
    increment_ = (sequence << 1U) | 1U;
    static_cast<void>(next_u32());
    state_ += seed;
    static_cast<void>(next_u32());
}

auto Random::next_u32() noexcept -> u32 {
    const u64 old_state = state_;
    state_ = (old_state * kMultiplier) + increment_;
    const u32 xorshifted = static_cast<u32>(((old_state >> 18U) ^ old_state) >> 27U);
    const u32 rotation = static_cast<u32>(old_state >> 59U);
    return (xorshifted >> rotation) | (xorshifted << ((32U - rotation) & 31U));
}

auto Random::next_float() noexcept -> f32 {
    return static_cast<f32>(next_u32() >> 8U) * (1.0F / 16777216.0F);
}

auto Random::range(f32 low, f32 high) noexcept -> f32 {
    if (high <= low) {
        return low;
    }
    return low + (next_float() * (high - low));
}

auto Random::range_int(i32 low, i32 high) noexcept -> i32 {
    if (high <= low) {
        return low;
    }
    const u64 span = static_cast<u64>(static_cast<i64>(high) - static_cast<i64>(low) + 1);
    return static_cast<i32>(static_cast<i64>(low) + static_cast<i64>(next_u32()) % static_cast<i64>(span));
}

auto Random::chance(f32 probability) noexcept -> bool {
    return next_float() < saturate(probability);
}

auto hash_unit(u32 value) noexcept -> f32 {
    u32 x = value;
    x ^= x >> 16U;
    x *= 0x7FEB352DU;
    x ^= x >> 15U;
    x *= 0x846CA68BU;
    x ^= x >> 16U;
    return static_cast<f32>(x >> 8U) * (1.0F / 16777216.0F);
}

auto value_noise(f32 position, u32 seed) noexcept -> f32 {
    const f32 floored = std::floor(position);
    const auto cell = static_cast<u32>(static_cast<i32>(floored));
    const f32 fraction = position - floored;
    const f32 a = hash_unit(cell + (seed * 0x9E3779B9U));
    const f32 b = hash_unit(cell + 1U + (seed * 0x9E3779B9U));
    return lerp(a, b, smoothstep(0.0F, 1.0F, fraction));
}

}  // namespace dk
