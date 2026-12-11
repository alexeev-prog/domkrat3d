#pragma once

#include <array>
#include <string>
#include <vector>

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/assets/texture.hpp"
#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/scene/camera.hpp"
#include "domkrat3d/scene/material.hpp"

namespace dk {

inline constexpr usize kMaxPointLights = 8;

struct Fog {
    Rgba color{0.78F, 0.48F, 0.39F, 1.0F};
    f32 start{16.0F};
    f32 end{58.0F};
};

struct DirectionalLight {
    Vec3 direction{-0.45F, -0.82F, -0.35F};
    Rgba color{1.0F, 0.78F, 0.58F, 1.0F};
    f32 intensity{1.05F};
};

struct PointLight {
    Vec3 position{};
    Rgba color{1.0F, 1.0F, 1.0F, 1.0F};
    f32 intensity{1.0F};
    f32 radius{6.0F};
};

struct Instance {
    MeshId mesh{kInvalidMesh};
    Transform transform{};
    Material material{};
};

struct Scene {
    Camera camera{};
    Fog fog{};
    Rgba sky_zenith{0.16F, 0.10F, 0.29F, 1.0F};
    DirectionalLight sun{};
    std::array<PointLight, kMaxPointLights> lights{};
    u32 light_count{0};
    std::vector<Instance> instances;

    void clear() noexcept;
    auto add_instance(const Instance& instance) -> usize;
    [[nodiscard]] auto add_point_light(const PointLight& light) noexcept -> bool;
    [[nodiscard]] auto validate(const MeshLibrary& library, std::string* error = nullptr) const -> bool;
};

}  // namespace dk
