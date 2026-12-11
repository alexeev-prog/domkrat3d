#include "levels.hpp"

namespace shard_run {

namespace {

auto make_levels() -> std::array<LevelTheme, kLevelCount> {
    std::array<LevelTheme, kLevelCount> levels{};

    LevelTheme dusk{};
    dusk.name = "DUSK ISLE";
    dusk.tagline = "WARM DUSK / FLOATING RUINS";
    dusk.seed_salt = 0U;
    dusk.shard_count = 8U;
    dusk.duration = 90.0F;
    dusk.style = WorldStyle{};
    dusk.fog = dk::palette::kFog;
    dusk.sky_zenith = dk::palette::kSkyZenith;
    dusk.sun_color = dk::palette::kSun;
    dusk.sun_direction = {-0.42F, -0.78F, -0.46F};
    dusk.grass = dk::palette::kGrass;
    dusk.stone = dk::palette::kStone;
    dusk.accent = dk::palette::kShard;
    dusk.fog_start = 18.0F;
    dusk.fog_end = 64.0F;
    dusk.ambient = 0.52F;
    levels[0] = dusk;

    LevelTheme frost{};
    frost.name = "FROST REEF";
    frost.tagline = "COLD LIGHT / BROKEN COLONNADE";
    frost.seed_salt = 0x9E3779B97F4A7C15ULL;
    frost.shard_count = 8U;
    frost.duration = 100.0F;
    frost.style.island_radius = 12.6F;
    frost.style.arena_radius = 10.6F;
    frost.style.shard_radius_base = 4.0F;
    frost.style.shard_radius_step = 1.45F;
    frost.style.shard_radius_jitter = 0.3F;
    frost.style.rock_radius_min = 3.0F;
    frost.style.rock_radius_max = 10.0F;
    frost.style.rock_count = 14U;
    frost.style.tree_count = 4U;
    frost.style.pillar_count = 7U;
    frost.fog = dk::Rgba::from_hex(0x9EC7D8);
    frost.sky_zenith = dk::Rgba::from_hex(0x14213D);
    frost.sun_color = dk::Rgba::from_hex(0xDCEBFF);
    frost.sun_direction = {-0.30F, -0.72F, -0.62F};
    frost.grass = dk::Rgba::from_hex(0x7FA3A8);
    frost.stone = dk::Rgba::from_hex(0xB7C6D4);
    frost.accent = dk::Rgba::from_hex(0x8FF3FF);
    frost.fog_start = 14.0F;
    frost.fog_end = 52.0F;
    frost.ambient = 0.58F;
    levels[1] = frost;

    LevelTheme ember{};
    ember.name = "EMBER CALDERA";
    ember.tagline = "ASH / NARROW LEDGES / LAST LIGHT";
    ember.seed_salt = 0x51ED270B3A9F1D2DULL;
    ember.shard_count = 8U;
    ember.duration = 80.0F;
    ember.style.island_radius = 11.4F;
    ember.style.arena_radius = 9.8F;
    ember.style.shard_radius_base = 3.8F;
    ember.style.shard_radius_step = 1.35F;
    ember.style.shard_radius_jitter = 0.28F;
    ember.style.rock_radius_min = 2.8F;
    ember.style.rock_radius_max = 9.2F;
    ember.style.rock_count = 18U;
    ember.style.tree_count = 2U;
    ember.style.pillar_count = 8U;
    ember.fog = dk::Rgba::from_hex(0xC96B4A);
    ember.sky_zenith = dk::Rgba::from_hex(0x24101C);
    ember.sun_color = dk::Rgba::from_hex(0xFFB066);
    ember.sun_direction = {-0.55F, -0.70F, -0.30F};
    ember.grass = dk::Rgba::from_hex(0x7A5C46);
    ember.stone = dk::Rgba::from_hex(0x6B5B5F);
    ember.accent = dk::Rgba::from_hex(0xFFB347);
    ember.fog_start = 12.0F;
    ember.fog_end = 45.0F;
    ember.ambient = 0.42F;
    levels[2] = ember;

    return levels;
}

}  // namespace

auto level_at(dk::u32 index) noexcept -> const LevelTheme& {
    static const std::array<LevelTheme, kLevelCount> levels = make_levels();
    return levels[index < kLevelCount ? index : 0U];
}

}  // namespace shard_run
