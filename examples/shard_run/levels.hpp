#pragma once

#include <array>

#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/core/math.hpp"
#include "world_layout.hpp"

namespace shard_run {

struct LevelTheme {
    const char* name{"DUSK ISLE"};
    const char* tagline{"WARM DUSK / FLOATING RUINS"};
    dk::u64 seed_salt{0U};
    dk::u32 shard_count{8U};
    dk::f32 duration{90.0F};
    WorldStyle style{};
    dk::Rgba fog{dk::palette::kFog};
    dk::Rgba sky_zenith{dk::palette::kSkyZenith};
    dk::Rgba sun_color{dk::palette::kSun};
    dk::Vec3 sun_direction{-0.42F, -0.78F, -0.46F};
    dk::Rgba grass{dk::palette::kGrass};
    dk::Rgba stone{dk::palette::kStone};
    dk::Rgba accent{dk::palette::kShard};
    dk::f32 fog_start{18.0F};
    dk::f32 fog_end{64.0F};
    dk::f32 ambient{0.52F};
};

inline constexpr dk::u32 kLevelCount = 3U;

[[nodiscard]] auto level_at(dk::u32 index) noexcept -> const LevelTheme&;

}  // namespace shard_run
