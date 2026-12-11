#pragma once

#include "domkrat3d/core/types.hpp"

namespace dk {

class FixedClock {
  public:
    struct Advance {
        u32 steps{0};
        f32 alpha{0.0F};
        f32 elapsed{0.0F};
        bool clamped{false};
    };

    explicit FixedClock(f32 step_seconds = 1.0F / 60.0F, u32 max_steps = 5) noexcept;

    [[nodiscard]] auto advance(f32 real_delta_seconds) noexcept -> Advance;
    void reset() noexcept;

    [[nodiscard]] auto step_seconds() const noexcept -> f32 {
        return step_;
    }
    [[nodiscard]] auto elapsed_seconds() const noexcept -> f32 {
        return elapsed_;
    }
    [[nodiscard]] auto max_steps() const noexcept -> u32 {
        return max_steps_;
    }

  private:
    f32 step_;
    u32 max_steps_;
    f32 accumulator_{0.0F};
    f32 elapsed_{0.0F};
};

}  // namespace dk
