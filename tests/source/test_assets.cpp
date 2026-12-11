#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>

#include "domkrat3d/assets/image_loader.hpp"
#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/assets/mesh_factory.hpp"
#include "domkrat3d/assets/obj_loader.hpp"
#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/assets/texture.hpp"
#include "support/test_framework.hpp"

using namespace dk;

namespace {

void require_valid_mesh(const MeshData& mesh) {
    DK_REQUIRE(mesh.valid());
    DK_REQUIRE(!mesh.vertices.empty());
    DK_REQUIRE(!mesh.indices.empty());
    DK_REQUIRE(mesh.triangle_count() > 0U);
    for (const Vertex& vertex : mesh.vertices) {
        DK_REQUIRE_NEAR(length(vertex.normal), 1.0, 1.0e-4);
        DK_REQUIRE(mesh.bounds.contains(vertex.position) ||
                   distance_to_aabb(mesh.bounds, vertex.position) < 1.0e-4F);
    }
}

}  // namespace

DK_TEST_CASE(assets_box) {
    const MeshData box = make_box({2.0F, 4.0F, 6.0F}, palette::kStone);
    require_valid_mesh(box);
    DK_REQUIRE_EQ(box.triangle_count(), 12U);
    DK_REQUIRE_EQ(box.vertices.size(), 24U);
    DK_REQUIRE_NEAR(box.bounds.min.x, -1.0, 1.0e-5);
    DK_REQUIRE_NEAR(box.bounds.max.y, 2.0, 1.0e-5);
    DK_REQUIRE_NEAR(box.bounds.max.z, 3.0, 1.0e-5);

    for (const Vertex& vertex : box.vertices) {
        const Vec3 outward = vertex.position;
        if (length_squared(outward) > 1.0e-6F) {
            DK_REQUIRE(dot(vertex.normal, outward) > 0.0F);
        }
    }

    require_valid_mesh(make_box({0.0F, 0.0F, 0.0F}, palette::kPaper));
}

DK_TEST_CASE(assets_plane_and_disc) {
    const MeshData plane = make_plane(10.0F, 6.0F, 4, palette::kGrass);
    require_valid_mesh(plane);
    DK_REQUIRE_EQ(plane.triangle_count(), 32U);
    DK_REQUIRE_NEAR(plane.bounds.min.x, -5.0, 1.0e-5);
    DK_REQUIRE_NEAR(plane.bounds.max.z, 3.0, 1.0e-5);

    const MeshData clamped_plane = make_plane(4.0F, 4.0F, 0, palette::kGrass);
    require_valid_mesh(clamped_plane);
    DK_REQUIRE_EQ(clamped_plane.triangle_count(), 2U);

    const MeshData disc = make_disc(2.0F, 8, palette::kSand);
    require_valid_mesh(disc);
    DK_REQUIRE_EQ(disc.triangle_count(), 8U);
    DK_REQUIRE_NEAR(disc.bounds.max.x, 2.0, 1.0e-4);

    require_valid_mesh(make_disc(1.0F, 1, palette::kSand));
}

DK_TEST_CASE(assets_cylinders_and_cone) {
    const MeshData cylinder = make_cylinder(1.0F, 3.0F, 8, palette::kStone);
    require_valid_mesh(cylinder);
    DK_REQUIRE_EQ(cylinder.triangle_count(), 32U);
    DK_REQUIRE_NEAR(cylinder.bounds.max.y, 3.0, 1.0e-5);

    const MeshData tapered = make_tapered_cylinder(2.0F, 0.5F, 2.0F, 6, palette::kStone);
    require_valid_mesh(tapered);
    DK_REQUIRE_NEAR(tapered.bounds.max.x, 2.0, 1.0e-4);

    const MeshData cone = make_cone(1.0F, 2.0F, 7, palette::kShard);
    require_valid_mesh(cone);
    DK_REQUIRE_NEAR(cone.bounds.max.y, 2.0, 1.0e-5);
    for (const Vertex& vertex : cone.vertices) {
        if (vertex.position.y > 0.1F) {
            DK_REQUIRE(vertex.position.x * vertex.position.x + vertex.position.z * vertex.position.z < 1.0e-3F);
        }
    }

    const MeshData zero = make_cylinder(0.0F, 1.0F, 3, palette::kStone);
    DK_REQUIRE(!zero.vertices.empty());
}

DK_TEST_CASE(assets_polyhedra_and_props) {
    const MeshData octahedron = make_octahedron(1.0F, palette::kShard);
    require_valid_mesh(octahedron);
    DK_REQUIRE_EQ(octahedron.triangle_count(), 8U);

    const MeshData zero_octahedron = make_octahedron(0.0F, palette::kShard);
    require_valid_mesh(zero_octahedron);

    const MeshData rock = make_rock(1.2F, 7U, palette::kStone);
    require_valid_mesh(rock);
    DK_REQUIRE_EQ(rock.triangle_count(), 80U);
    DK_REQUIRE(rock.bounds.min.y > -1.0e-4F);

    const MeshData tree = make_tree(1.5F, 99U, palette::kStoneDark, palette::kGrassDark);
    require_valid_mesh(tree);
    DK_REQUIRE(tree.bounds.max.y > 2.0F);

    const MeshData arch = make_arch(4.0F, 3.0F, 0.5F, palette::kStone);
    require_valid_mesh(arch);
    DK_REQUIRE_NEAR(arch.bounds.max.y, 3.5, 1.0e-5);

    const MeshData shadow = make_shadow_quad();
    require_valid_mesh(shadow);
    DK_REQUIRE_EQ(shadow.triangle_count(), 2U);

    const MeshData same_a = make_rock(1.0F, 4U, palette::kStone);
    const MeshData same_b = make_rock(1.0F, 4U, palette::kStone);
    DK_REQUIRE_EQ(same_a.vertices.size(), same_b.vertices.size());
    DK_REQUIRE_EQ(same_a.vertices.front().position, same_b.vertices.front().position);

    const MeshData gem = make_gem(0.32F, 3U, palette::kShard);
    require_valid_mesh(gem);
    DK_REQUIRE_EQ(gem.triangle_count(), 16U);
    DK_REQUIRE(gem.bounds.max.y > 0.35F);
    DK_REQUIRE(gem.bounds.min.y < -0.3F);

    const MeshData gem_alpha = make_gem(0.5F, 9U, Rgba{1.0F, 0.0F, 0.0F, 0.0F});
    require_valid_mesh(gem_alpha);
    DK_REQUIRE_EQ(gem_alpha.triangle_count(), 16U);
}

DK_TEST_CASE(assets_island) {
    const MeshData island = make_island(10.0F, 4.0F, 12, 3U, palette::kGrass, palette::kStoneDark);
    require_valid_mesh(island);
    DK_REQUIRE(island.bounds.max.x > 8.0F);
    DK_REQUIRE(island.bounds.min.y < -3.0F);
    DK_REQUIRE_EQ(island.triangle_count(), 12U * 6U);

    require_valid_mesh(make_island(2.0F, 0.01F, 2, 1U, palette::kGrass, palette::kStoneDark));
    require_valid_mesh(make_island(0.0F, 1.0F, 8, 1U, palette::kGrass, palette::kStoneDark));
}

DK_TEST_CASE(assets_mesh_operations) {
    const MeshData mesh = make_box({1.0F, 1.0F, 1.0F}, palette::kPaper);
    const MeshData moved = transform_mesh(mesh, Mat4::translation({10.0F, 0.0F, 0.0F}));
    DK_REQUIRE_NEAR(moved.bounds.center().x, 10.0, 1.0e-5);

    MeshData combined;
    append_mesh(combined, mesh, Mat4::identity());
    append_mesh(combined, moved, Mat4::identity());
    DK_REQUIRE_EQ(combined.triangle_count(), 24U);
    DK_REQUIRE_NEAR(combined.bounds.min.x, -0.5, 1.0e-5);
    DK_REQUIRE_NEAR(combined.bounds.max.x, 10.5, 1.0e-5);

    MeshData big;
    big.vertices.resize(65534U);
    DK_REQUIRE_THROWS(append_mesh(big, mesh, Mat4::identity()), std::length_error);

    MeshData flat = make_plane(2.0F, 2.0F, 1, palette::kGrass);
    for (Vertex& vertex : flat.vertices) {
        vertex.normal = {};
    }
    flat.recompute_flat_normals();
    for (const Vertex& vertex : flat.vertices) {
        DK_REQUIRE_NEAR(vertex.normal.y, 1.0, 1.0e-5);
    }

    MeshData zero_normal;
    zero_normal.vertices = {{{0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F}, {}, {}},
                            {{1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F}, {}, {}},
                            {{0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 0.0F}, {}, {}}};
    zero_normal.indices = {0, 1, 2};
    const MeshData transformed = transform_mesh(zero_normal, Mat4::scaling({2.0F, 2.0F, 2.0F}));
    DK_REQUIRE_NEAR(transformed.vertices[0].normal.y, 1.0, 1.0e-5);

    DK_REQUIRE(!MeshData{}.valid());
    MeshData broken = make_box({1.0F, 1.0F, 1.0F}, palette::kPaper);
    broken.indices.pop_back();
    DK_REQUIRE(!broken.valid());
    broken = make_box({1.0F, 1.0F, 1.0F}, palette::kPaper);
    broken.indices[0] = 60000U;
    DK_REQUIRE(!broken.valid());
    broken = make_box({1.0F, 1.0F, 1.0F}, palette::kPaper);
    broken.vertices[0].position.x = std::numeric_limits<f32>::quiet_NaN();
    DK_REQUIRE(!broken.valid());

    MeshData empty;
    empty.recompute_bounds();
    DK_REQUIRE_EQ(empty.bounds.min, (Vec3{}));
}

DK_TEST_CASE(assets_library) {
    MeshLibrary library;
    DK_REQUIRE_EQ(library.size(), 0U);
    const MeshId box = library.add("box", make_box({1.0F, 1.0F, 1.0F}, palette::kPaper));
    const MeshId rock = library.add("rock", make_rock(1.0F, 1U, palette::kStone));
    DK_REQUIRE_EQ(library.size(), 2U);
    DK_REQUIRE(library.contains(box));
    DK_REQUIRE(library.contains(rock));
    DK_REQUIRE(!library.contains(99U));
    DK_REQUIRE(library.find("box").has_value());
    DK_REQUIRE_EQ(*library.find("box"), box);
    DK_REQUIRE(!library.find("missing").has_value());
    DK_REQUIRE_EQ(library.name(box), std::string("box"));
    DK_REQUIRE_EQ(library.at(rock).triangle_count(), 80U);
    DK_REQUIRE_EQ(library.entries().size(), 2U);
    DK_REQUIRE_THROWS(library.at(99U), std::out_of_range);
    DK_REQUIRE_THROWS(library.name(99U), std::out_of_range);

    const MeshData sprite = make_sprite_quad();
    require_valid_mesh(sprite);
    DK_REQUIRE_EQ(sprite.triangle_count(), 2U);
    DK_REQUIRE_NEAR(sprite.bounds.extents().x, 0.5, 1.0e-5);
    const MeshLibrary standard = make_standard_library();
    for (const char* name : {"box", "plane", "disc", "cylinder", "cone", "octahedron", "rock", "tree", "arch",
                             "island", "shadow"}) {
        const auto found = standard.find(name);
        DK_REQUIRE(found.has_value());
        DK_REQUIRE(standard.at(*found).valid());
    }
}

DK_TEST_CASE(assets_texture_atlas) {
    const TextureData first = make_texture_atlas();
    const TextureData second = make_texture_atlas();
    DK_REQUIRE(first.valid());
    DK_REQUIRE_EQ(first.width, kAtlasWidth);
    DK_REQUIRE_EQ(first.height, kAtlasHeight);
    DK_REQUIRE(first.pixels == second.pixels);

    DK_REQUIRE(first.pixel(kAtlasTileSize / 2U, kAtlasTileSize / 2U) != 0U);
    DK_REQUIRE(first.pixel(kAtlasWidth + 10U, 0U) == 0U);
    DK_REQUIRE(first.pixel(0U, kAtlasHeight + 1U) == 0U);
    DK_REQUIRE(!TextureData{}.valid());
    DK_REQUIRE_EQ(TextureData{}.pixel(0U, 0U), 0U);

    const u32 shadow_tile = static_cast<u32>(TextureTile::Shadow);
    const u32 shadow_x = (shadow_tile % kAtlasColumns) * kAtlasTileSize;
    const u32 shadow_y = (shadow_tile / kAtlasColumns) * kAtlasTileSize;
    const Rgba shadow_center = first.sample_rgba(shadow_x + (kAtlasTileSize / 2U), shadow_y + (kAtlasTileSize / 2U));
    const Rgba shadow_corner = first.sample_rgba(shadow_x + 1U, shadow_y + 1U);
    DK_REQUIRE(shadow_center.a > 0.9F);
    DK_REQUIRE(shadow_corner.a < 0.2F);

    DK_REQUIRE_EQ(atlas_tile_uv(TextureTile::Checker), (Vec2{0.0F, 0.0F}));
    DK_REQUIRE_EQ(atlas_tile_uv(TextureTile::Grass), (Vec2{0.5F, 0.0F}));
    DK_REQUIRE_EQ(atlas_tile_uv(TextureTile::Stone), (Vec2{0.0F, 1.0F / 3.0F}));
    DK_REQUIRE_EQ(atlas_tile_uv(TextureTile::Sand), (Vec2{0.5F, 1.0F / 3.0F}));
    DK_REQUIRE_EQ(atlas_tile_uv(TextureTile::Shadow), (Vec2{0.0F, 2.0F / 3.0F}));
    DK_REQUIRE_EQ(atlas_tile_uv(TextureTile::Solid), (Vec2{0.5F, 2.0F / 3.0F}));

    for (const TextureTile tile : {TextureTile::Checker, TextureTile::Grass, TextureTile::Stone, TextureTile::Sand,
                                   TextureTile::Shadow, TextureTile::Solid}) {
        DK_REQUIRE(tile_pattern(tile, 7U, 11U) <= 255U);
    }
    DK_REQUIRE_EQ(tile_pattern(TextureTile::Shadow, 1U, 1U), 255U);
    DK_REQUIRE_EQ(tile_pattern(static_cast<TextureTile>(99), 1U, 1U), 255U);
}

DK_TEST_CASE(assets_font) {
    const TextureData font = make_font_atlas();
    DK_REQUIRE(font.valid());
    DK_REQUIRE_EQ(font.width, kFontAtlasWidth);
    DK_REQUIRE_EQ(font.height, kFontAtlasHeight);
    DK_REQUIRE_NEAR(font_atlas_width(), static_cast<f32>(kFontAtlasWidth), 1.0e-5);

    const Glyph letter = glyph_for('A');
    DK_REQUIRE(letter.supported);
    DK_REQUIRE_EQ(letter.width, kGlyphWidth);
    DK_REQUIRE(letter.x > 0U);
    DK_REQUIRE_EQ(glyph_for('a').x, letter.x);
    DK_REQUIRE(glyph_for(' ').supported);
    DK_REQUIRE(!glyph_for('~').supported);
    DK_REQUIRE(!glyph_for('\n').supported);
    DK_REQUIRE(glyph_for('0').supported);
    DK_REQUIRE(glyph_uv('A').x > 0.0F);
    DK_REQUIRE_EQ(glyph_uv('~').x, 0.0F);

    DK_REQUIRE_NEAR(font.sample_rgba(370U, 4U).a, 1.0, 1.0e-5);
    DK_REQUIRE_NEAR(font.sample_rgba(380U, 7U).a, 0.0, 1.0e-5);

    const Glyph glyph = glyph_for('#');
    bool has_pixel = false;
    for (u32 y = 0; y < kGlyphHeight; ++y) {
        for (u32 x = 0; x < kGlyphWidth; ++x) {
            if (font.pixel(glyph.x + x, y) != 0U) {
                has_pixel = true;
            }
        }
    }
    DK_REQUIRE(has_pixel);
}

DK_TEST_CASE(assets_obj_loader) {
    const std::string obj =
        "# quad\n"
        "v 0 0 0\n"
        "v 2 0 0\n"
        "v 2 2 0\n"
        "v 0 2 0\n"
        "vt 0 0\n"
        "vt 1 0\n"
        "vt 1 1\n"
        "vt 0 1\n"
        "vn 0 0 1\n"
        "f 1/1/1 2/2/1 3/3/1 4/4/1\n";
    std::string error = "set";
    const std::optional<MeshData> mesh = load_obj(obj, ObjLoadOptions{palette::kStone, 2.0F}, &error);
    DK_REQUIRE(mesh.has_value());
    DK_REQUIRE(error.empty());
    DK_REQUIRE_EQ(mesh->vertices.size(), 6U);
    DK_REQUIRE_EQ(mesh->indices.size(), 6U);
    DK_REQUIRE_EQ(mesh->triangle_count(), 2U);
    DK_REQUIRE(mesh->valid());
    DK_REQUIRE_NEAR(mesh->bounds.max.x, 4.0, 1.0e-5);
    DK_REQUIRE_NEAR(mesh->vertices.front().uv.x, 0.0, 1.0e-5);

    const MeshData fitted = scale_mesh_to_fit(*mesh, 2.0F);
    DK_REQUIRE_NEAR(std::max({fitted.bounds.extents().x, fitted.bounds.extents().y, fitted.bounds.extents().z}),
                    2.0,
                    1.0e-4);
    DK_REQUIRE_NEAR(fitted.bounds.center().x, 0.0, 1.0e-4);

    const std::optional<MeshData> generated_normals = load_obj("v 0 1 0\nv -1 0 0\nv 1 0 0\nf 1 2 3\n");
    DK_REQUIRE(generated_normals.has_value());
    DK_REQUIRE_NEAR(generated_normals->vertices.front().normal.z, 1.0, 1.0e-5);

    error = "set";
    DK_REQUIRE(!load_obj("", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!error.empty());
    DK_REQUIRE(!load_obj("v 0 0 0\nf 1 2 3\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 9\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1/9 2 3\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1//9 2 3\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("v 0 0\nf 1 2 3\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("vt 0\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("vn 0 0\n", ObjLoadOptions{}, &error).has_value());
    static_cast<void>(load_obj("v 0 0 0\nv 0 0 0\nv 0 0 0\nf 1 2 3\n", ObjLoadOptions{Rgba{}, 1.0F, true}));

    error = "set";
    DK_REQUIRE(!load_obj_file("/definitely/missing/model.obj", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(error.find("cannot open") != std::string::npos);
}

DK_TEST_CASE(assets_ppm_loader) {
    std::string error = "set";
    const std::optional<TextureData> ascii = load_ppm("P3\n2 1\n255\n255 0 0 0 255 0\n", &error);
    DK_REQUIRE(ascii.has_value());
    DK_REQUIRE(error.empty());
    DK_REQUIRE_EQ(ascii->width, 2U);
    DK_REQUIRE_EQ(ascii->height, 1U);
    DK_REQUIRE_EQ(ascii->sample_rgba(0U, 0U).r, 1.0F);
    DK_REQUIRE_EQ(ascii->sample_rgba(1U, 0U).g, 1.0F);
    DK_REQUIRE_EQ(ascii->sample_rgba(0U, 0U).a, 1.0F);

    std::string binary = "P6\n2 1\n255\n";
    binary.push_back(static_cast<char>(0));
    binary.push_back(static_cast<char>(128));
    binary.push_back(static_cast<char>(255));
    binary.push_back(static_cast<char>(255));
    binary.push_back(static_cast<char>(0));
    binary.push_back(static_cast<char>(0));
    const std::optional<TextureData> rgb = load_ppm(binary, &error);
    DK_REQUIRE(rgb.has_value());
    DK_REQUIRE_EQ(rgb->sample_rgba(0U, 0U).b, 1.0F);
    DK_REQUIRE_NEAR(rgb->sample_rgba(0U, 0U).g, 128.0 / 255.0, 1.0e-5);

    const TextureData resized = resize_texture(*ascii, 4U, 2U);
    DK_REQUIRE_EQ(resized.width, 4U);
    DK_REQUIRE_EQ(resized.height, 2U);
    DK_REQUIRE_EQ(resized.sample_rgba(0U, 0U).r, 1.0F);
    DK_REQUIRE_EQ(resize_texture(*ascii, 0U, 1U).width, 0U);
    DK_REQUIRE_EQ(resize_texture(TextureData{}, 1U, 1U).width, 0U);
    DK_REQUIRE_EQ(resize_texture(*ascii, 2U, 1U).width, 2U);

    error = "set";
    DK_REQUIRE(!load_ppm("P1\n1 1\n0\n", &error).has_value());
    DK_REQUIRE(!load_ppm("P3\nx 1\n255\n", &error).has_value());
    DK_REQUIRE(!load_ppm("P6\n0 1\n255\n", &error).has_value());
    DK_REQUIRE(!load_ppm("P6\n1 1\n0\n", &error).has_value());
    DK_REQUIRE(!load_ppm("P6\n1 1\n255\n", &error).has_value());
    DK_REQUIRE(!load_ppm("P3\n1 1\n255\n999 0 0\n", &error).has_value());
    DK_REQUIRE(!load_ppm("P3\n1 1\n255\n1 2\n", &error).has_value());
    DK_REQUIRE(!load_ppm("P3\n8193 1\n255\n", &error).has_value());
    DK_REQUIRE(!load_texture_file("/definitely/missing/texture.ppm", &error).has_value());
    DK_REQUIRE(!load_texture_file("/tmp/texture.png", &error).has_value());

    const auto temp = std::filesystem::temp_directory_path() / "domkrat3d-test-texture.ppm";
    {
        std::ofstream out(temp, std::ios::binary);
        out << "P3\n1 1\n255\n10 20 30\n";
    }
    const std::optional<TextureData> from_file = load_texture_file(temp, &error);
    DK_REQUIRE(from_file.has_value());
    DK_REQUIRE_EQ(from_file->sample_rgba(0U, 0U).r, 10.0F / 255.0F);
    std::filesystem::remove(temp);

    TextureOverrides overrides;
    DK_REQUIRE(overrides.empty());
    TextureData red;
    red.width = 1U;
    red.height = 1U;
    red.pixels = {255U, 0U, 0U, 255U};
    overrides.tiles[static_cast<usize>(TextureTile::Solid)] = red;
    DK_REQUIRE(!overrides.empty());
    const TextureData atlas = make_texture_atlas(&overrides);
    const Vec2 uv = atlas_tile_uv(TextureTile::Solid);
    const u32 sample_x = static_cast<u32>(uv.x * static_cast<f32>(atlas.width)) + 2U;
    const u32 sample_y = static_cast<u32>(uv.y * static_cast<f32>(atlas.height)) + 2U;
    DK_REQUIRE_EQ(atlas.sample_rgba(sample_x, sample_y).r, 1.0F);
    DK_REQUIRE_EQ(atlas.sample_rgba(sample_x, sample_y).g, 0.0F);
    static_cast<void>(make_texture_atlas());
}


DK_TEST_CASE(assets_loader_edge_cases) {
    std::string error;
    const std::optional<TextureData> commented = load_ppm("P3\n# comment\n1 1\n255\n10 20 30\n", &error);
    DK_REQUIRE(commented.has_value());
    std::string binary = "P6\r\n1 1\r\n255\r\n";
    binary.push_back(static_cast<char>(1));
    binary.push_back(static_cast<char>(2));
    binary.push_back(static_cast<char>(3));
    const std::optional<TextureData> crlf = load_ppm(binary, &error);
    DK_REQUIRE(crlf.has_value());
    DK_REQUIRE_EQ(crlf->sample_rgba(0U, 0U).r, 1.0F / 255.0F);

    const auto temp_pnm = std::filesystem::temp_directory_path() / "domkrat3d-test-texture.pnm";
    {
        std::ofstream out(temp_pnm, std::ios::binary);
        out << "P3\n1 1\n255\n30 20 10\n";
    }
    DK_REQUIRE(load_texture_file(temp_pnm, &error).has_value());
    std::filesystem::remove(temp_pnm);

    TextureOverrides invalid_override;
    invalid_override.tiles[static_cast<usize>(TextureTile::Sand)] = TextureData{};
    const TextureData atlas = make_texture_atlas(&invalid_override);
    DK_REQUIRE(atlas.valid());

    const std::optional<MeshData> negative =
        load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf -3 -2 -1\n", ObjLoadOptions{}, &error);
    DK_REQUIRE(negative.has_value());
    DK_REQUIRE_EQ(negative->vertices.size(), 3U);
    error = "set";
    DK_REQUIRE(!load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 0 1 2\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2\n", ObjLoadOptions{}, &error).has_value());
    DK_REQUIRE(!load_obj("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 /\n", ObjLoadOptions{}, &error).has_value());

    std::string huge = "v 0 0 0\nv 1 0 0\nv 0 1 0\n";
    for (u32 face = 0; face < 22000U; ++face) {
        huge += "f 1 2 3\n";
    }
    DK_REQUIRE(!load_obj(huge, ObjLoadOptions{}, &error).has_value());

    const std::optional<MeshData> nan_mesh =
        load_obj("v nan 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", ObjLoadOptions{}, &error);
    DK_REQUIRE(!nan_mesh.has_value());
    const std::optional<MeshData> infinite_mesh =
        load_obj("v 1e39 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", ObjLoadOptions{}, &error);
    DK_REQUIRE(!infinite_mesh.has_value());

    const MeshData empty;
    DK_REQUIRE(scale_mesh_to_fit(empty, 1.0F).vertices.empty());
    MeshData zero;
    zero.vertices = {{}, {}, {}};
    zero.indices = {0U, 1U, 2U};
    zero.recompute_bounds();
    DK_REQUIRE(scale_mesh_to_fit(zero, 0.0F).vertices.size() == 3U);
    DK_REQUIRE(scale_mesh_to_fit(zero, 1.0F).vertices.size() == 3U);
}
