#include <algorithm>
#include <cmath>

#include "domkrat3d/audio/mixer.hpp"

namespace dk {

void AudioMixer::play(AudioClipPtr clip, f32 volume, f32 pitch) {
    if (!clip || !clip->valid()) {
        return;
    }
    Voice* voice = free_voice();
    if (voice == nullptr) {
        return;  // GCOVR_EXCL_LINE
    }
    voice->clip = std::move(clip);
    voice->position = 0.0;
    voice->pitch = clamp(pitch, 0.25F, 4.0F);
    voice->volume = clamp(volume, 0.0F, 1.0F);
    voice->active = true;
    voice->music = false;
}

void AudioMixer::play_music(AudioClipPtr clip, f32 volume) {
    if (!clip || !clip->valid()) {
        return;
    }
    if (music_voice_ == nullptr) {
        for (Voice& voice : voices_) {
            if (!voice.active && !voice.music) {
                music_voice_ = &voice;
                break;
            }
        }
    }
    if (music_voice_ == nullptr) {
        for (Voice& voice : voices_) {
            if (voice.active && !voice.music) {
                music_voice_ = &voice;
                break;
            }
        }
    }
    if (music_voice_ == nullptr) {
        return;  // GCOVR_EXCL_LINE
    }
    music_voice_->clip = std::move(clip);
    music_voice_->position = 0.0;
    music_voice_->pitch = 1.0F;
    music_voice_->volume = clamp(volume, 0.0F, 1.0F);
    music_voice_->active = true;
    music_voice_->music = true;
}

void AudioMixer::set_music_volume(f32 volume) noexcept {
    if (music_voice_ != nullptr) {
        music_voice_->volume = clamp(volume, 0.0F, 1.0F);
    }
}

void AudioMixer::stop_music() {
    if (music_voice_ != nullptr) {
        music_voice_->active = false;
        music_voice_->music = false;
        music_voice_->clip.reset();
        music_voice_ = nullptr;
    }
}

void AudioMixer::stop_all() {
    for (Voice& voice : voices_) {
        voice.active = false;
        voice.clip.reset();
        voice.music = false;
    }
    music_voice_ = nullptr;
}

void AudioMixer::set_master_volume(f32 volume) noexcept {
    master_volume_ = clamp(volume, 0.0F, 1.0F);
}

auto AudioMixer::active_voice_count() const noexcept -> usize {
    usize count = 0;
    for (const Voice& voice : voices_) {
        if (voice.active) {
            ++count;
        }
    }
    return count;
}

auto AudioMixer::free_voice() noexcept -> Voice* {
    for (Voice& voice : voices_) {
        if (!voice.active && !voice.music) {
            return &voice;
        }
    }
    for (Voice& voice : voices_) {
        if (voice.active && !voice.music) {
            return &voice;
        }
    }
    return nullptr;  // GCOVR_EXCL_LINE
}

void AudioMixer::mix(f32* output, u32 frames, u32 output_sample_rate, u32 channels) noexcept {
    if (output == nullptr || frames == 0U || channels == 0U || output_sample_rate == 0U) {
        return;
    }
    for (u32 frame = 0; frame < frames; ++frame) {
        f32 mix = 0.0F;
        for (Voice& voice : voices_) {
            if (!voice.active || !voice.clip) {
                continue;
            }
            const auto& samples = voice.clip->samples;
            if (voice.position >= static_cast<f64>(samples.size())) {
                if (voice.music) {
                    voice.position = std::fmod(voice.position, static_cast<f64>(samples.size()));
                } else {
                    voice.active = false;  // GCOVR_EXCL_LINE
                    voice.clip.reset();  // GCOVR_EXCL_LINE
                    continue;  // GCOVR_EXCL_LINE
                }
            }
            const auto index = static_cast<usize>(voice.position);
            const auto next = index + 1U < samples.size() ? index + 1U : (voice.music ? 0U : index);
            const f32 fraction = static_cast<f32>(voice.position - static_cast<f64>(index));
            const f32 sample = lerp(samples[index], samples[next], fraction);
            mix += sample * voice.volume;
            const f64 step = (static_cast<f64>(voice.clip->sample_rate) / static_cast<f64>(output_sample_rate)) *
                             static_cast<f64>(voice.pitch);
            voice.position += step;
            if (!voice.music && voice.position >= static_cast<f64>(samples.size())) {
                voice.active = false;
                voice.clip.reset();
            }
        }
        mix = clamp(mix * master_volume_, -1.0F, 1.0F);
        output[frame * channels] = mix;
        if (channels > 1U) {
            output[frame * channels + 1U] = mix;
        }
        for (u32 channel = 2U; channel < channels; ++channel) {
            output[frame * channels + channel] = 0.0F;
        }
    }
}

}  // namespace dk
