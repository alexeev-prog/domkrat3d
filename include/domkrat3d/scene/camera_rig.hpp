#pragma once

#include "domkrat3d/core/math.hpp"
#include "domkrat3d/scene/camera.hpp"

namespace dk {

struct CameraRigConfig {
    f32 distance{6.2F};
    f32 min_distance{3.0F};
    f32 max_distance{10.0F};
    f32 height{2.5F};
    f32 look_height{1.15F};
    f32 look_ahead{1.2F};
    f32 min_pitch{-0.15F};
    f32 max_pitch{0.85F};
    f32 yaw_sensitivity{0.0045F};
    f32 pitch_sensitivity{0.0035F};
    f32 position_smoothing{10.0F};
    f32 fov{58.0F};
    f32 sprint_fov{68.0F};
    f32 fov_smoothing{6.0F};
    f32 trauma_decay{1.1F};
    f32 min_height{0.65F};
    f32 shake_translation{0.35F};
    f32 shake_rotation{0.06F};
    bool invert_x{false};
    bool invert_y{false};
    bool shake_enabled{true};
};

class CameraRig {
  public:
    explicit CameraRig(CameraRigConfig config = {});

    void reset(Vec3 target, f32 yaw = 0.0F) noexcept;
    void update(f32 delta_seconds,
                Vec3 target,
                Vec2 look_delta,
                bool sprint,
                bool grounded,
                Vec3 target_velocity) noexcept;
    void add_trauma(f32 amount) noexcept;
    void zoom(f32 steps) noexcept;
    void set_distance(f32 distance) noexcept;
    void set_fov(f32 fov) noexcept;
    void set_sensitivity(f32 yaw_sensitivity, f32 pitch_sensitivity) noexcept;
    void set_invert_x(bool invert) noexcept;
    void set_invert_y(bool invert) noexcept;
    void set_shake_enabled(bool enabled) noexcept;

    [[nodiscard]] auto camera() const noexcept -> const Camera& {
        return camera_;
    }
    [[nodiscard]] auto yaw() const noexcept -> f32 {
        return yaw_;
    }
    [[nodiscard]] auto pitch() const noexcept -> f32 {
        return pitch_;
    }
    [[nodiscard]] auto trauma() const noexcept -> f32 {
        return trauma_;
    }
    [[nodiscard]] auto fov() const noexcept -> f32 {
        return camera_.fov_y_degrees;
    }
    [[nodiscard]] auto distance() const noexcept -> f32 {
        return config_.distance;
    }
    [[nodiscard]] auto config() const noexcept -> const CameraRigConfig& {
        return config_;
    }

  private:
    [[nodiscard]] auto desired_offset() const noexcept -> Vec3;

    CameraRigConfig config_;
    Camera camera_{};
    Vec3 smoothed_position_{0.0F, 3.0F, 8.0F};
    Vec3 smoothed_look_ahead_{};
    f32 yaw_{0.0F};
    f32 pitch_{0.18F};
    f32 trauma_{0.0F};
    f32 shake_time_{0.0F};
    f32 target_fov_{58.0F};
};

}  // namespace dk
