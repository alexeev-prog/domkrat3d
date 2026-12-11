#include <cmath>
#include <limits>
#include <string>

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/assets/mesh_factory.hpp"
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
    DK_REQUIRE_EQ(rock.triangle_count(), 20U);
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
    DK_REQUIRE_EQ(library.at(rock).triangle_count(), 20U);
    DK_REQUIRE_EQ(library.entries().size(), 2U);
    DK_REQUIRE_THROWS(library.at(99U), std::out_of_range);
    DK_REQUIRE_THROWS(library.name(99U), std::out_of_range);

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
    const Rgba shadow_center = first.sample_rgba(shadow_x + 32U, shadow_y + 32U);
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
