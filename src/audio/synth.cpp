#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "domkrat3d/audio/synth.hpp"
#include "domkrat3d/core/random.hpp"

namespace dk {

namespace {

constexpr f32 kTwoPi = 6.28318530717958647692F;

auto oscillator(f32 phase, u32 shape) noexcept -> f32 {
    switch (shape % 3U) {
        case 0U:
            return std::sin(phase * kTwoPi);
        case 1U:
            return phase < 0.5F ? 1.0F : -1.0F;
        default:
            return (phase * 2.0F) - 1.0F;
    }
}

auto envelope(f32 time, f32 duration, f32 attack, f32 release) noexcept -> f32 {
    if (time < 0.0F || time > duration) {
        return 0.0F;  // GCOVR_EXCL_LINE
    }
    const f32 attack_gain = attack <= 0.0F ? 1.0F : clamp(time / attack, 0.0F, 1.0F);
    const f32 release_start = std::max(duration - release, 0.0F);
    const f32 release_gain =
        time <= release_start || release <= 0.0F ? 1.0F : clamp((duration - time) / release, 0.0F, 1.0F);
    return attack_gain * release_gain;
}

auto append_tone(std::vector<f32>& output,
                 u32 sample_rate,
                 f32 start,
                 f32 duration,
                 f32 frequency_start,
                 f32 frequency_end,
                 f32 volume,
                 u32 shape) -> void {
    const auto first = static_cast<usize>(std::max(start, 0.0F) * static_cast<f32>(sample_rate));
    const auto count = static_cast<usize>(duration * static_cast<f32>(sample_rate));
    f32 phase = 0.0F;
    for (usize index = 0; index < count; ++index) {
        const f32 time = static_cast<f32>(index) / static_cast<f32>(sample_rate);
        const f32 blend = duration > 0.0F ? time / duration : 1.0F;
        const f32 frequency = lerp(frequency_start, frequency_end, blend);
        phase = std::fmod(phase + (frequency / static_cast<f32>(sample_rate)), 1.0F);
        const usize target = first + index;
        if (target < output.size()) {
            output[target] += oscillator(phase, shape) * volume * envelope(time, duration, 0.004F, duration * 0.7F);
        }
    }
}

auto append_noise(std::vector<f32>& output, u32 sample_rate, f32 start, f32 duration, f32 volume, u32 seed)
    -> void {
    Random random(seed | 1U);
    const auto first = static_cast<usize>(std::max(start, 0.0F) * static_cast<f32>(sample_rate));
    const auto count = static_cast<usize>(duration * static_cast<f32>(sample_rate));
    for (usize index = 0; index < count; ++index) {
        const f32 time = static_cast<f32>(index) / static_cast<f32>(sample_rate);
        const f32 gain = envelope(time, duration, 0.002F, duration * 0.9F);
        const usize target = first + index;
        if (target < output.size()) {
            output[target] += ((random.next_float() * 2.0F) - 1.0F) * volume * gain;
        }
    }
}

}  // namespace

auto make_sfx(SfxKind kind, u32 sample_rate) -> AudioClipPtr {
    if (sample_rate == 0U) {
        return nullptr;
    }
    auto make = [sample_rate](f32 seconds) {
        return std::vector<f32>(static_cast<usize>(seconds * static_cast<f32>(sample_rate)), 0.0F);
    };
    switch (kind) {
        case SfxKind::Jump: {
            auto samples = make(0.16F);
            append_tone(samples, sample_rate, 0.0F, 0.16F, 430.0F, 820.0F, 0.24F, 1U);
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Land: {
            auto samples = make(0.12F);
            append_noise(samples, sample_rate, 0.0F, 0.12F, 0.28F, 17U);
            append_tone(samples, sample_rate, 0.0F, 0.10F, 160.0F, 90.0F, 0.18F, 0U);
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Collect: {
            auto samples = make(0.34F);
            append_tone(samples, sample_rate, 0.0F, 0.20F, 880.0F, 880.0F, 0.22F, 0U);
            append_tone(samples, sample_rate, 0.08F, 0.24F, 1320.0F, 1320.0F, 0.18F, 0U);
            append_tone(samples, sample_rate, 0.18F, 0.14F, 1760.0F, 1760.0F, 0.12F, 0U);
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Click: {
            auto samples = make(0.055F);
            append_tone(samples, sample_rate, 0.0F, 0.05F, 720.0F, 660.0F, 0.12F, 1U);
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Dash: {
            auto samples = make(0.22F);
            append_noise(samples, sample_rate, 0.0F, 0.22F, 0.22F, 29U);
            append_tone(samples, sample_rate, 0.0F, 0.18F, 260.0F, 520.0F, 0.10F, 2U);
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Climb: {
            auto samples = make(0.07F);
            append_noise(samples, sample_rate, 0.0F, 0.06F, 0.12F, 41U);
            append_tone(samples, sample_rate, 0.0F, 0.06F, 190.0F, 210.0F, 0.08F, 1U);
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Win: {
            auto samples = make(0.80F);
            const std::array<f32, 4> notes{523.25F, 659.25F, 783.99F, 1046.5F};
            for (usize index = 0; index < notes.size(); ++index) {
                append_tone(samples,
                            sample_rate,
                            static_cast<f32>(index) * 0.16F,
                            0.30F,
                            notes[index],
                            notes[index],
                            0.20F,
                            0U);
            }
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Lose: {
            auto samples = make(0.85F);
            const std::array<f32, 4> notes{392.0F, 329.63F, 261.63F, 196.0F};
            for (usize index = 0; index < notes.size(); ++index) {
                append_tone(samples,
                            sample_rate,
                            static_cast<f32>(index) * 0.18F,
                            0.34F,
                            notes[index],
                            notes[index],
                            0.20F,
                            2U);
            }
            return make_audio_clip(std::move(samples), sample_rate);
        }
        case SfxKind::Count:
            break;
    }
    return nullptr;
}

auto make_music_track(u32 seed, u32 sample_rate) -> AudioClipPtr {
    if (sample_rate == 0U) {
        return nullptr;
    }
    constexpr f32 tempo = 104.0F;
    constexpr u32 steps = 32U;
    const f32 step_duration = 60.0F / tempo * 0.5F;
    const auto total = static_cast<usize>((static_cast<f32>(steps) * step_duration) * static_cast<f32>(sample_rate));
    std::vector<f32> samples(total, 0.0F);
    Random random(seed);
    const std::array<i32, 5> scale{0, 3, 5, 7, 10};
    const std::array<f32, 4> roots{130.81F, 146.83F, 174.61F, 196.0F};
    i32 lead_note = 7;

    for (u32 step = 0; step < steps; ++step) {
        const f32 start = static_cast<f32>(step) * step_duration;
        if ((step % 4U) == 0U) {
            const f32 root = roots[(step / 8U) % roots.size()];
            append_tone(samples, sample_rate, start, step_duration * 2.0F, root * 0.5F, root * 0.5F, 0.12F, 2U);
        }
        if ((step % 2U) == 0U || random.chance(0.45F)) {
            const i32 jump = random.range_int(-1, 1);
            lead_note = std::clamp(lead_note + jump, 0, 14);
            const i32 degree = scale[static_cast<usize>(lead_note) % scale.size()];
            const i32 octave = lead_note / static_cast<i32>(scale.size());
            const f32 frequency =
                roots[0] * std::pow(2.0F, static_cast<f32>(degree + (octave * 12)) / 12.0F) * 2.0F;
            append_tone(samples, sample_rate, start, step_duration * 0.85F, frequency, frequency, 0.10F, 1U);
        }
        append_noise(samples, sample_rate, start, 0.025F, (step % 4U) == 0U ? 0.06F : 0.03F, seed + step * 31U);
    }
    return make_audio_clip(std::move(samples), sample_rate);
}

}  // namespace dk
