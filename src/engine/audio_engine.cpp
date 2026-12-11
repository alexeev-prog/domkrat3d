#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "domkrat3d/audio/mixer.hpp"
#include "domkrat3d/platform/audio.hpp"

#if defined(DOMKRAT3D_HAS_ALSA)
#include <alsa/asoundlib.h>
#endif

namespace dk {

namespace {

#if defined(DOMKRAT3D_HAS_ALSA)

constexpr u32 kOutputRate = 48000U;
constexpr u32 kOutputChannels = 2U;
constexpr u32 kPeriodFrames = 1024U;

class AlsaAudioEngine final : public AudioEngine {
  public:
    ~AlsaAudioEngine() override {
        stop();
    }

    void start() override {
        if (running_) {
            return;
        }
        int result = snd_pcm_open(&pcm_, "default", SND_PCM_STREAM_PLAYBACK, 0);
        if (result < 0) {
            pcm_ = nullptr;
            return;
        }
        result = snd_pcm_set_params(pcm_,
                                    SND_PCM_FORMAT_S16_LE,
                                    SND_PCM_ACCESS_RW_INTERLEAVED,
                                    kOutputChannels,
                                    kOutputRate,
                                    1,
                                    100000);
        if (result < 0) {
            snd_pcm_close(pcm_);
            pcm_ = nullptr;
            return;
        }
        running_ = true;
        thread_ = std::thread(&AlsaAudioEngine::audio_loop, this);
    }

    void stop() override {
        running_ = false;
        if (thread_.joinable()) {
            thread_.join();
        }
        if (pcm_ != nullptr) {
            snd_pcm_drain(pcm_);
            snd_pcm_close(pcm_);
            pcm_ = nullptr;
        }
    }

    void play(AudioClipPtr clip, f32 volume, f32 pitch) override {
        std::lock_guard<std::mutex> lock(mutex_);
        mixer_.play(std::move(clip), volume, pitch);
    }

    void play_music(AudioClipPtr clip, f32 volume) override {
        std::lock_guard<std::mutex> lock(mutex_);
        mixer_.play_music(std::move(clip), volume);
    }

    void set_music_volume(f32 volume) override {
        std::lock_guard<std::mutex> lock(mutex_);
        mixer_.set_music_volume(volume);
    }

    void stop_music() override {
        std::lock_guard<std::mutex> lock(mutex_);
        mixer_.stop_music();
    }

    void set_master_volume(f32 volume) override {
        std::lock_guard<std::mutex> lock(mutex_);
        mixer_.set_master_volume(volume);
    }

    [[nodiscard]] auto master_volume() const noexcept -> f32 override {
        return mixer_.master_volume();
    }

    [[nodiscard]] auto available() const noexcept -> bool override {
        return pcm_ != nullptr;
    }

  private:
    void audio_loop() {
        std::vector<f32> mix(kPeriodFrames * kOutputChannels, 0.0F);
        std::vector<std::int16_t> pcm(kPeriodFrames * kOutputChannels, 0);
        while (running_) {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                mixer_.mix(mix.data(), kPeriodFrames, kOutputRate, kOutputChannels);
            }
            for (usize index = 0; index < mix.size(); ++index) {
                pcm[index] = static_cast<std::int16_t>(clamp(mix[index], -1.0F, 1.0F) * 32767.0F);
            }
            usize written = 0;
            while (running_ && written < kPeriodFrames) {
                const snd_pcm_sframes_t result = snd_pcm_writei(
                    pcm_, pcm.data() + (written * kOutputChannels), kPeriodFrames - written);
                if (result == -EPIPE) {
                    snd_pcm_prepare(pcm_);
                    continue;
                }
                if (result < 0) {
                    running_ = false;
                    break;
                }
                written += static_cast<usize>(result);
            }
        }
    }

    AudioMixer mixer_{};
    mutable std::mutex mutex_{};
    snd_pcm_t* pcm_{nullptr};
    std::atomic<bool> running_{false};
    std::thread thread_{};
};

#endif

}  // namespace

auto create_audio_engine(bool headless) -> std::unique_ptr<AudioEngine> {
    if (headless) {
        return create_null_audio();
    }
#if defined(DOMKRAT3D_HAS_ALSA)
    return std::make_unique<AlsaAudioEngine>();
#else
    return create_null_audio();
#endif
}

}  // namespace dk
