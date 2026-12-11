#include <cmath>
#include <utility>

#include "domkrat3d/audio/audio.hpp"

namespace dk {

auto AudioClip::valid() const noexcept -> bool {
    return !samples.empty() && sample_rate > 0U;
}

auto AudioClip::duration_seconds() const noexcept -> f32 {
    if (sample_rate == 0U) {
        return 0.0F;
    }
    return static_cast<f32>(samples.size()) / static_cast<f32>(sample_rate);
}

auto make_audio_clip(std::vector<f32> samples, u32 sample_rate) -> AudioClipPtr {
    auto clip = std::make_shared<AudioClip>();
    clip->samples = std::move(samples);
    clip->sample_rate = sample_rate;
    if (!clip->valid()) {
        return nullptr;
    }
    for (f32& sample : clip->samples) {
        if (!std::isfinite(sample)) {
            sample = 0.0F;
        }
        sample = clamp(sample, -1.0F, 1.0F);
    }
    return clip;
}

namespace {

class NullAudioEngine final : public AudioEngine {
  public:
    void start() override {}
    void stop() override {}
    void play(AudioClipPtr clip, f32 volume, f32 pitch) override {
        static_cast<void>(clip);
        static_cast<void>(volume);
        static_cast<void>(pitch);
    }
    void play_music(AudioClipPtr clip, f32 volume) override {
        static_cast<void>(clip);
        static_cast<void>(volume);
    }
    void set_music_volume(f32 volume) override {
        music_volume_ = clamp(volume, 0.0F, 1.0F);
    }
    void stop_music() override {}
    void set_master_volume(f32 volume) override {
        master_volume_ = clamp(volume, 0.0F, 1.0F);
    }
    [[nodiscard]] auto master_volume() const noexcept -> f32 override {
        return master_volume_;
    }
    [[nodiscard]] auto available() const noexcept -> bool override {
        return false;
    }

  private:
    f32 master_volume_{0.8F};
    f32 music_volume_{0.0F};
};

}  // namespace

auto create_null_audio() -> std::unique_ptr<AudioEngine> {
    return std::make_unique<NullAudioEngine>();
}

}  // namespace dk
