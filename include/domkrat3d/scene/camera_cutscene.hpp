#pragma once

#include <vector>

#include "domkrat3d/core/types.hpp"
#include "domkrat3d/scene/camera.hpp"

namespace dk {

struct CameraKeyframe {
    f32 time{0.0F};
    Vec3 position{};
    Vec3 target{};
    f32 fov_y_degrees{58.0F};
};

class CameraCutscene {
  public:
    CameraCutscene() = default;
    explicit CameraCutscene(std::vector<CameraKeyframe> keyframes);

    void add(CameraKeyframe keyframe);
    void clear() noexcept;

    [[nodiscard]] auto sample(f32 time) const -> Camera;
    [[nodiscard]] auto duration() const noexcept -> f32;
    [[nodiscard]] auto empty() const noexcept -> bool;
    [[nodiscard]] auto keyframes() const noexcept -> const std::vector<CameraKeyframe>&;

  private:
    std::vector<CameraKeyframe> keyframes_;
};

}  // namespace dk
