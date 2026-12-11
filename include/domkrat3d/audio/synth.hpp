#pragma once

#include "domkrat3d/audio/audio.hpp"

namespace dk {

enum class SfxKind : u8 {
    Jump = 0,
    Land,
    Collect,
    Click,
    Dash,
    Climb,
    Win,
    Lose,
    Count
};

[[nodiscard]] auto make_sfx(SfxKind kind, u32 sample_rate = 44100U) -> AudioClipPtr;
[[nodiscard]] auto make_music_track(u32 seed, u32 sample_rate = 22050U) -> AudioClipPtr;

}  // namespace dk
