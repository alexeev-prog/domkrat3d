#pragma once

#include <memory>
#include <vector>

#include "domkrat3d/core/types.hpp"

namespace dk {

struct AudioClip {
    std::vector<f32> samples;
    u32 sample_rate{44100};

    [[nodiscard]] auto valid() const noexcept -> bool;
    [[nodiscard]] auto duration_seconds() const noexcept -> f32;
};

using AudioClipPtr = std::shared_ptr<const AudioClip>;

class AudioEngine {
  public:
    virtual ~AudioEngine() = default;

    virtual void start() = 0;
    virtual void stop() = 0;
    virtual void play(AudioClipPtr clip, f32 volume = 1.0F, f32 pitch = 1.0F) = 0;
    virtual void play_music(AudioClipPtr clip, f32 volume = 1.0F) = 0;
    virtual void set_music_volume(f32 volume) = 0;
    virtual void stop_music() = 0;
    virtual void set_master_volume(f32 volume) = 0;
    [[nodiscard]] virtual auto master_volume() const noexcept -> f32 = 0;
    [[nodiscard]] virtual auto available() const noexcept -> bool = 0;
};

[[nodiscard]] auto make_audio_clip(std::vector<f32> samples, u32 sample_rate) -> AudioClipPtr;
[[nodiscard]] auto create_null_audio() -> std::unique_ptr<AudioEngine>;

}  // namespace dk
