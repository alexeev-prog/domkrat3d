#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "domkrat3d/audio/audio.hpp"
#include "domkrat3d/audio/mixer.hpp"
#include "domkrat3d/audio/synth.hpp"
#include "domkrat3d/audio/wav.hpp"
#include "support/test_framework.hpp"

using namespace dk;

namespace {

auto make_wav(u16 channels, u16 bits, u32 rate, const std::vector<u8>& payload) -> std::string {
    std::string data;
    auto append_u16 = [&data](u16 value) {
        data.push_back(static_cast<char>(value & 0xFFU));
        data.push_back(static_cast<char>((value >> 8U) & 0xFFU));
    };
    auto append_u32 = [&data](u32 value) {
        data.push_back(static_cast<char>(value & 0xFFU));
        data.push_back(static_cast<char>((value >> 8U) & 0xFFU));
        data.push_back(static_cast<char>((value >> 16U) & 0xFFU));
        data.push_back(static_cast<char>((value >> 24U) & 0xFFU));
    };
    data += "RIFF";
    append_u32(static_cast<u32>(36U + payload.size()));
    data += "WAVEfmt ";
    append_u32(16U);
    append_u16(1U);
    append_u16(channels);
    append_u32(rate);
    append_u32(rate * channels * (bits / 8U));
    append_u16(static_cast<u16>(channels * (bits / 8U)));
    append_u16(bits);
    data += "data";
    append_u32(static_cast<u32>(payload.size()));
    data.append(reinterpret_cast<const char*>(payload.data()), payload.size());
    return data;
}

class CountingAudio final : public AudioEngine {
  public:
    void start() override {
        started = true;
    }
    void stop() override {
        stopped = true;
    }
    void play(AudioClipPtr clip, f32 volume, f32 pitch) override {
        static_cast<void>(clip);
        ++sounds;
        last_volume = volume;
        last_pitch = pitch;
    }
    void play_music(AudioClipPtr clip, f32 volume) override {
        static_cast<void>(clip);
        ++music;
        last_volume = volume;
    }
    void set_music_volume(f32 volume) override {
        music_volume = volume;
        ++music_volume_changes;
    }
    void stop_music() override {
        ++music_stops;
    }
    void set_master_volume(f32 volume) override {
        master = volume;
    }
    [[nodiscard]] auto master_volume() const noexcept -> f32 override {
        return master;
    }
    [[nodiscard]] auto available() const noexcept -> bool override {
        return true;
    }

    bool started{false};
    bool stopped{false};
    u32 sounds{0};
    u32 music{0};
    u32 music_stops{0};
    u32 music_volume_changes{0};
    f32 master{0.8F};
    f32 last_volume{0.0F};
    f32 last_pitch{1.0F};
    f32 music_volume{0.0F};
};

}  // namespace

DK_TEST_CASE(audio_clip_and_synth) {
    DK_REQUIRE(!AudioClip{}.valid());
    AudioClip silent;
    silent.samples = {0.0F};
    silent.sample_rate = 0U;
    DK_REQUIRE(!silent.valid());
    DK_REQUIRE_EQ(silent.duration_seconds(), 0.0F);
    silent.sample_rate = 48000U;
    DK_REQUIRE(silent.valid());
    DK_REQUIRE_NEAR(silent.duration_seconds(), 1.0 / 48000.0, 1.0e-7);

    const AudioClipPtr clamped = make_audio_clip({2.0F, -2.0F, std::numeric_limits<f32>::quiet_NaN()}, 44100U);
    DK_REQUIRE(clamped);
    DK_REQUIRE_EQ(clamped->samples[0], 1.0F);
    DK_REQUIRE_EQ(clamped->samples[1], -1.0F);
    DK_REQUIRE_EQ(clamped->samples[2], 0.0F);
    DK_REQUIRE(!make_audio_clip({}, 44100U));
    DK_REQUIRE(!make_audio_clip({0.0F}, 0U));

    for (u32 index = 0; index < static_cast<u32>(SfxKind::Count); ++index) {
        const AudioClipPtr clip = make_sfx(static_cast<SfxKind>(index));
        DK_REQUIRE(clip);
        DK_REQUIRE(clip->valid());
        DK_REQUIRE(!clip->samples.empty());
        bool audible = false;
        for (f32 sample : clip->samples) {
            DK_REQUIRE(std::isfinite(sample));
            DK_REQUIRE(sample >= -1.0F && sample <= 1.0F);
            audible = audible || std::abs(sample) > 0.001F;
        }
        DK_REQUIRE(audible);
    }
    DK_REQUIRE(!make_sfx(SfxKind::Count));
    DK_REQUIRE(!make_sfx(SfxKind::Jump, 0U));

    const AudioClipPtr music = make_music_track(7U);
    DK_REQUIRE(music);
    DK_REQUIRE(music->valid());
    DK_REQUIRE(music->duration_seconds() > 3.0F);
    const AudioClipPtr same = make_music_track(7U);
    DK_REQUIRE(same);
    DK_REQUIRE_EQ(same->samples.size(), music->samples.size());
    DK_REQUIRE_EQ(same->samples[1000], music->samples[1000]);
    DK_REQUIRE(!make_music_track(7U, 0U));
}

DK_TEST_CASE(audio_mixer) {
    AudioMixer mixer;
    DK_REQUIRE_EQ(mixer.active_voice_count(), 0U);
    std::vector<f32> output(64U * 2U, 0.0F);
    mixer.mix(output.data(), 64U, 48000U, 2U);
    DK_REQUIRE_EQ(output[0], 0.0F);

    AudioClipPtr clip = make_audio_clip(std::vector<f32>(4410U, 0.25F), 44100U);
    mixer.play(clip, 0.5F, 1.0F);
    DK_REQUIRE_EQ(mixer.active_voice_count(), 1U);
    mixer.mix(output.data(), 64U, 48000U, 2U);
    DK_REQUIRE(output[0] > 0.0F);
    DK_REQUIRE_EQ(output[0], output[1]);
    mixer.set_master_volume(0.0F);
    DK_REQUIRE_EQ(mixer.master_volume(), 0.0F);
    std::fill(output.begin(), output.end(), 1.0F);
    mixer.mix(output.data(), 64U, 48000U, 1U);
    DK_REQUIRE_EQ(output[0], 0.0F);
    mixer.set_master_volume(1.0F);

    mixer.play(nullptr);
    mixer.play(AudioClipPtr{});
    mixer.play_music(nullptr);
    mixer.play_music(AudioClipPtr{});
    mixer.play(clip, 1.0F, 100.0F);
    mixer.play(clip, 1.0F, 0.01F);
    DK_REQUIRE(mixer.active_voice_count() >= 2U);

    mixer.play_music(clip, 0.3F);
    DK_REQUIRE(mixer.active_voice_count() >= 3U);
    DK_REQUIRE_NEAR(mixer.music_volume(), 0.3F, 1.0e-6);
    mixer.set_music_volume(2.0F);
    DK_REQUIRE_NEAR(mixer.music_volume(), 1.0F, 1.0e-6);
    mixer.set_music_volume(-1.0F);
    DK_REQUIRE_NEAR(mixer.music_volume(), 0.0F, 1.0e-6);
    std::vector<f32> music_output(4096U * 2U, 0.0F);
    for (u32 block = 0; block < 8U; ++block) {
        mixer.mix(music_output.data(), 4096U, 48000U, 2U);
    }
    DK_REQUIRE(mixer.active_voice_count() >= 1U);
    mixer.stop_music();
    DK_REQUIRE_NEAR(mixer.music_volume(), 0.0F, 1.0e-6);
    mixer.stop_all();
    DK_REQUIRE_EQ(mixer.active_voice_count(), 0U);
    AudioClipPtr short_clip = make_audio_clip({0.5F, 0.4F, 0.3F, 0.2F}, 48000U);
    mixer.play(short_clip, 1.0F, 1.0F);
    mixer.mix(output.data(), 64U, 48000U, 2U);
    DK_REQUIRE_EQ(mixer.active_voice_count(), 0U);
    mixer.mix(output.data(), 64U, 48000U, 2U);
    DK_REQUIRE_EQ(output[0], 0.0F);

    for (u32 index = 0; index < AudioMixer::kMaxVoices + 4U; ++index) {
        mixer.play(clip, 0.1F, 1.0F);
    }
    DK_REQUIRE(mixer.active_voice_count() <= AudioMixer::kMaxVoices);
    mixer.stop_all();

    AudioMixer full;
    for (u32 index = 0; index < AudioMixer::kMaxVoices; ++index) {
        full.play(clip, 0.1F, 1.0F);
    }
    full.play_music(clip, 0.2F);
    DK_REQUIRE(full.active_voice_count() > 0U);
    full.stop_all();

    std::vector<f32> four(16U * 4U, 0.0F);
    mixer.play(clip, 1.0F, 1.0F);
    mixer.mix(four.data(), 16U, 48000U, 4U);
    DK_REQUIRE_EQ(four[2], 0.0F);
    mixer.mix(nullptr, 16U, 48000U, 2U);
    mixer.mix(output.data(), 0U, 48000U, 2U);
    mixer.mix(output.data(), 16U, 0U, 2U);

    AudioMixer ending;
    const AudioClipPtr tiny = make_audio_clip({0.5F, 0.25F}, 48000U);
    ending.play(tiny, 1.0F, 1.0F);
    std::vector<f32> ending_output(256U * 2U, 0.0F);
    ending.mix(ending_output.data(), 256U, 48000U, 2U);
    DK_REQUIRE_EQ(ending.active_voice_count(), 0U);
}

DK_TEST_CASE(audio_null_engine) {
    auto engine = create_null_audio();
    DK_REQUIRE(engine);
    DK_REQUIRE(!engine->available());
    engine->start();
    engine->play(make_sfx(SfxKind::Click), 1.0F, 1.0F);
    engine->play_music(make_music_track(1U), 0.5F);
    engine->set_music_volume(0.3F);
    engine->stop_music();
    engine->set_master_volume(0.4F);
    DK_REQUIRE_NEAR(engine->master_volume(), 0.4, 1.0e-6);
    engine->stop();

    CountingAudio counting;
    counting.start();
    DK_REQUIRE(counting.started);
    counting.set_master_volume(0.6F);
    DK_REQUIRE_NEAR(counting.master_volume(), 0.6, 1.0e-6);
    counting.stop();
    DK_REQUIRE(counting.stopped);
}

DK_TEST_CASE(audio_wav_loader) {
    std::string error = "set";
    const std::string mono = make_wav(1U, 16U, 44100U, {0x00U, 0x00U, 0xFFU, 0x7FU, 0x00U, 0x80U});
    const AudioClipPtr mono_clip = load_wav(mono, &error);
    DK_REQUIRE(mono_clip);
    DK_REQUIRE(error.empty());
    DK_REQUIRE_EQ(mono_clip->sample_rate, 44100U);
    DK_REQUIRE_EQ(mono_clip->samples.size(), 3U);
    DK_REQUIRE_NEAR(mono_clip->samples[1], 1.0, 1.0e-4);
    DK_REQUIRE_NEAR(mono_clip->samples[2], -1.0, 1.0e-4);

    const std::string stereo = make_wav(2U, 16U, 22050U, {0x00U, 0x00U, 0xFFU, 0x7FU,
                                                          0xFFU, 0x7FU, 0x00U, 0x00U});
    const AudioClipPtr stereo_clip = load_wav(stereo, &error);
    DK_REQUIRE(stereo_clip);
    DK_REQUIRE_EQ(stereo_clip->samples.size(), 2U);
    DK_REQUIRE_NEAR(stereo_clip->samples[0], 0.5, 1.0e-4);

    const std::string eight = make_wav(1U, 8U, 8000U, {128U, 255U, 0U});
    const AudioClipPtr eight_clip = load_wav(eight, &error);
    DK_REQUIRE(eight_clip);
    DK_REQUIRE_NEAR(eight_clip->samples[0], 0.0, 1.0e-6);
    DK_REQUIRE_NEAR(eight_clip->samples[1], 127.0 / 128.0, 1.0e-4);

    error = "set";
    DK_REQUIRE(!load_wav("", &error));
    DK_REQUIRE(!error.empty());
    DK_REQUIRE(!load_wav("RIFFxxxxWAVE", &error));
    std::string wrong_header(44U, 'x');
    DK_REQUIRE(!load_wav(wrong_header, &error));
    std::string truncated = make_wav(1U, 16U, 8000U, {0U, 0U});
    truncated[16] = static_cast<char>(0xFF);
    truncated[17] = static_cast<char>(0xFF);
    truncated[18] = static_cast<char>(0xFF);
    truncated[19] = static_cast<char>(0xFF);
    DK_REQUIRE(!load_wav(truncated, &error));
    DK_REQUIRE(!load_wav(make_wav(1U, 12U, 8000U, {0U, 0U}), &error));
    DK_REQUIRE(!load_wav(make_wav(0U, 16U, 8000U, {0U, 0U}), &error));
    DK_REQUIRE(!load_wav(make_wav(1U, 16U, 0U, {0U, 0U}), &error));
    DK_REQUIRE(!load_wav(make_wav(1U, 16U, 8000U, {}), &error));

    const auto temp = std::filesystem::temp_directory_path() / "domkrat3d-test-audio.wav";
    {
        std::ofstream out(temp, std::ios::binary);
        out.write(mono.data(), static_cast<std::streamsize>(mono.size()));
    }
    DK_REQUIRE(load_wav_file(temp, &error));
    std::filesystem::remove(temp);
    DK_REQUIRE(!load_wav_file("/definitely/missing/audio.wav", &error));
}
