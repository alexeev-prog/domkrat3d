#include <algorithm>
#include <cmath>
#include <utility>

#include "domkrat3d/scene/camera_cutscene.hpp"

namespace dk {

CameraCutscene::CameraCutscene(std::vector<CameraKeyframe> keyframes)
    : keyframes_(std::move(keyframes)) {
    std::stable_sort(keyframes_.begin(), keyframes_.end(), [](const CameraKeyframe& a, const CameraKeyframe& b) {
        return a.time < b.time;
    });
}

void CameraCutscene::add(CameraKeyframe keyframe) {
    keyframes_.push_back(keyframe);
    std::stable_sort(keyframes_.begin(), keyframes_.end(), [](const CameraKeyframe& a, const CameraKeyframe& b) {
        return a.time < b.time;
    });
}

void CameraCutscene::clear() noexcept {
    keyframes_.clear();
}

auto CameraCutscene::sample(f32 time) const -> Camera {
    Camera camera{};
    camera.fov_y_degrees = 58.0F;
    camera.near_plane = 0.1F;
    camera.far_plane = 220.0F;
    if (keyframes_.empty()) {
        return camera;
    }
    const f32 safe_time = std::isfinite(time) ? std::max(time, 0.0F) : 0.0F;
    if (safe_time <= keyframes_.front().time) {
        const CameraKeyframe& first = keyframes_.front();
        camera.position = first.position;
        camera.target = first.target;
        camera.fov_y_degrees = first.fov_y_degrees;
        return camera;
    }
    if (safe_time >= keyframes_.back().time) {
        const CameraKeyframe& last = keyframes_.back();
        camera.position = last.position;
        camera.target = last.target;
        camera.fov_y_degrees = last.fov_y_degrees;
        return camera;
    }

    usize segment = keyframes_.size() - 1U;
    for (usize index = 1; index < keyframes_.size(); ++index) {
        if (safe_time <= keyframes_[index].time) {
            segment = index;
            break;
        }
    }
    const CameraKeyframe& previous = keyframes_[segment - 1U];
    const CameraKeyframe& next = keyframes_[segment];
    const f32 span = std::max(next.time - previous.time, 1.0e-4F);
    const f32 blend = smoothstep(0.0F, 1.0F, (safe_time - previous.time) / span);
    camera.position = lerp(previous.position, next.position, blend);
    camera.target = lerp(previous.target, next.target, blend);
    camera.fov_y_degrees = lerp(previous.fov_y_degrees, next.fov_y_degrees, blend);
    return camera;
}

auto CameraCutscene::duration() const noexcept -> f32 {
    return keyframes_.empty() ? 0.0F : keyframes_.back().time;
}

auto CameraCutscene::empty() const noexcept -> bool {
    return keyframes_.empty();
}

auto CameraCutscene::keyframes() const noexcept -> const std::vector<CameraKeyframe>& {
    return keyframes_;
}

}  // namespace dk
