#pragma once

#include <array>

#include "domkrat3d/audio/audio.hpp"

namespace dk {

class AudioMixer {
  public:
    static constexpr usize kMaxVoices = 32U;

    void play(AudioClipPtr clip, f32 volume = 1.0F, f32 pitch = 1.0F);
    void play_music(AudioClipPtr clip, f32 volume = 1.0F);
    void set_music_volume(f32 volume) noexcept;
    [[nodiscard]] auto music_volume() const noexcept -> f32 {
        return music_voice_ != nullptr ? music_voice_->volume : 0.0F;
    }
    void stop_music();
    void stop_all();

    void set_master_volume(f32 volume) noexcept;
    [[nodiscard]] auto master_volume() const noexcept -> f32 {
        return master_volume_;
    }
    [[nodiscard]] auto active_voice_count() const noexcept -> usize;

    void mix(f32* output, u32 frames, u32 output_sample_rate, u32 channels = 2U) noexcept;

  private:
    struct Voice {
        AudioClipPtr clip{};
        f64 position{0.0};
        f32 pitch{1.0F};
        f32 volume{0.0F};
        bool active{false};
        bool music{false};
    };

    [[nodiscard]] auto free_voice() noexcept -> Voice*;

    std::array<Voice, kMaxVoices> voices_{};
    Voice* music_voice_{nullptr};
    f32 master_volume_{0.8F};
};

}  // namespace dk
