#include <algorithm>
#include <cmath>

#include "domkrat3d/scene/culling.hpp"

namespace dk {

void DrawList::clear() noexcept {
    opaque.clear();
    alpha.clear();
    stats = {};
}

void DrawList::reserve(usize instance_count) {
    opaque.reserve(instance_count);
    alpha.reserve((instance_count / 4U) + 1U);
}

auto build_draw_list(const Scene& scene, const MeshLibrary& library, f32 aspect, DrawList& output) -> CullStats {
    output.clear();
    output.reserve(scene.instances.size());

    const Frustum frustum = Frustum::from_view_projection(scene.camera.view_projection(aspect));
    CullStats stats{};
    stats.instances = static_cast<u32>(scene.instances.size());

    for (usize index = 0; index < scene.instances.size(); ++index) {
        const Instance& instance = scene.instances[index];
        if (!library.contains(instance.mesh)) {
            ++stats.culled;
            continue;
        }
        const MeshData& mesh = library.at(instance.mesh);
        if (mesh.vertices.empty() || mesh.indices.empty()) {
            ++stats.culled;
            continue;
        }

        const Mat4 model = instance.transform.matrix();
        const Sphere bounds = mesh.bounds.bounding_sphere();
        const Vec3 center = model.transform_point(bounds.center);
        const f32 max_scale =
            std::max({instance.transform.scale.x, instance.transform.scale.y, instance.transform.scale.z});
        const Sphere world_bounds{center, bounds.radius * max_scale};
        if (!frustum.intersects(world_bounds)) {
            ++stats.culled;
            continue;
        }

        ++stats.visible;
        stats.triangles += static_cast<u32>(mesh.triangle_count());
        const DrawItem item{instance.mesh, static_cast<u32>(index), distance(scene.camera.position, center)};
        if (instance.material.alpha_blend) {
            output.alpha.push_back(item);
        } else {
            output.opaque.push_back(item);
        }
    }

    std::stable_sort(output.opaque.begin(), output.opaque.end(), [](const DrawItem& a, const DrawItem& b) {
        if (a.mesh != b.mesh) {
            return a.mesh < b.mesh;
        }
        return a.distance < b.distance;
    });
    std::stable_sort(output.alpha.begin(), output.alpha.end(), [](const DrawItem& a, const DrawItem& b) {
        return a.distance > b.distance;
    });

    output.stats = stats;
    return stats;
}

}  // namespace dk
