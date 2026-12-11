#pragma once

#include "domkrat3d/core/types.hpp"

namespace dk {

class Random {
  public:
    explicit Random(u64 seed = 0x853C49E6748FEA9BULL, u64 sequence = 0xDA3E39CB94B95BDBULL) noexcept;

    [[nodiscard]] auto next_u32() noexcept -> u32;
    [[nodiscard]] auto next_float() noexcept -> f32;
    [[nodiscard]] auto range(f32 low, f32 high) noexcept -> f32;
    [[nodiscard]] auto range_int(i32 low, i32 high) noexcept -> i32;
    [[nodiscard]] auto chance(f32 probability) noexcept -> bool;
    void reset(u64 seed, u64 sequence = 0xDA3E39CB94B95BDBULL) noexcept;

    [[nodiscard]] auto state() const noexcept -> u64 {
        return state_;
    }

  private:
    u64 state_{0};
    u64 increment_{1};
};

[[nodiscard]] auto hash_unit(u32 value) noexcept -> f32;
[[nodiscard]] auto value_noise(f32 position, u32 seed) noexcept -> f32;

}  // namespace dk
