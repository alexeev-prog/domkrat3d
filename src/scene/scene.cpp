#include <cmath>
#include <utility>

#include "domkrat3d/scene/scene.hpp"

namespace dk {

namespace {

auto fail(std::string* error, std::string message) -> bool {
    if (error != nullptr) {
        *error = std::move(message);
    }
    return false;
}

auto finite(Vec3 value) noexcept -> bool {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

auto finite(Rgba value) noexcept -> bool {
    return std::isfinite(value.r) && std::isfinite(value.g) && std::isfinite(value.b) && std::isfinite(value.a);
}

}  // namespace

void Scene::clear() noexcept {
    instances.clear();
    light_count = 0;
}

auto Scene::add_instance(const Instance& instance) -> usize {
    instances.push_back(instance);
    return instances.size() - 1U;
}

auto Scene::add_point_light(const PointLight& light) noexcept -> bool {
    if (light_count >= kMaxPointLights) {
        return false;
    }
    lights[light_count] = light;
    ++light_count;
    return true;
}

auto Scene::validate(const MeshLibrary& library, std::string* error) const -> bool {
    if (!finite(camera.position) || !finite(camera.target) || !finite(camera.up)) {
        return fail(error, "camera contains non-finite values");
    }
    if (distance_squared(camera.position, camera.target) < 1.0e-8F) {
        return fail(error, "camera position and target coincide");
    }
    if (!std::isfinite(camera.fov_y_degrees) || camera.fov_y_degrees <= 1.0F || camera.fov_y_degrees >= 179.0F) {
        return fail(error, "camera fov must be between 1 and 179 degrees");
    }
    if (!std::isfinite(camera.near_plane) || !std::isfinite(camera.far_plane) ||
        camera.near_plane <= 0.0F || camera.far_plane <= camera.near_plane) {
        return fail(error, "camera clip planes are invalid");
    }
    if (!std::isfinite(camera.roll_degrees)) {
        return fail(error, "camera roll is not finite");
    }
    if (!finite(fog.color) || !std::isfinite(fog.start) || !std::isfinite(fog.end) || fog.start < 0.0F ||
        fog.end <= fog.start) {
        return fail(error, "fog range is invalid");
    }
    if (!finite(sky_zenith)) {
        return fail(error, "sky zenith colour is invalid");
    }
    if (!finite(sun.direction) || !finite(sun.color) || !std::isfinite(sun.intensity) || sun.intensity < 0.0F) {
        return fail(error, "sun light is invalid");
    }
    if (length_squared(sun.direction) < 1.0e-8F) {
        return fail(error, "sun direction is zero");
    }
    if (light_count > kMaxPointLights) {
        return fail(error, "too many point lights");
    }
    for (u32 index = 0; index < light_count; ++index) {
        const PointLight& light = lights[index];
        if (!finite(light.position) || !finite(light.color) || !std::isfinite(light.intensity) ||
            !std::isfinite(light.radius) || light.radius <= 0.0F || light.intensity < 0.0F) {
            return fail(error, "point light " + std::to_string(index) + " is invalid");
        }
    }

    for (const Instance& instance : instances) {
        if (!library.contains(instance.mesh)) {
            return fail(error, "instance references an unknown mesh");
        }
        const Transform& transform = instance.transform;
        if (!finite(transform.position) || !std::isfinite(transform.rotation.x) ||
            !std::isfinite(transform.rotation.y) || !std::isfinite(transform.rotation.z) ||
            !std::isfinite(transform.rotation.w) || !finite(transform.scale)) {
            return fail(error, "instance transform contains non-finite values");
        }
        if (transform.scale.x <= 0.0F || transform.scale.y <= 0.0F || transform.scale.z <= 0.0F) {
            return fail(error, "instance scale must be positive");
        }
        if (!finite(instance.material.tint) || !std::isfinite(instance.material.emissive) ||
            !std::isfinite(instance.material.uv_scale) || instance.material.uv_scale <= 0.0F) {
            return fail(error, "instance material is invalid");
        }
    }

    if (error != nullptr) {
        error->clear();
    }
    return true;
}

}  // namespace dk
