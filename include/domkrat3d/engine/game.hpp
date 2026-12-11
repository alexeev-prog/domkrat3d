#pragma once

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/audio/audio.hpp"
#include "domkrat3d/assets/texture.hpp"
#include "domkrat3d/game/input.hpp"
#include "domkrat3d/render/frame.hpp"

namespace dk {

class Game {
  public:
    virtual ~Game() = default;

    virtual void on_start() = 0;
    [[nodiscard]] virtual auto mesh_library() const noexcept -> const MeshLibrary& = 0;
    virtual void update(const InputState& input, f32 delta_seconds) = 0;
    virtual void build_frame(Frame& frame) = 0;

    [[nodiscard]] virtual auto post_settings() const noexcept -> PostFxSettings {
        return {};
    }
    [[nodiscard]] virtual auto texture_overrides() const noexcept -> const TextureOverrides* {
        return nullptr;
    }
    [[nodiscard]] virtual auto wants_cursor_capture() const noexcept -> bool {
        return false;
    }
    [[nodiscard]] virtual auto wants_quit() const noexcept -> bool {
        return false;
    }
    virtual void set_audio(AudioEngine* audio) noexcept {
        static_cast<void>(audio);
    }
};

}  // namespace dk
