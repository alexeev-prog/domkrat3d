#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "domkrat3d/audio/audio.hpp"

namespace dk {

[[nodiscard]] auto load_wav(std::string_view bytes, std::string* error = nullptr) -> AudioClipPtr;
[[nodiscard]] auto load_wav_file(const std::filesystem::path& path, std::string* error = nullptr) -> AudioClipPtr;

}  // namespace dk
