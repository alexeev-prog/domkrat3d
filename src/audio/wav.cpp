#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "domkrat3d/audio/wav.hpp"

namespace dk {

namespace {

auto read_u16(const u8* data) noexcept -> u16 {
    return static_cast<u16>(data[0]) | (static_cast<u16>(data[1]) << 8U);
}

auto read_u32(const u8* data) noexcept -> u32 {
    return static_cast<u32>(data[0]) | (static_cast<u32>(data[1]) << 8U) | (static_cast<u32>(data[2]) << 16U) |
           (static_cast<u32>(data[3]) << 24U);
}

auto fail(std::string* error, std::string message) -> AudioClipPtr {
    if (error != nullptr) {
        *error = std::move(message);
    }
    return nullptr;
}

}  // namespace

auto load_wav(std::string_view bytes, std::string* error) -> AudioClipPtr {
    if (bytes.size() < 44U) {
        return fail(error, "wav: file is too small");
    }
    const auto* data = reinterpret_cast<const u8*>(bytes.data());
    if (std::memcmp(data, "RIFF", 4U) != 0 || std::memcmp(data + 8U, "WAVE", 4U) != 0) {
        return fail(error, "wav: missing RIFF/WAVE header");
    }

    u16 format = 0;
    u16 channels = 0;
    u16 bits = 0;
    u32 sample_rate = 0;
    const u8* sample_data = nullptr;
    usize sample_bytes = 0;

    usize offset = 12U;
    while (offset + 8U <= bytes.size()) {
        const u8* chunk = data + offset;
        const u32 chunk_size = read_u32(chunk + 4U);
        const usize payload = offset + 8U;
        if (payload + chunk_size > bytes.size()) {
            return fail(error, "wav: truncated chunk");
        }
        if (std::memcmp(chunk, "fmt ", 4U) == 0 && chunk_size >= 16U) {
            format = read_u16(data + payload);
            channels = read_u16(data + payload + 2U);
            sample_rate = read_u32(data + payload + 4U);
            bits = read_u16(data + payload + 14U);
        } else if (std::memcmp(chunk, "data", 4U) == 0) {
            sample_data = data + payload;
            sample_bytes = chunk_size;
        }
        offset = payload + chunk_size + (chunk_size % 2U);
    }

    if (format != 1U || sample_data == nullptr || channels == 0U || sample_rate == 0U ||
        (bits != 8U && bits != 16U)) {
        return fail(error, "wav: only PCM 8/16-bit is supported");
    }
    const usize bytes_per_sample = bits / 8U;
    const usize frame_bytes = bytes_per_sample * channels;
    if (frame_bytes == 0U || sample_bytes < frame_bytes) {
        return fail(error, "wav: missing sample data");
    }
    const usize frames = sample_bytes / frame_bytes;
    std::vector<f32> samples(frames, 0.0F);
    for (usize frame = 0; frame < frames; ++frame) {
        f32 mixed = 0.0F;
        for (u16 channel = 0; channel < channels; ++channel) {
            const usize index = (frame * frame_bytes) + (static_cast<usize>(channel) * bytes_per_sample);
            f32 value = 0.0F;
            if (bits == 8U) {
                value = (static_cast<f32>(sample_data[index]) - 128.0F) / 128.0F;
            } else {
                const auto raw = static_cast<i16>(read_u16(sample_data + index));
                value = static_cast<f32>(raw) / 32768.0F;
            }
            mixed += value;
        }
        samples[frame] = mixed / static_cast<f32>(channels);
    }
    if (error != nullptr) {
        error->clear();
    }
    return make_audio_clip(std::move(samples), sample_rate);
}

auto load_wav_file(const std::filesystem::path& path, std::string* error) -> AudioClipPtr {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return fail(error, "wav: cannot open " + path.string());
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return load_wav(buffer.str(), error);
}

}  // namespace dk
