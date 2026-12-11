#pragma once

#include <array>
#include <cmath>

#include "domkrat3d/core/types.hpp"

namespace dk {

struct Vec2 {
    f32 x{0.0F};
    f32 y{0.0F};

    constexpr Vec2() noexcept = default;
    constexpr Vec2(f32 x_value, f32 y_value) noexcept
        : x(x_value)
        , y(y_value) {}
};

[[nodiscard]] constexpr auto operator+(Vec2 a, Vec2 b) noexcept -> Vec2 {
    return {a.x + b.x, a.y + b.y};
}
[[nodiscard]] constexpr auto operator-(Vec2 a, Vec2 b) noexcept -> Vec2 {
    return {a.x - b.x, a.y - b.y};
}
[[nodiscard]] constexpr auto operator-(Vec2 value) noexcept -> Vec2 {
    return {-value.x, -value.y};
}
[[nodiscard]] constexpr auto operator*(Vec2 value, f32 scalar) noexcept -> Vec2 {
    return {value.x * scalar, value.y * scalar};
}
[[nodiscard]] constexpr auto operator*(f32 scalar, Vec2 value) noexcept -> Vec2 {
    return value * scalar;
}
[[nodiscard]] constexpr auto operator/(Vec2 value, f32 scalar) noexcept -> Vec2 {
    return {value.x / scalar, value.y / scalar};
}
[[nodiscard]] constexpr auto operator==(Vec2 a, Vec2 b) noexcept -> bool {
    return a.x == b.x && a.y == b.y;
}

[[nodiscard]] constexpr auto dot(Vec2 a, Vec2 b) noexcept -> f32 {
    return (a.x * b.x) + (a.y * b.y);
}
[[nodiscard]] constexpr auto length_squared(Vec2 value) noexcept -> f32 {
    return dot(value, value);
}
[[nodiscard]] inline auto length(Vec2 value) noexcept -> f32 {
    return std::sqrt(length_squared(value));
}
[[nodiscard]] inline auto normalized(Vec2 value) noexcept -> Vec2 {
    const f32 len = length(value);
    return len > kEpsilon ? value / len : Vec2{};
}
[[nodiscard]] constexpr auto lerp(Vec2 a, Vec2 b, f32 t) noexcept -> Vec2 {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)};
}

struct Vec3 {
    f32 x{0.0F};
    f32 y{0.0F};
    f32 z{0.0F};

    constexpr Vec3() noexcept = default;
    constexpr Vec3(f32 x_value, f32 y_value, f32 z_value) noexcept
        : x(x_value)
        , y(y_value)
        , z(z_value) {}
};

[[nodiscard]] constexpr auto operator+(Vec3 a, Vec3 b) noexcept -> Vec3 {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
[[nodiscard]] constexpr auto operator-(Vec3 a, Vec3 b) noexcept -> Vec3 {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] constexpr auto operator-(Vec3 value) noexcept -> Vec3 {
    return {-value.x, -value.y, -value.z};
}
[[nodiscard]] constexpr auto operator*(Vec3 value, f32 scalar) noexcept -> Vec3 {
    return {value.x * scalar, value.y * scalar, value.z * scalar};
}
[[nodiscard]] constexpr auto operator*(f32 scalar, Vec3 value) noexcept -> Vec3 {
    return value * scalar;
}
[[nodiscard]] constexpr auto operator*(Vec3 a, Vec3 b) noexcept -> Vec3 {
    return {a.x * b.x, a.y * b.y, a.z * b.z};
}
[[nodiscard]] constexpr auto operator/(Vec3 value, f32 scalar) noexcept -> Vec3 {
    return {value.x / scalar, value.y / scalar, value.z / scalar};
}
constexpr auto operator+=(Vec3& a, Vec3 b) noexcept -> Vec3& {
    a = a + b;
    return a;
}
constexpr auto operator-=(Vec3& a, Vec3 b) noexcept -> Vec3& {
    a = a - b;
    return a;
}
[[nodiscard]] constexpr auto operator==(Vec3 a, Vec3 b) noexcept -> bool {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

[[nodiscard]] constexpr auto dot(Vec3 a, Vec3 b) noexcept -> f32 {
    return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
}
[[nodiscard]] constexpr auto cross(Vec3 a, Vec3 b) noexcept -> Vec3 {
    return {(a.y * b.z) - (a.z * b.y), (a.z * b.x) - (a.x * b.z), (a.x * b.y) - (a.y * b.x)};
}
[[nodiscard]] constexpr auto length_squared(Vec3 value) noexcept -> f32 {
    return dot(value, value);
}
[[nodiscard]] inline auto length(Vec3 value) noexcept -> f32 {
    return std::sqrt(length_squared(value));
}
[[nodiscard]] inline auto distance(Vec3 a, Vec3 b) noexcept -> f32 {
    return length(a - b);
}
[[nodiscard]] constexpr auto distance_squared(Vec3 a, Vec3 b) noexcept -> f32 {
    return length_squared(a - b);
}
[[nodiscard]] inline auto normalized(Vec3 value) noexcept -> Vec3 {
    const f32 len = length(value);
    return len > kEpsilon ? value / len : Vec3{};
}
[[nodiscard]] constexpr auto lerp(Vec3 a, Vec3 b, f32 t) noexcept -> Vec3 {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t)};
}
[[nodiscard]] constexpr auto min(Vec3 a, Vec3 b) noexcept -> Vec3 {
    return {a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z};
}
[[nodiscard]] constexpr auto max(Vec3 a, Vec3 b) noexcept -> Vec3 {
    return {a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z};
}
[[nodiscard]] constexpr auto component(Vec3 value, usize index) noexcept -> f32 {
    return index == 0 ? value.x : (index == 1 ? value.y : value.z);
}

struct Vec4 {
    f32 x{0.0F};
    f32 y{0.0F};
    f32 z{0.0F};
    f32 w{0.0F};

    constexpr Vec4() noexcept = default;
    constexpr Vec4(f32 x_value, f32 y_value, f32 z_value, f32 w_value) noexcept
        : x(x_value)
        , y(y_value)
        , z(z_value)
        , w(w_value) {}
    constexpr Vec4(Vec3 value, f32 w_value) noexcept
        : x(value.x)
        , y(value.y)
        , z(value.z)
        , w(w_value) {}

    [[nodiscard]] constexpr auto xyz() const noexcept -> Vec3 {
        return {x, y, z};
    }
};

[[nodiscard]] constexpr auto operator+(Vec4 a, Vec4 b) noexcept -> Vec4 {
    return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
}
[[nodiscard]] constexpr auto operator-(Vec4 a, Vec4 b) noexcept -> Vec4 {
    return {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
}
[[nodiscard]] constexpr auto operator*(Vec4 value, f32 scalar) noexcept -> Vec4 {
    return {value.x * scalar, value.y * scalar, value.z * scalar, value.w * scalar};
}
[[nodiscard]] constexpr auto operator==(Vec4 a, Vec4 b) noexcept -> bool {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
[[nodiscard]] constexpr auto dot(Vec4 a, Vec4 b) noexcept -> f32 {
    return (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
}

struct Quat {
    f32 x{0.0F};
    f32 y{0.0F};
    f32 z{0.0F};
    f32 w{1.0F};

    constexpr Quat() noexcept = default;
    constexpr Quat(f32 x_value, f32 y_value, f32 z_value, f32 w_value) noexcept
        : x(x_value)
        , y(y_value)
        , z(z_value)
        , w(w_value) {}
};

[[nodiscard]] constexpr auto operator*(Quat a, Quat b) noexcept -> Quat {
    return {(a.w * b.x) + (a.x * b.w) + (a.y * b.z) - (a.z * b.y),
            (a.w * b.y) - (a.x * b.z) + (a.y * b.w) + (a.z * b.x),
            (a.w * b.z) + (a.x * b.y) - (a.y * b.x) + (a.z * b.w),
            (a.w * b.w) - (a.x * b.x) - (a.y * b.y) - (a.z * b.z)};
}

[[nodiscard]] inline auto from_axis_angle(Vec3 axis, f32 angle_radians) noexcept -> Quat {
    const Vec3 unit = normalized(axis);
    const f32 half = angle_radians * 0.5F;
    const f32 sine = std::sin(half);
    return {unit.x * sine, unit.y * sine, unit.z * sine, std::cos(half)};
}

[[nodiscard]] inline auto from_euler(f32 x_radians, f32 y_radians, f32 z_radians) noexcept -> Quat {
    return from_axis_angle({0.0F, 0.0F, 1.0F}, z_radians) *
           from_axis_angle({0.0F, 1.0F, 0.0F}, y_radians) * from_axis_angle({1.0F, 0.0F, 0.0F}, x_radians);
}

[[nodiscard]] constexpr auto conjugate(Quat value) noexcept -> Quat {
    return {-value.x, -value.y, -value.z, value.w};
}

[[nodiscard]] inline auto length(Quat value) noexcept -> f32 {
    return std::sqrt((value.x * value.x) + (value.y * value.y) + (value.z * value.z) + (value.w * value.w));
}

[[nodiscard]] inline auto normalized(Quat value) noexcept -> Quat {
    const f32 len = length(value);
    if (len <= kEpsilon) {
        return {};
    }
    const f32 inv = 1.0F / len;
    return {value.x * inv, value.y * inv, value.z * inv, value.w * inv};
}

[[nodiscard]] inline auto rotate(Quat rotation, Vec3 value) noexcept -> Vec3 {
    const Vec3 axis{rotation.x, rotation.y, rotation.z};
    const Vec3 t = cross(axis, value) * 2.0F;
    return value + (t * rotation.w) + cross(axis, t);
}

[[nodiscard]] inline auto slerp(Quat a, Quat b, f32 t) noexcept -> Quat {
    f32 cosine = (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
    Quat target = b;
    if (cosine < 0.0F) {
        cosine = -cosine;
        target = {-b.x, -b.y, -b.z, -b.w};
    }
    if (cosine > 0.9995F) {
        return normalized(Quat{lerp(a.x, target.x, t),
                               lerp(a.y, target.y, t),
                               lerp(a.z, target.z, t),
                               lerp(a.w, target.w, t)});
    }
    const f32 theta = std::acos(clamp(cosine, -1.0F, 1.0F));
    const f32 sine = std::sin(theta);
    const f32 wa = std::sin((1.0F - t) * theta) / sine;
    const f32 wb = std::sin(t * theta) / sine;
    return {(a.x * wa) + (target.x * wb),
            (a.y * wa) + (target.y * wb),
            (a.z * wa) + (target.z * wb),
            (a.w * wa) + (target.w * wb)};
}

struct Mat4 {
    std::array<f32, 16> m{};

    constexpr Mat4() noexcept = default;

    [[nodiscard]] constexpr auto at(usize column, usize row) const noexcept -> f32 {
        return m[(column * 4) + row];
    }
    constexpr void set(usize column, usize row, f32 value) noexcept {
        m[(column * 4) + row] = value;
    }

    [[nodiscard]] static constexpr auto identity() noexcept -> Mat4 {
        Mat4 result{};
        result.m[0] = 1.0F;
        result.m[5] = 1.0F;
        result.m[10] = 1.0F;
        result.m[15] = 1.0F;
        return result;
    }

    [[nodiscard]] static constexpr auto translation(Vec3 offset) noexcept -> Mat4 {
        Mat4 result = identity();
        result.m[12] = offset.x;
        result.m[13] = offset.y;
        result.m[14] = offset.z;
        return result;
    }

    [[nodiscard]] static constexpr auto scaling(Vec3 factor) noexcept -> Mat4 {
        Mat4 result{};
        result.m[0] = factor.x;
        result.m[5] = factor.y;
        result.m[10] = factor.z;
        result.m[15] = 1.0F;
        return result;
    }

    [[nodiscard]] static inline auto rotation_x(f32 angle_radians) noexcept -> Mat4 {
        Mat4 result = identity();
        const f32 c = std::cos(angle_radians);
        const f32 s = std::sin(angle_radians);
        result.m[5] = c;
        result.m[6] = s;
        result.m[9] = -s;
        result.m[10] = c;
        return result;
    }

    [[nodiscard]] static inline auto rotation_y(f32 angle_radians) noexcept -> Mat4 {
        Mat4 result = identity();
        const f32 c = std::cos(angle_radians);
        const f32 s = std::sin(angle_radians);
        result.m[0] = c;
        result.m[2] = -s;
        result.m[8] = s;
        result.m[10] = c;
        return result;
    }

    [[nodiscard]] static inline auto rotation_z(f32 angle_radians) noexcept -> Mat4 {
        Mat4 result = identity();
        const f32 c = std::cos(angle_radians);
        const f32 s = std::sin(angle_radians);
        result.m[0] = c;
        result.m[1] = s;
        result.m[4] = -s;
        result.m[5] = c;
        return result;
    }

    [[nodiscard]] static inline auto from_quat(Quat rotation) noexcept -> Mat4 {
        const Quat q = normalized(rotation);
        const f32 xx = q.x * q.x;
        const f32 yy = q.y * q.y;
        const f32 zz = q.z * q.z;
        const f32 xy = q.x * q.y;
        const f32 xz = q.x * q.z;
        const f32 yz = q.y * q.z;
        const f32 wx = q.w * q.x;
        const f32 wy = q.w * q.y;
        const f32 wz = q.w * q.z;

        Mat4 result = identity();
        result.m[0] = 1.0F - (2.0F * (yy + zz));
        result.m[1] = 2.0F * (xy + wz);
        result.m[2] = 2.0F * (xz - wy);
        result.m[4] = 2.0F * (xy - wz);
        result.m[5] = 1.0F - (2.0F * (xx + zz));
        result.m[6] = 2.0F * (yz + wx);
        result.m[8] = 2.0F * (xz + wy);
        result.m[9] = 2.0F * (yz - wx);
        result.m[10] = 1.0F - (2.0F * (xx + yy));
        return result;
    }

    [[nodiscard]] static inline auto look_at(Vec3 eye, Vec3 center, Vec3 up) noexcept -> Mat4 {
        Vec3 forward = normalized(center - eye);
        if (length_squared(forward) < kEpsilon) {
            forward = {0.0F, 0.0F, -1.0F};
        }
        Vec3 right = normalized(cross(forward, up));
        if (length_squared(right) < kEpsilon) {
            right = normalized(cross(forward, {0.0F, 0.0F, 1.0F}));
            if (length_squared(right) < kEpsilon) {
                right = {1.0F, 0.0F, 0.0F};
            }
        }
        const Vec3 camera_up = cross(right, forward);

        Mat4 result = identity();
        result.m[0] = right.x;
        result.m[1] = camera_up.x;
        result.m[2] = -forward.x;
        result.m[4] = right.y;
        result.m[5] = camera_up.y;
        result.m[6] = -forward.y;
        result.m[8] = right.z;
        result.m[9] = camera_up.z;
        result.m[10] = -forward.z;
        result.m[12] = -dot(right, eye);
        result.m[13] = -dot(camera_up, eye);
        result.m[14] = dot(forward, eye);
        return result;
    }

    [[nodiscard]] inline static auto perspective(f32 fov_y_radians, f32 aspect, f32 near_plane, f32 far_plane)
        -> Mat4 {
        const f32 f = 1.0F / std::tan(fov_y_radians * 0.5F);
        Mat4 result{};
        result.m[0] = f / aspect;
        result.m[5] = -f;
        result.m[10] = far_plane / (near_plane - far_plane);
        result.m[11] = -1.0F;
        result.m[14] = (far_plane * near_plane) / (near_plane - far_plane);
        return result;
    }

    [[nodiscard]] inline static auto orthographic(f32 left,
                                                  f32 right,
                                                  f32 bottom,
                                                  f32 top,
                                                  f32 near_plane,
                                                  f32 far_plane) -> Mat4 {
        Mat4 result = identity();
        result.m[0] = 2.0F / (right - left);
        result.m[5] = 2.0F / (top - bottom);
        result.m[10] = 1.0F / (near_plane - far_plane);
        result.m[12] = -(right + left) / (right - left);
        result.m[13] = -(top + bottom) / (top - bottom);
        result.m[14] = near_plane / (near_plane - far_plane);
        return result;
    }

    [[nodiscard]] constexpr auto operator*(const Mat4& other) const noexcept -> Mat4 {
        Mat4 result{};
        for (usize column = 0; column < 4; ++column) {
            for (usize row = 0; row < 4; ++row) {
                f32 sum = 0.0F;
                for (usize k = 0; k < 4; ++k) {
                    sum += at(k, row) * other.at(column, k);
                }
                result.set(column, row, sum);
            }
        }
        return result;
    }

    [[nodiscard]] constexpr auto operator*(Vec4 value) const noexcept -> Vec4 {
        return {m[0] * value.x + m[4] * value.y + m[8] * value.z + m[12] * value.w,
                m[1] * value.x + m[5] * value.y + m[9] * value.z + m[13] * value.w,
                m[2] * value.x + m[6] * value.y + m[10] * value.z + m[14] * value.w,
                m[3] * value.x + m[7] * value.y + m[11] * value.z + m[15] * value.w};
    }

    [[nodiscard]] constexpr auto transform_point(Vec3 point) const noexcept -> Vec3 {
        const Vec4 result = *this * Vec4{point, 1.0F};
        return {result.x, result.y, result.z};
    }

    [[nodiscard]] constexpr auto transform_direction(Vec3 direction) const noexcept -> Vec3 {
        const Vec4 result = *this * Vec4{direction, 0.0F};
        return {result.x, result.y, result.z};
    }

    [[nodiscard]] constexpr auto transposed() const noexcept -> Mat4 {
        Mat4 result{};
        for (usize column = 0; column < 4; ++column) {
            for (usize row = 0; row < 4; ++row) {
                result.set(row, column, at(column, row));
            }
        }
        return result;
    }

    [[nodiscard]] constexpr auto operator==(const Mat4& other) const noexcept -> bool {
        for (usize index = 0; index < 16; ++index) {
            if (m[index] != other.m[index]) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] inline auto determinant() const noexcept -> f32 {
        return m[0] * (m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] +
                       m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10]) -
               m[4] * (m[1] * m[10] * m[15] - m[1] * m[11] * m[14] - m[9] * m[2] * m[15] +
                       m[9] * m[3] * m[14] + m[13] * m[2] * m[11] - m[13] * m[3] * m[10]) +
               m[8] * (m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] +
                       m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6]) -
               m[12] * (m[1] * m[6] * m[11] - m[1] * m[7] * m[10] - m[5] * m[2] * m[11] +
                        m[5] * m[3] * m[10] + m[9] * m[2] * m[7] - m[9] * m[3] * m[6]);
    }

    [[nodiscard]] inline auto inverse() const noexcept -> Mat4 {
        const f32* v = m.data();
        std::array<f32, 16> inv{};

        inv[0] = v[5] * v[10] * v[15] - v[5] * v[11] * v[14] - v[9] * v[6] * v[15] +
                 v[9] * v[7] * v[14] + v[13] * v[6] * v[11] - v[13] * v[7] * v[10];
        inv[4] = -v[4] * v[10] * v[15] + v[4] * v[11] * v[14] + v[8] * v[6] * v[15] -
                 v[8] * v[7] * v[14] - v[12] * v[6] * v[11] + v[12] * v[7] * v[10];
        inv[8] = v[4] * v[9] * v[15] - v[4] * v[11] * v[13] - v[8] * v[5] * v[15] +
                 v[8] * v[7] * v[13] + v[12] * v[5] * v[11] - v[12] * v[7] * v[9];
        inv[12] = -v[4] * v[9] * v[14] + v[4] * v[10] * v[13] + v[8] * v[5] * v[14] -
                  v[8] * v[6] * v[13] - v[12] * v[5] * v[10] + v[12] * v[6] * v[9];
        inv[1] = -v[1] * v[10] * v[15] + v[1] * v[11] * v[14] + v[9] * v[2] * v[15] -
                 v[9] * v[3] * v[14] - v[13] * v[2] * v[11] + v[13] * v[3] * v[10];
        inv[5] = v[0] * v[10] * v[15] - v[0] * v[11] * v[14] - v[8] * v[2] * v[15] +
                 v[8] * v[3] * v[14] + v[12] * v[2] * v[11] - v[12] * v[3] * v[10];
        inv[9] = -v[0] * v[9] * v[15] + v[0] * v[11] * v[13] + v[8] * v[1] * v[15] -
                 v[8] * v[3] * v[13] - v[12] * v[1] * v[11] + v[12] * v[3] * v[9];
        inv[13] = v[0] * v[9] * v[14] - v[0] * v[10] * v[13] - v[8] * v[1] * v[14] +
                  v[8] * v[2] * v[13] + v[12] * v[1] * v[10] - v[12] * v[2] * v[9];
        inv[2] = v[1] * v[6] * v[15] - v[1] * v[7] * v[14] - v[5] * v[2] * v[15] +
                 v[5] * v[3] * v[14] + v[13] * v[2] * v[7] - v[13] * v[3] * v[6];
        inv[6] = -v[0] * v[6] * v[15] + v[0] * v[7] * v[14] + v[4] * v[2] * v[15] -
                 v[4] * v[3] * v[14] - v[12] * v[2] * v[7] + v[12] * v[3] * v[6];
        inv[10] = v[0] * v[5] * v[15] - v[0] * v[7] * v[13] - v[4] * v[1] * v[15] +
                  v[4] * v[3] * v[13] + v[12] * v[1] * v[7] - v[12] * v[3] * v[5];
        inv[14] = -v[0] * v[5] * v[14] + v[0] * v[6] * v[13] + v[4] * v[1] * v[14] -
                  v[4] * v[2] * v[13] - v[12] * v[1] * v[6] + v[12] * v[2] * v[5];
        inv[3] = -v[1] * v[6] * v[11] + v[1] * v[7] * v[10] + v[5] * v[2] * v[11] -
                 v[5] * v[3] * v[10] - v[9] * v[2] * v[7] + v[9] * v[3] * v[6];
        inv[7] = v[0] * v[6] * v[11] - v[0] * v[7] * v[10] - v[4] * v[2] * v[11] +
                 v[4] * v[3] * v[10] + v[8] * v[2] * v[7] - v[8] * v[3] * v[6];
        inv[11] = -v[0] * v[5] * v[11] + v[0] * v[7] * v[9] + v[4] * v[1] * v[11] -
                  v[4] * v[3] * v[9] - v[8] * v[1] * v[7] + v[8] * v[3] * v[5];
        inv[15] = v[0] * v[5] * v[10] - v[0] * v[6] * v[9] - v[4] * v[1] * v[10] +
                  v[4] * v[2] * v[9] + v[8] * v[1] * v[6] - v[8] * v[2] * v[5];

        const f32 det = v[0] * inv[0] + v[1] * inv[4] + v[2] * inv[8] + v[3] * inv[12];
        if (std::abs(det) < 1.0e-12F) {
            return identity();
        }
        const f32 inv_det = 1.0F / det;
        Mat4 result{};
        for (usize i = 0; i < 16; ++i) {
            result.m[i] = inv[i] * inv_det;
        }
        return result;
    }
};

struct Transform {
    Vec3 position{0.0F, 0.0F, 0.0F};
    Quat rotation{};
    Vec3 scale{1.0F, 1.0F, 1.0F};

    [[nodiscard]] auto matrix() const noexcept -> Mat4 {
        return Mat4::translation(position) * Mat4::from_quat(rotation) * Mat4::scaling(scale);
    }

    [[nodiscard]] static constexpr auto from_position(Vec3 position_value) noexcept -> Transform {
        Transform result{};
        result.position = position_value;
        return result;
    }
};

}  // namespace dk
