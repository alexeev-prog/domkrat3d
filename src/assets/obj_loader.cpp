#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

#include "domkrat3d/assets/obj_loader.hpp"

namespace dk {

namespace {

struct ObjIndex {
    i32 position{0};
    i32 texcoord{0};
    i32 normal{0};
};

auto fail(std::string* error, std::string message) -> std::optional<MeshData> {
    if (error != nullptr) {
        *error = std::move(message);
    }
    return std::nullopt;
}

auto parse_int(std::string_view text, i32& value) -> bool {
    if (text.empty()) {
        return false;
    }
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(begin, end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

auto parse_index(std::string_view token) -> ObjIndex {
    ObjIndex index{};
    const usize first = token.find('/');
    if (first == std::string_view::npos) {
        static_cast<void>(parse_int(token, index.position));
        return index;
    }
    static_cast<void>(parse_int(token.substr(0U, first), index.position));
    const usize second = token.find('/', first + 1U);
    if (second == std::string_view::npos) {
        static_cast<void>(parse_int(token.substr(first + 1U), index.texcoord));
        return index;
    }
    if (second > first + 1U) {
        static_cast<void>(parse_int(token.substr(first + 1U, second - first - 1U), index.texcoord));
    }
    static_cast<void>(parse_int(token.substr(second + 1U), index.normal));
    return index;
}

auto resolve_index(i32 value, usize count) -> i32 {
    if (value > 0) {
        return value - 1;
    }
    if (value < 0) {
        return static_cast<i32>(count) + value;
    }
    return -1;
}

}  // namespace

auto load_obj(std::string_view text, ObjLoadOptions options, std::string* error) -> std::optional<MeshData> {
    std::vector<Vec3> positions;
    std::vector<Vec2> texcoords;
    std::vector<Vec3> normals;
    MeshData mesh;
    mesh.vertices.reserve(text.size() / 24U);

    std::istringstream stream{std::string(text)};
    std::string line;
    while (std::getline(stream, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream tokens(line);
        std::string kind;
        tokens >> kind;
        if (kind == "v") {
            Vec3 position{};
            if (!(tokens >> position.x >> position.y >> position.z)) {
                return fail(error, "obj: malformed vertex");
            }
            positions.push_back(position);
        } else if (kind == "vt") {
            Vec2 uv{};
            if (!(tokens >> uv.x >> uv.y)) {
                return fail(error, "obj: malformed texture coordinate");
            }
            texcoords.push_back(uv);
        } else if (kind == "vn") {
            Vec3 normal{};
            if (!(tokens >> normal.x >> normal.y >> normal.z)) {
                return fail(error, "obj: malformed normal");
            }
            normals.push_back(normal);
        } else if (kind == "f") {
            std::vector<ObjIndex> face;
            std::string token;
            while (tokens >> token) {
                face.push_back(parse_index(token));
            }
            if (face.size() < 3U) {
                return fail(error, "obj: face has fewer than three vertices");
            }
            if (mesh.vertices.size() + 3U > 65535U) {
                return fail(error, "obj: mesh has more than 65535 vertices");
            }
            for (usize corner = 1U; corner + 1U < face.size(); ++corner) {
                const ObjIndex triangle[3] = {face[0], face[corner], face[corner + 1U]};
                Vec3 points[3]{};
                Vec2 uvs[3]{};
                Vec3 vertex_normals[3]{};
                bool has_uv = true;
                bool has_normal = true;
                for (usize slot = 0; slot < 3U; ++slot) {
                    const i32 position_index = resolve_index(triangle[slot].position, positions.size());
                    if (position_index < 0 || static_cast<usize>(position_index) >= positions.size()) {
                        return fail(error, "obj: position index out of range");
                    }
                    points[slot] = positions[static_cast<usize>(position_index)];
                    if (triangle[slot].texcoord != 0) {
                        const i32 uv_index = resolve_index(triangle[slot].texcoord, texcoords.size());
                        if (uv_index < 0 || static_cast<usize>(uv_index) >= texcoords.size()) {
                            return fail(error, "obj: texture index out of range");
                        }
                        uvs[slot] = texcoords[static_cast<usize>(uv_index)];
                    } else {
                        has_uv = false;
                    }
                    if (triangle[slot].normal != 0) {
                        const i32 normal_index = resolve_index(triangle[slot].normal, normals.size());
                        if (normal_index < 0 || static_cast<usize>(normal_index) >= normals.size()) {
                            return fail(error, "obj: normal index out of range");
                        }
                        vertex_normals[slot] = normals[static_cast<usize>(normal_index)];
                    } else {
                        has_normal = false;
                    }
                }

                Vec3 face_normal = normalized(cross(points[1] - points[0], points[2] - points[0]));
                if (length_squared(face_normal) < kEpsilon) {
                    face_normal = {0.0F, 1.0F, 0.0F};
                }
                for (usize slot = 0; slot < 3U; ++slot) {
                    Vertex vertex{};
                    vertex.position = points[slot];
                    vertex.uv = has_uv ? uvs[slot] : Vec2{};
                    vertex.normal = has_normal ? normalized(vertex_normals[slot]) : face_normal;
                    vertex.color = options.color;
                    mesh.indices.push_back(static_cast<u16>(mesh.vertices.size()));
                    mesh.vertices.push_back(vertex);
                }
            }
        }
    }

    if (mesh.vertices.empty() || mesh.indices.empty()) {
        return fail(error, "obj: no faces found");
    }
    if (std::isfinite(options.scale) && std::abs(options.scale - 1.0F) > kEpsilon) {
        for (Vertex& vertex : mesh.vertices) {
            vertex.position = vertex.position * options.scale;
        }
    }
    mesh.recompute_bounds();
    if (options.recalculate_normals) {
        mesh.recompute_flat_normals();
    }
    if (error != nullptr) {
        error->clear();
    }
    return mesh;
}

auto load_obj_file(const std::filesystem::path& path, ObjLoadOptions options, std::string* error)
    -> std::optional<MeshData> {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return fail(error, "obj: cannot open " + path.string());
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return load_obj(buffer.str(), options, error);
}

auto scale_mesh_to_fit(MeshData mesh, f32 target_extent) -> MeshData {
    if (!std::isfinite(target_extent) || target_extent <= 0.0F || mesh.vertices.empty()) {
        return mesh;
    }
    mesh.recompute_bounds();
    const Vec3 extents = mesh.bounds.extents();
    const f32 largest = std::max({extents.x, extents.y, extents.z});
    if (largest <= kEpsilon) {
        return mesh;
    }
    const f32 scale = target_extent / largest;
    const Vec3 center = mesh.bounds.center();
    for (Vertex& vertex : mesh.vertices) {
        vertex.position = (vertex.position - center) * scale;
    }
    mesh.recompute_bounds();
    return mesh;
}

}  // namespace dk
