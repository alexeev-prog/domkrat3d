#pragma once

#include <array>
#include <cmath>
#include <limits>
#include <optional>

#include "domkrat3d/core/math.hpp"

namespace dk {

struct Ray {
    Vec3 origin{};
    Vec3 direction{0.0F, 0.0F, -1.0F};

    [[nodiscard]] constexpr auto at(f32 distance_along) const noexcept -> Vec3 {
        return origin + (direction * distance_along);
    }
};

struct Plane {
    Vec3 normal{0.0F, 1.0F, 0.0F};
    f32 distance{0.0F};

    [[nodiscard]] constexpr auto signed_distance(Vec3 point) const noexcept -> f32 {
        return dot(normal, point) + distance;
    }
};

struct Sphere {
    Vec3 center{};
    f32 radius{1.0F};
};

struct Aabb {
    Vec3 min{-1.0F, -1.0F, -1.0F};
    Vec3 max{1.0F, 1.0F, 1.0F};

    [[nodiscard]] static constexpr auto from_center_extents(Vec3 center, Vec3 extents) noexcept -> Aabb {
        return {center - extents, center + extents};
    }

    [[nodiscard]] constexpr auto center() const noexcept -> Vec3 {
        return (min + max) * 0.5F;
    }
    [[nodiscard]] constexpr auto extents() const noexcept -> Vec3 {
        return (max - min) * 0.5F;
    }
    [[nodiscard]] constexpr auto contains(Vec3 point) const noexcept -> bool {
        return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y &&
               point.z >= min.z && point.z <= max.z;
    }
    [[nodiscard]] inline auto bounding_sphere() const noexcept -> Sphere {
        const Vec3 half = extents();
        return {center(), length(half)};
    }
    [[nodiscard]] constexpr auto expanded(f32 amount) const noexcept -> Aabb {
        const Vec3 padding{amount, amount, amount};
        return {min - padding, max + padding};
    }
};

struct Frustum {
    std::array<Plane, 6> planes{};

    [[nodiscard]] static inline auto from_view_projection(const Mat4& matrix) noexcept -> Frustum {
        const auto row = [&matrix](usize index) {
            return Vec4{matrix.m[index], matrix.m[4 + index], matrix.m[8 + index], matrix.m[12 + index]};
        };
        const Vec4 row0 = row(0);
        const Vec4 row1 = row(1);
        const Vec4 row2 = row(2);
        const Vec4 row3 = row(3);

        const auto make_plane = [](Vec4 values) {
            const Vec3 normal{values.x, values.y, values.z};
            const f32 len = length(normal);
            if (len <= kEpsilon) {
                return Plane{};
            }
            const f32 inv = 1.0F / len;
            return Plane{normal * inv, values.w * inv};
        };

        Frustum frustum{};
        frustum.planes[0] = make_plane(row3 + row0);
        frustum.planes[1] = make_plane(row3 - row0);
        frustum.planes[2] = make_plane(row3 + row1);
        frustum.planes[3] = make_plane(row3 - row1);
        frustum.planes[4] = make_plane(row2);
        frustum.planes[5] = make_plane(row3 - row2);
        return frustum;
    }

    [[nodiscard]] auto intersects(const Sphere& sphere) const noexcept -> bool {
        for (const Plane& plane : planes) {
            if (plane.signed_distance(sphere.center) < -sphere.radius) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] auto intersects(const Aabb& box) const noexcept -> bool {
        for (const Plane& plane : planes) {
            const Vec3 positive{plane.normal.x >= 0.0F ? box.max.x : box.min.x,
                                plane.normal.y >= 0.0F ? box.max.y : box.min.y,
                                plane.normal.z >= 0.0F ? box.max.z : box.min.z};
            if (plane.signed_distance(positive) < 0.0F) {
                return false;
            }
        }
        return true;
    }
};

[[nodiscard]] inline auto ray_sphere(const Ray& ray, const Sphere& sphere) -> std::optional<f32> {
    const Vec3 to_center = ray.origin - sphere.center;
    const f32 a = length_squared(ray.direction);
    if (a <= kEpsilon) {
        return std::nullopt;
    }
    const f32 b = 2.0F * dot(to_center, ray.direction);
    const f32 c = length_squared(to_center) - (sphere.radius * sphere.radius);
    const f32 discriminant = (b * b) - (4.0F * a * c);
    if (discriminant < 0.0F) {
        return std::nullopt;
    }
    const f32 root = std::sqrt(discriminant);
    const f32 near_t = (-b - root) / (2.0F * a);
    const f32 far_t = (-b + root) / (2.0F * a);
    if (near_t >= 0.0F) {
        return near_t;
    }
    if (far_t >= 0.0F) {
        return far_t;
    }
    return std::nullopt;
}

[[nodiscard]] inline auto ray_aabb(const Ray& ray, const Aabb& box) -> std::optional<f32> {
    f32 t_min = -std::numeric_limits<f32>::infinity();
    f32 t_max = std::numeric_limits<f32>::infinity();

    for (usize axis = 0; axis < 3; ++axis) {
        const f32 origin = component(ray.origin, axis);
        const f32 direction = component(ray.direction, axis);
        const f32 low = component(box.min, axis);
        const f32 high = component(box.max, axis);

        if (std::abs(direction) < kEpsilon) {
            if (origin < low || origin > high) {
                return std::nullopt;
            }
            continue;
        }

        f32 t1 = (low - origin) / direction;
        f32 t2 = (high - origin) / direction;
        if (t1 > t2) {
            const f32 temporary = t1;
            t1 = t2;
            t2 = temporary;
        }
        t_min = t1 > t_min ? t1 : t_min;
        t_max = t2 < t_max ? t2 : t_max;
        if (t_min > t_max) {
            return std::nullopt;
        }
    }

    if (t_max < 0.0F) {
        return std::nullopt;
    }
    return t_min >= 0.0F ? std::optional<f32>{t_min} : std::optional<f32>{t_max};
}

[[nodiscard]] inline auto ray_plane(const Ray& ray, const Plane& plane) -> std::optional<f32> {
    const f32 denominator = dot(plane.normal, ray.direction);
    if (std::abs(denominator) < kEpsilon) {
        return std::nullopt;
    }
    const f32 t = -(dot(plane.normal, ray.origin) + plane.distance) / denominator;
    return t >= 0.0F ? std::optional<f32>{t} : std::nullopt;
}

[[nodiscard]] constexpr auto closest_point(const Aabb& box, Vec3 point) noexcept -> Vec3 {
    return {clamp(point.x, box.min.x, box.max.x),
            clamp(point.y, box.min.y, box.max.y),
            clamp(point.z, box.min.z, box.max.z)};
}

[[nodiscard]] inline auto distance_to_aabb(const Aabb& box, Vec3 point) noexcept -> f32 {
    return length(point - closest_point(box, point));
}

}  // namespace dk
