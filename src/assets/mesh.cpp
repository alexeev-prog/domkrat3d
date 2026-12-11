#include <cmath>
#include <stdexcept>
#include <utility>

#include "domkrat3d/assets/mesh.hpp"

namespace dk {

auto MeshData::triangle_count() const noexcept -> usize {
    return indices.size() / 3U;
}

auto MeshData::valid() const noexcept -> bool {
    if (vertices.empty() || indices.empty() || (indices.size() % 3U) != 0U) {
        return false;
    }
    for (const Vertex& vertex : vertices) {
        if (!std::isfinite(vertex.position.x) || !std::isfinite(vertex.position.y) ||
            !std::isfinite(vertex.position.z) || !std::isfinite(vertex.normal.x) ||
            !std::isfinite(vertex.normal.y) || !std::isfinite(vertex.normal.z) ||
            !std::isfinite(vertex.uv.x) || !std::isfinite(vertex.uv.y)) {
            return false;
        }
    }
    for (const u16 index : indices) {
        if (index >= vertices.size()) {
            return false;
        }
    }
    return true;
}

void MeshData::recompute_bounds() noexcept {
    if (vertices.empty()) {
        bounds = Aabb{Vec3{}, Vec3{}};
        return;
    }
    Vec3 minimum = vertices.front().position;
    Vec3 maximum = vertices.front().position;
    for (const Vertex& vertex : vertices) {
        minimum = min(minimum, vertex.position);
        maximum = max(maximum, vertex.position);
    }
    bounds = {minimum, maximum};
}

void MeshData::recompute_flat_normals() noexcept {
    for (usize index = 0; index + 2U < indices.size(); index += 3U) {
        Vertex& a = vertices[indices[index]];
        Vertex& b = vertices[indices[index + 1U]];
        Vertex& c = vertices[indices[index + 2U]];
        const Vec3 normal = normalized(cross(b.position - a.position, c.position - a.position));
        const Vec3 safe_normal = length_squared(normal) > kEpsilon ? normal : Vec3{0.0F, 1.0F, 0.0F};
        a.normal = safe_normal;
        b.normal = safe_normal;
        c.normal = safe_normal;
    }
}

auto transform_mesh(const MeshData& source, const Mat4& transform) noexcept -> MeshData {
    MeshData result = source;
    for (Vertex& vertex : result.vertices) {
        vertex.position = transform.transform_point(vertex.position);
        vertex.normal = normalized(transform.transform_direction(vertex.normal));
        if (length_squared(vertex.normal) < kEpsilon) {
            vertex.normal = {0.0F, 1.0F, 0.0F};
        }
    }
    result.recompute_bounds();
    return result;
}

void append_mesh(MeshData& target, const MeshData& source, const Mat4& transform) {
    if (target.vertices.size() + source.vertices.size() > 65535U) {
        throw std::length_error("append_mesh: 16-bit index limit exceeded");
    }
    const MeshData transformed = transform_mesh(source, transform);
    const auto offset = static_cast<u16>(target.vertices.size());
    target.vertices.insert(target.vertices.end(), transformed.vertices.begin(), transformed.vertices.end());
    target.indices.reserve(target.indices.size() + transformed.indices.size());
    for (const u16 index : transformed.indices) {
        target.indices.push_back(static_cast<u16>(index + offset));
    }
    target.recompute_bounds();
}

auto MeshLibrary::add(std::string name, MeshData mesh) -> MeshId {
    entries_.push_back({std::move(name), std::move(mesh)});
    return static_cast<MeshId>(entries_.size() - 1U);
}

auto MeshLibrary::find(std::string_view name) const noexcept -> std::optional<MeshId> {
    for (usize index = 0; index < entries_.size(); ++index) {
        if (entries_[index].name == name) {
            return static_cast<MeshId>(index);
        }
    }
    return std::nullopt;
}

auto MeshLibrary::at(MeshId id) const -> const MeshData& {
    if (!contains(id)) {
        throw std::out_of_range("MeshLibrary::at: invalid mesh id");
    }
    return entries_[id].mesh;
}

auto MeshLibrary::name(MeshId id) const -> const std::string& {
    if (!contains(id)) {
        throw std::out_of_range("MeshLibrary::name: invalid mesh id");
    }
    return entries_[id].name;
}

auto MeshLibrary::entries() const noexcept -> const std::vector<Entry>& {
    return entries_;
}

auto MeshLibrary::size() const noexcept -> usize {
    return entries_.size();
}

auto MeshLibrary::contains(MeshId id) const noexcept -> bool {
    return id < entries_.size();
}

}  // namespace dk
