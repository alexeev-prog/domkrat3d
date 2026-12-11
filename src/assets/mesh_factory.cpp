#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "domkrat3d/assets/mesh_factory.hpp"
#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/core/random.hpp"

namespace dk {

namespace {

struct QuadUv {
    Vec2 a{0.0F, 1.0F};
    Vec2 b{1.0F, 1.0F};
    Vec2 c{1.0F, 0.0F};
    Vec2 d{0.0F, 0.0F};
};

auto push_vertex(MeshData& mesh, Vec3 position, Vec3 normal, Vec2 uv, Rgba color) -> u16 {
    const auto index = static_cast<u16>(mesh.vertices.size());
    mesh.vertices.push_back({position, normal, uv, color});
    return index;
}

void push_triangle(MeshData& mesh, u16 a, u16 b, u16 c) {
    mesh.indices.push_back(a);
    mesh.indices.push_back(b);
    mesh.indices.push_back(c);
}

void add_quad(MeshData& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 normal, Rgba color, QuadUv uv = {}) {
    const u16 base = push_vertex(mesh, a, normal, uv.a, color);
    static_cast<void>(push_vertex(mesh, b, normal, uv.b, color));
    push_vertex(mesh, c, normal, uv.c, color);
    push_vertex(mesh, d, normal, uv.d, color);
    push_triangle(mesh, base, static_cast<u16>(base + 1U), static_cast<u16>(base + 2U));
    push_triangle(mesh, base, static_cast<u16>(base + 2U), static_cast<u16>(base + 3U));
}

void add_triangle(MeshData& mesh, Vec3 a, Vec3 b, Vec3 c, Rgba color, Vec2 uv_a, Vec2 uv_b, Vec2 uv_c) {
    Vec3 normal = normalized(cross(b - a, c - a));
    if (length_squared(normal) < kEpsilon) {
        normal = {0.0F, 1.0F, 0.0F};
    }
    const u16 base = push_vertex(mesh, a, normal, uv_a, color);
    push_vertex(mesh, b, normal, uv_b, color);
    push_vertex(mesh, c, normal, uv_c, color);
    push_triangle(mesh, base, static_cast<u16>(base + 1U), static_cast<u16>(base + 2U));
}

void add_triangle_with_normal(MeshData& mesh,
                              Vec3 a,
                              Vec3 b,
                              Vec3 c,
                              Vec3 normal,
                              Rgba color,
                              Vec2 uv_a = {},
                              Vec2 uv_b = {},
                              Vec2 uv_c = {}) {
    const Vec3 geometric = cross(b - a, c - a);
    if (dot(geometric, normal) < 0.0F) {
        std::swap(b, c);
        std::swap(uv_b, uv_c);
    }
    const u16 base = push_vertex(mesh, a, normal, uv_a, color);
    push_vertex(mesh, b, normal, uv_b, color);
    push_vertex(mesh, c, normal, uv_c, color);
    push_triangle(mesh, base, static_cast<u16>(base + 1U), static_cast<u16>(base + 2U));
}

void add_triangle_outward(MeshData& mesh, Vec3 a, Vec3 b, Vec3 c, Rgba color, Vec2 uv_a, Vec2 uv_b, Vec2 uv_c) {
    Vec3 normal = normalized(cross(b - a, c - a));
    const Vec3 centroid = (a + b + c) / 3.0F;
    if (dot(normal, centroid) < 0.0F) {
        std::swap(b, c);
        std::swap(uv_b, uv_c);
        normal = -normal;
    }
    if (length_squared(normal) < kEpsilon) {
        normal = {0.0F, 1.0F, 0.0F};
    }
    const u16 base = push_vertex(mesh, a, normal, uv_a, color);
    push_vertex(mesh, b, normal, uv_b, color);
    push_vertex(mesh, c, normal, uv_c, color);
    push_triangle(mesh, base, static_cast<u16>(base + 1U), static_cast<u16>(base + 2U));
}

struct Icosahedron {
    static constexpr std::array<Vec3, 12> vertices{{
        {-1.0F, 1.618034F, 0.0F},
        {1.0F, 1.618034F, 0.0F},
        {-1.0F, -1.618034F, 0.0F},
        {1.0F, -1.618034F, 0.0F},
        {0.0F, -1.0F, 1.618034F},
        {0.0F, 1.0F, 1.618034F},
        {0.0F, -1.0F, -1.618034F},
        {0.0F, 1.0F, -1.618034F},
        {1.618034F, 0.0F, -1.0F},
        {1.618034F, 0.0F, 1.0F},
        {-1.618034F, 0.0F, -1.0F},
        {-1.618034F, 0.0F, 1.0F},
    }};

    static constexpr std::array<std::array<u16, 3>, 20> faces{{
        {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
        {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
        {3, 9, 4},  {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9},
        {4, 9, 5},  {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1},
    }};
};

}  // namespace

auto make_box(Vec3 size, Rgba color) -> MeshData {
    MeshData mesh;
    const Vec3 half{std::max(size.x, 1.0e-3F) * 0.5F,
                    std::max(size.y, 1.0e-3F) * 0.5F,
                    std::max(size.z, 1.0e-3F) * 0.5F};
    const f32 x = half.x;
    const f32 y = half.y;
    const f32 z = half.z;
    const QuadUv face_uv{Vec2{0.0F, 1.0F}, Vec2{1.0F, 1.0F}, Vec2{1.0F, 0.0F}, Vec2{0.0F, 0.0F}};

    add_quad(mesh, {-x, -y, z}, {x, -y, z}, {x, y, z}, {-x, y, z}, {0, 0, 1}, color, face_uv);
    add_quad(mesh, {x, -y, -z}, {-x, -y, -z}, {-x, y, -z}, {x, y, -z}, {0, 0, -1}, color, face_uv);
    add_quad(mesh, {x, -y, z}, {x, -y, -z}, {x, y, -z}, {x, y, z}, {1, 0, 0}, color, face_uv);
    add_quad(mesh, {-x, -y, -z}, {-x, -y, z}, {-x, y, z}, {-x, y, -z}, {-1, 0, 0}, color, face_uv);
    add_quad(mesh, {-x, y, z}, {x, y, z}, {x, y, -z}, {-x, y, -z}, {0, 1, 0}, color, face_uv);
    add_quad(mesh, {-x, -y, -z}, {x, -y, -z}, {x, -y, z}, {-x, -y, z}, {0, -1, 0}, color, face_uv);
    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_plane(f32 size_x, f32 size_z, u32 subdivisions, Rgba color) -> MeshData {
    MeshData mesh;
    const u32 cells = clamp(subdivisions, 1U, 16U);
    const f32 step_x = size_x / static_cast<f32>(cells);
    const f32 step_z = size_z / static_cast<f32>(cells);
    for (u32 row = 0; row < cells; ++row) {
        for (u32 column = 0; column < cells; ++column) {
            const f32 x0 = (-size_x * 0.5F) + (static_cast<f32>(column) * step_x);
            const f32 x1 = x0 + step_x;
            const f32 z0 = (-size_z * 0.5F) + (static_cast<f32>(row) * step_z);
            const f32 z1 = z0 + step_z;
            const f32 u0 = static_cast<f32>(column) / static_cast<f32>(cells);
            const f32 u1 = static_cast<f32>(column + 1U) / static_cast<f32>(cells);
            const f32 v0 = static_cast<f32>(row) / static_cast<f32>(cells);
            const f32 v1 = static_cast<f32>(row + 1U) / static_cast<f32>(cells);
            const QuadUv uv{Vec2{u0, v0}, Vec2{u1, v0}, Vec2{u1, v1}, Vec2{u0, v1}};
            add_quad(mesh, {x0, 0, z1}, {x1, 0, z1}, {x1, 0, z0}, {x0, 0, z0}, {0, 1, 0}, color, uv);
        }
    }
    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_disc(f32 radius, u32 segments, Rgba color) -> MeshData {
    MeshData mesh;
    const u32 count = clamp(segments, 3U, 64U);
    for (u32 index = 0; index < count; ++index) {
        const f32 a0 = (static_cast<f32>(index) / static_cast<f32>(count)) * kTau;
        const f32 a1 = (static_cast<f32>(index + 1U) / static_cast<f32>(count)) * kTau;
        const Vec3 p0{std::cos(a0) * radius, 0.0F, std::sin(a0) * radius};
        const Vec3 p1{std::cos(a1) * radius, 0.0F, std::sin(a1) * radius};
        add_triangle_with_normal(mesh,
                                 {0, 0, 0},
                                 p0,
                                 p1,
                                 {0, 1, 0},
                                 color,
                                 {0.5F, 0.5F},
                                 {(std::cos(a0) * 0.5F) + 0.5F, (std::sin(a0) * 0.5F) + 0.5F},
                                 {(std::cos(a1) * 0.5F) + 0.5F, (std::sin(a1) * 0.5F) + 0.5F});
    }
    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_tapered_cylinder(f32 bottom_radius, f32 top_radius, f32 height, u32 segments, Rgba color) -> MeshData {
    MeshData mesh;
    const u32 count = clamp(segments, 3U, 64U);
    const f32 h = std::max(height, 1.0e-3F);
    const f32 rb = std::max(bottom_radius, 0.0F);
    const f32 rt = std::max(top_radius, 0.0F);
    const f32 slope = (rb - rt) / h;

    if (rt <= 1.0e-4F) {
        for (u32 index = 0; index < count; ++index) {
            const f32 a0 = (static_cast<f32>(index) / static_cast<f32>(count)) * kTau;
            const f32 a1 = (static_cast<f32>(index + 1U) / static_cast<f32>(count)) * kTau;
            const f32 mid = (a0 + a1) * 0.5F;
            const Vec3 base0{std::cos(a0) * rb, 0.0F, std::sin(a0) * rb};
            const Vec3 base1{std::cos(a1) * rb, 0.0F, std::sin(a1) * rb};
            const Vec3 apex{0.0F, h, 0.0F};
            const Vec3 normal = normalized({std::cos(mid), slope, std::sin(mid)});
            const u16 base = push_vertex(mesh, base0, normalized({std::cos(a0), slope, std::sin(a0)}), {0, 1}, color);
            const u16 apex_index = push_vertex(mesh, apex, normal, {0.5F, 0.0F}, color);
            const u16 second = push_vertex(mesh, base1, normalized({std::cos(a1), slope, std::sin(a1)}), {1, 1}, color);
            push_triangle(mesh, base, apex_index, second);
        }
    } else {
        for (u32 index = 0; index < count; ++index) {
            const f32 a0 = (static_cast<f32>(index) / static_cast<f32>(count)) * kTau;
            const f32 a1 = (static_cast<f32>(index + 1U) / static_cast<f32>(count)) * kTau;
            const Vec3 n0 = normalized({std::cos(a0), slope, std::sin(a0)});
            const Vec3 n1 = normalized({std::cos(a1), slope, std::sin(a1)});
            const u16 b0 = push_vertex(mesh, {std::cos(a0) * rb, 0.0F, std::sin(a0) * rb}, n0, {0, 1}, color);
            const u16 t0 = push_vertex(mesh, {std::cos(a0) * rt, h, std::sin(a0) * rt}, n0, {0, 0}, color);
            const u16 t1 = push_vertex(mesh, {std::cos(a1) * rt, h, std::sin(a1) * rt}, n1, {1, 0}, color);
            const u16 b1 = push_vertex(mesh, {std::cos(a1) * rb, 0.0F, std::sin(a1) * rb}, n1, {1, 1}, color);
            push_triangle(mesh, b0, t0, t1);
            push_triangle(mesh, b0, t1, b1);
        }
    }

    if (rt > 1.0e-4F) {
        for (u32 index = 0; index < count; ++index) {
            const f32 a0 = (static_cast<f32>(index) / static_cast<f32>(count)) * kTau;
            const f32 a1 = (static_cast<f32>(index + 1U) / static_cast<f32>(count)) * kTau;
            const u16 center = push_vertex(mesh, {0, h, 0}, {0, 1, 0}, {0.5F, 0.5F}, color);
            const u16 p1 = push_vertex(mesh,
                                       {std::cos(a1) * rt, h, std::sin(a1) * rt},
                                       {0, 1, 0},
                                       {(std::cos(a1) * 0.5F) + 0.5F, (std::sin(a1) * 0.5F) + 0.5F},
                                       color);
            const u16 p0 = push_vertex(mesh,
                                       {std::cos(a0) * rt, h, std::sin(a0) * rt},
                                       {0, 1, 0},
                                       {(std::cos(a0) * 0.5F) + 0.5F, (std::sin(a0) * 0.5F) + 0.5F},
                                       color);
            push_triangle(mesh, center, p1, p0);
        }
    }

    for (u32 index = 0; index < count; ++index) {
        const f32 a0 = (static_cast<f32>(index) / static_cast<f32>(count)) * kTau;
        const f32 a1 = (static_cast<f32>(index + 1U) / static_cast<f32>(count)) * kTau;
        const u16 center = push_vertex(mesh, {0, 0, 0}, {0, -1, 0}, {0.5F, 0.5F}, color);
        const u16 p0 = push_vertex(mesh,
                                   {std::cos(a0) * rb, 0, std::sin(a0) * rb},
                                   {0, -1, 0},
                                   {(std::cos(a0) * 0.5F) + 0.5F, (std::sin(a0) * 0.5F) + 0.5F},
                                   color);
        const u16 p1 = push_vertex(mesh,
                                   {std::cos(a1) * rb, 0, std::sin(a1) * rb},
                                   {0, -1, 0},
                                   {(std::cos(a1) * 0.5F) + 0.5F, (std::sin(a1) * 0.5F) + 0.5F},
                                   color);
        push_triangle(mesh, center, p0, p1);
    }

    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_cylinder(f32 radius, f32 height, u32 segments, Rgba color) -> MeshData {
    return make_tapered_cylinder(radius, radius, height, segments, color);
}

auto make_cone(f32 radius, f32 height, u32 segments, Rgba color) -> MeshData {
    return make_tapered_cylinder(radius, 0.0F, height, segments, color);
}

auto make_octahedron(f32 radius, Rgba color) -> MeshData {
    MeshData mesh;
    const Vec3 px{radius, 0, 0};
    const Vec3 nx{-radius, 0, 0};
    const Vec3 py{0, radius, 0};
    const Vec3 ny{0, -radius, 0};
    const Vec3 pz{0, 0, radius};
    const Vec3 nz{0, 0, -radius};
    const std::array<std::array<Vec3, 3>, 8> faces{{
        {py, pz, px}, {py, nx, pz}, {py, nz, nx}, {py, px, nz},
        {ny, px, pz}, {ny, pz, nx}, {ny, nx, nz}, {ny, nz, px},
    }};
    for (const auto& face : faces) {
        add_triangle_outward(mesh, face[0], face[2], face[1], color, {0.5F, 0.0F}, {0.0F, 1.0F}, {1.0F, 1.0F});
    }
    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_rock(f32 radius, u32 seed, Rgba color) -> MeshData {
    MeshData mesh;
    Random random(seed);
    std::array<Vec3, 12> points{};
    for (usize index = 0; index < points.size(); ++index) {
        const f32 scale = 0.72F + (random.next_float() * 0.42F);
        points[index] = normalized(Icosahedron::vertices[index]) * (radius * scale);
        points[index].y *= 0.82F;
    }
    const auto midpoint = [&](u32 first, u32 second) -> Vec3 {
        const f32 relax = 0.78F + (hash_unit((first * 59U) + (second * 131U) + seed) * 0.26F);
        Vec3 point = normalized(points[first] + points[second]) * (radius * relax);
        point.y *= 0.82F;
        return point;
    };
    for (const auto& face : Icosahedron::faces) {
        const u32 a = face[0];
        const u32 b = face[1];
        const u32 c = face[2];
        const Vec3 m0 = midpoint(a, b);
        const Vec3 m1 = midpoint(b, c);
        const Vec3 m2 = midpoint(c, a);
        const Rgba shade = color * (0.80F + (random.next_float() * 0.24F));
        add_triangle_outward(mesh, points[a], m0, m2, shade, {0.0F, 1.0F}, {1.0F, 1.0F}, {0.5F, 0.0F});
        add_triangle_outward(mesh, points[b], m1, m0, shade * 0.96F, {0.0F, 1.0F}, {1.0F, 1.0F}, {0.5F, 0.0F});
        add_triangle_outward(mesh, points[c], m2, m1, shade * 0.92F, {0.0F, 1.0F}, {1.0F, 1.0F}, {0.5F, 0.0F});
        add_triangle_outward(mesh, m0, m1, m2, shade * 1.04F, {0.0F, 1.0F}, {1.0F, 1.0F}, {0.5F, 0.0F});
    }
    const MeshData lifted = transform_mesh(mesh, Mat4::translation({0.0F, radius * 0.94F, 0.0F}));
    return lifted;
}

auto make_gem(f32 radius, u32 seed, Rgba color) -> MeshData {
    MeshData mesh;
    Random random(seed);
    const f32 half = radius * 0.5F;
    const Vec3 top{0.0F, radius * 1.45F, 0.0F};
    const Vec3 bottom{0.0F, -radius * 1.05F, 0.0F};
    std::array<Vec3, 4> equator{};
    for (u32 index = 0; index < 4U; ++index) {
        const f32 angle = (static_cast<f32>(index) / 4.0F) * kTau + 0.785398F;
        equator[index] = {std::cos(angle) * half * 1.9F, 0.0F, std::sin(angle) * half * 1.9F};
    }
    const auto facet_color = [&](f32 variation) {
        if (color.a <= 0.0F) {
            return color;
        }
        return color * variation;
    };
    for (u32 index = 0; index < 4U; ++index) {
        const u32 next = (index + 1U) % 4U;
        const Vec3 ridge = normalized(equator[index] + equator[next]) * (radius * 1.12F);
        const Rgba top_shade = facet_color(0.92F + (random.next_float() * 0.16F));
        const Rgba bottom_shade = facet_color(0.72F + (random.next_float() * 0.18F));
        add_triangle_outward(mesh, top, equator[index], ridge, top_shade, {0.5F, 1.0F}, {0.0F, 0.0F},
                             {1.0F, 0.0F});
        add_triangle_outward(mesh, top, ridge, equator[next], top_shade * 0.94F, {0.5F, 1.0F}, {1.0F, 0.0F},
                             {0.0F, 0.0F});
        add_triangle_outward(mesh, bottom, ridge, equator[index], bottom_shade, {0.5F, 0.0F}, {1.0F, 1.0F},
                             {0.0F, 1.0F});
        add_triangle_outward(mesh, bottom, equator[next], ridge, bottom_shade * 0.92F, {0.5F, 0.0F}, {0.0F, 1.0F},
                             {1.0F, 1.0F});
    }
    mesh.recompute_bounds();
    return mesh;
}

auto make_tree(f32 scale, u32 seed, Rgba trunk_color, Rgba leaf_color) -> MeshData {
    MeshData mesh;
    append_mesh(mesh,
                make_tapered_cylinder(0.13F * scale, 0.08F * scale, 1.15F * scale, 6, trunk_color),
                Mat4::identity());
    append_mesh(mesh,
                make_cone(1.05F * scale, 1.55F * scale, 7, leaf_color),
                Mat4::translation({0.0F, 0.75F * scale, 0.0F}));
    append_mesh(mesh,
                make_cone(0.80F * scale, 1.25F * scale, 6, leaf_color * 0.9F),
                Mat4::translation({0.0F, 1.55F * scale, 0.0F}));
    const f32 yaw = hash_unit(seed) * kTau;
    return transform_mesh(mesh, Mat4::rotation_y(yaw));
}

auto make_arch(f32 width, f32 height, f32 thickness, Rgba color) -> MeshData {
    MeshData mesh;
    const f32 pillar = std::max(thickness, 0.05F);
    append_mesh(mesh,
                make_box({pillar, height, pillar}, color),
                Mat4::translation({-(width * 0.5F) + (pillar * 0.5F), height * 0.5F, 0.0F}));
    append_mesh(mesh,
                make_box({pillar, height, pillar}, color),
                Mat4::translation({(width * 0.5F) - (pillar * 0.5F), height * 0.5F, 0.0F}));
    append_mesh(mesh,
                make_box({width, pillar, pillar}, color * 0.92F),
                Mat4::translation({0.0F, height + (pillar * 0.5F), 0.0F}));
    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_island(f32 radius, f32 depth, u32 segments, u32 seed, Rgba top_color, Rgba rock_color) -> MeshData {
    MeshData mesh;
    const u32 count = clamp(segments, 8U, 64U);
    Random random(seed);
    std::vector<f32> radii(count);
    for (u32 index = 0; index < count; ++index) {
        radii[index] = radius * (0.90F + (random.next_float() * 0.18F));
    }
    const f32 lower_scale = 0.70F;
    const f32 lower_y = -std::max(depth, 0.1F) * 0.62F;
    const f32 bottom_y = -std::max(depth, 0.1F);

    for (u32 index = 0; index < count; ++index) {
        const u32 next = (index + 1U) % count;
        const f32 a0 = (static_cast<f32>(index) / static_cast<f32>(count)) * kTau;
        const f32 a1 = (static_cast<f32>(next) / static_cast<f32>(count)) * kTau;
        const f32 r0 = radii[index];
        const f32 r1 = radii[next];
        const f32 inner0 = r0 * 0.56F;
        const f32 inner1 = r1 * 0.56F;

        const Vec3 c0{std::cos(a0) * inner0, 0.0F, std::sin(a0) * inner0};
        const Vec3 c1{std::cos(a1) * inner1, 0.0F, std::sin(a1) * inner1};
        const Vec3 o0{std::cos(a0) * r0, 0.0F, std::sin(a0) * r0};
        const Vec3 o1{std::cos(a1) * r1, 0.0F, std::sin(a1) * r1};

        const auto planar_uv = [radius](const Vec3& point) {
            const f32 inv = 1.0F / std::max(radius * 2.0F, 0.001F);
            return Vec2{(point.x * inv) + 0.5F, (point.z * inv) + 0.5F};
        };
        add_triangle_with_normal(mesh, {0, 0, 0}, c1, c0, {0, 1, 0}, top_color * 0.92F,
                                 {0.5F, 0.5F}, planar_uv(c1), planar_uv(c0));
        add_triangle_with_normal(mesh, c0, c1, o1, {0, 1, 0}, top_color, planar_uv(c0), planar_uv(c1),
                                 planar_uv(o1));
        add_triangle_with_normal(mesh, c0, o1, o0, {0, 1, 0}, top_color * 0.84F, planar_uv(c0), planar_uv(o1),
                                 planar_uv(o0));

        const Vec3 l0{std::cos(a0) * r0 * lower_scale, lower_y, std::sin(a0) * r0 * lower_scale};
        const Vec3 l1{std::cos(a1) * r1 * lower_scale, lower_y, std::sin(a1) * r1 * lower_scale};
        add_triangle(mesh,
                     o0,
                     o1,
                     l1,
                     rock_color * (0.82F + (random.next_float() * 0.12F)),
                     {0.0F, 0.0F},
                     {1.0F, 0.0F},
                     {1.0F, 1.0F});
        add_triangle(mesh,
                     o0,
                     l1,
                     l0,
                     rock_color * (0.80F + (random.next_float() * 0.12F)),
                     {0.0F, 0.0F},
                     {1.0F, 1.0F},
                     {0.0F, 1.0F});
        add_triangle(mesh,
                     l0,
                     l1,
                     {0.0F, bottom_y, 0.0F},
                     rock_color * (0.65F + (random.next_float() * 0.10F)),
                     {0.0F, 0.0F},
                     {1.0F, 0.0F},
                     {0.5F, 1.0F});
    }

    mesh.recompute_bounds();
    return mesh;
}

auto make_shadow_quad() -> MeshData {
    MeshData mesh;
    add_quad(mesh, {-0.5F, 0.0F, 0.5F}, {0.5F, 0.0F, 0.5F}, {0.5F, 0.0F, -0.5F}, {-0.5F, 0.0F, -0.5F}, {0, 1, 0},
             {1.0F, 1.0F, 1.0F, 1.0F},
             QuadUv{Vec2{0.0F, 0.0F}, Vec2{1.0F, 0.0F}, Vec2{1.0F, 1.0F}, Vec2{0.0F, 1.0F}});
    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_sprite_quad() -> MeshData {
    MeshData mesh;
    add_quad(mesh, {-0.5F, 0.5F, 0.0F}, {0.5F, 0.5F, 0.0F}, {0.5F, -0.5F, 0.0F}, {-0.5F, -0.5F, 0.0F},
             {0.0F, 0.0F, 1.0F}, {1.0F, 1.0F, 1.0F, 1.0F},
             QuadUv{Vec2{0.0F, 0.0F}, Vec2{1.0F, 0.0F}, Vec2{1.0F, 1.0F}, Vec2{0.0F, 1.0F}});
    mesh.recompute_bounds();
    return mesh;
}  // GCOVR_EXCL_LINE

auto make_standard_library() -> MeshLibrary {
    MeshLibrary library;
    library.add("box", make_box({1.0F, 1.0F, 1.0F}, Rgba{}));
    library.add("plane", make_plane(10.0F, 10.0F, 4, Rgba{}));
    library.add("disc", make_disc(1.0F, 20, Rgba{}));
    library.add("cylinder", make_cylinder(0.5F, 2.0F, 8, Rgba{}));
    library.add("cone", make_cone(0.5F, 2.0F, 8, Rgba{}));
    library.add("octahedron", make_octahedron(0.5F, Rgba{}));
    library.add("gem", make_gem(0.5F, 3U, Rgba{}));
    library.add("rock", make_rock(1.0F, 7U, Rgba{}));
    library.add("tree", make_tree(1.0F, 11U, palette::kStoneDark, palette::kGrassDark));
    library.add("arch", make_arch(3.4F, 3.0F, 0.45F, Rgba{}));
    library.add("island", make_island(14.0F, 5.0F, 48, 5U, palette::kGrass, palette::kStoneDark));
    library.add("shadow", make_shadow_quad());
    library.add("sprite", make_sprite_quad());
    return library;
}  // GCOVR_EXCL_LINE

}  // namespace dk
