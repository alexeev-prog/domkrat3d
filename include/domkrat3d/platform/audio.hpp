#pragma once

#include <memory>

#include "domkrat3d/audio/audio.hpp"

namespace dk {

[[nodiscard]] auto create_audio_engine(bool headless) -> std::unique_ptr<AudioEngine>;

}  // namespace dk
