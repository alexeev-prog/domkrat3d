#pragma once

#include <vector>

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/scene/scene.hpp"

namespace dk {

struct DrawItem {
    MeshId mesh{kInvalidMesh};
    u32 instance_index{0};
    f32 distance{0.0F};
};

struct CullStats {
    u32 instances{0};
    u32 visible{0};
    u32 culled{0};
    u32 triangles{0};
};

struct DrawList {
    std::vector<DrawItem> opaque;
    std::vector<DrawItem> alpha;
    CullStats stats{};

    void clear() noexcept;
    void reserve(usize instance_count);
};

[[nodiscard]] auto build_draw_list(const Scene& scene, const MeshLibrary& library, f32 aspect, DrawList& output)
    -> CullStats;

}  // namespace dk
