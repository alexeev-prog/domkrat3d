#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/core/color.hpp"

namespace dk {

struct ObjLoadOptions {
    Rgba color{1.0F, 1.0F, 1.0F, 1.0F};
    f32 scale{1.0F};
    bool recalculate_normals{false};
};

[[nodiscard]] auto load_obj(std::string_view text,
                            ObjLoadOptions options = {},
                            std::string* error = nullptr) -> std::optional<MeshData>;
[[nodiscard]] auto load_obj_file(const std::filesystem::path& path,
                                 ObjLoadOptions options = {},
                                 std::string* error = nullptr) -> std::optional<MeshData>;
[[nodiscard]] auto scale_mesh_to_fit(MeshData mesh, f32 target_extent) -> MeshData;

}  // namespace dk
