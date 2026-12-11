#pragma once

#include "domkrat3d/assets/mesh.hpp"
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
};

}  // namespace dk
