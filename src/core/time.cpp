#include <cmath>

#include "domkrat3d/core/time.hpp"

namespace dk {

FixedClock::FixedClock(f32 step_seconds, u32 max_steps) noexcept
    : step_(step_seconds > 1.0e-4F ? step_seconds : (1.0F / 60.0F))
    , max_steps_(max_steps > 0U ? max_steps : 1U) {}

auto FixedClock::advance(f32 real_delta_seconds) noexcept -> Advance {
    Advance result{};
    result.elapsed = elapsed_;

    if (!std::isfinite(real_delta_seconds) || real_delta_seconds <= 0.0F) {
        result.alpha = step_ > 0.0F ? accumulator_ / step_ : 0.0F;
        return result;
    }

    const f32 delta = real_delta_seconds > 0.25F ? 0.25F : real_delta_seconds;
    accumulator_ += delta;

    while (accumulator_ >= step_ && result.steps < max_steps_) {
        accumulator_ -= step_;
        elapsed_ += step_;
        ++result.steps;
    }

    if (accumulator_ >= step_) {
        accumulator_ = std::fmod(accumulator_, step_);
        result.clamped = true;
    }

    result.alpha = accumulator_ / step_;
    result.elapsed = elapsed_;
    return result;
}

void FixedClock::reset() noexcept {
    accumulator_ = 0.0F;
    elapsed_ = 0.0F;
}

}  // namespace dk
