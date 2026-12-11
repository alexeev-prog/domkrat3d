#pragma once

#include "domkrat3d/assets/mesh.hpp"

namespace dk {

[[nodiscard]] auto make_box(Vec3 size, Rgba color) -> MeshData;
[[nodiscard]] auto make_plane(f32 size_x, f32 size_z, u32 subdivisions, Rgba color) -> MeshData;
[[nodiscard]] auto make_disc(f32 radius, u32 segments, Rgba color) -> MeshData;
[[nodiscard]] auto make_cylinder(f32 radius, f32 height, u32 segments, Rgba color) -> MeshData;
[[nodiscard]] auto make_tapered_cylinder(f32 bottom_radius, f32 top_radius, f32 height, u32 segments, Rgba color)
    -> MeshData;
[[nodiscard]] auto make_cone(f32 radius, f32 height, u32 segments, Rgba color) -> MeshData;
[[nodiscard]] auto make_octahedron(f32 radius, Rgba color) -> MeshData;
[[nodiscard]] auto make_rock(f32 radius, u32 seed, Rgba color) -> MeshData;
[[nodiscard]] auto make_gem(f32 radius, u32 seed, Rgba color) -> MeshData;
[[nodiscard]] auto make_tree(f32 scale, u32 seed, Rgba trunk_color, Rgba leaf_color) -> MeshData;
[[nodiscard]] auto make_arch(f32 width, f32 height, f32 thickness, Rgba color) -> MeshData;
[[nodiscard]] auto make_island(f32 radius, f32 depth, u32 segments, u32 seed, Rgba top_color, Rgba rock_color)
    -> MeshData;
[[nodiscard]] auto make_shadow_quad() -> MeshData;

[[nodiscard]] auto make_sprite_quad() -> MeshData;
[[nodiscard]] auto make_standard_library() -> MeshLibrary;

}  // namespace dk
