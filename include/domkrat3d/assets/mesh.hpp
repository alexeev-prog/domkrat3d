#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/geometry.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/core/types.hpp"

namespace dk {

struct Vertex {
    Vec3 position{};
    Vec3 normal{0.0F, 1.0F, 0.0F};
    Vec2 uv{};
    Rgba color{};
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<u16> indices;
    Aabb bounds{};

    [[nodiscard]] auto triangle_count() const noexcept -> usize;
    [[nodiscard]] auto valid() const noexcept -> bool;
    void recompute_bounds() noexcept;
    void recompute_flat_normals() noexcept;
};

[[nodiscard]] auto transform_mesh(const MeshData& source, const Mat4& transform) noexcept -> MeshData;
void append_mesh(MeshData& target, const MeshData& source, const Mat4& transform);

using MeshId = u32;
inline constexpr MeshId kInvalidMesh = 0xFFFFFFFFU;

class MeshLibrary {
  public:
    struct Entry {
        std::string name;
        MeshData mesh;
    };

    auto add(std::string name, MeshData mesh) -> MeshId;
    [[nodiscard]] auto find(std::string_view name) const noexcept -> std::optional<MeshId>;
    [[nodiscard]] auto at(MeshId id) const -> const MeshData&;
    [[nodiscard]] auto name(MeshId id) const -> const std::string&;
    [[nodiscard]] auto entries() const noexcept -> const std::vector<Entry>&;
    [[nodiscard]] auto size() const noexcept -> usize;
    [[nodiscard]] auto contains(MeshId id) const noexcept -> bool;

  private:
    std::vector<Entry> entries_;
};

}  // namespace dk
