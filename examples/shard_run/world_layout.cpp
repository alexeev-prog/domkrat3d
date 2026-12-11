#include <algorithm>
#include <cmath>
#include <string>

#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/core/random.hpp"
#include "world_layout.hpp"

namespace shard_run {

namespace {

auto distance_squared_2d(dk::Vec2 a, dk::Vec2 b) noexcept -> dk::f32 {
    const dk::f32 dx = a.x - b.x;
    const dk::f32 dz = a.y - b.y;
    return (dx * dx) + (dz * dz);
}

auto position_2d(dk::Vec3 point) noexcept -> dk::Vec2 {
    return {point.x, point.z};
}

auto blocked(dk::Vec2 point, dk::f32 margin, const std::vector<dk::CircleObstacle>& obstacles) noexcept -> bool {
    for (const dk::CircleObstacle& obstacle : obstacles) {
        const dk::f32 minimum = obstacle.radius + margin;
        if (distance_squared_2d(point, obstacle.center) < minimum * minimum) {
            return true;
        }
    }
    return false;
}

auto shard_position_clear(dk::Vec3 position,
                          dk::f32 arena_radius,
                          const std::vector<dk::CircleObstacle>& obstacles) noexcept -> bool {
    return inside_circle(position_2d(position), arena_radius - 0.85F) &&
           !blocked(position_2d(position), 0.55F, obstacles);
}

auto resolve_shard_positions(WorldLayout& layout) -> void {
    for (dk::usize index = 0; index < layout.shard_positions.size(); ++index) {
        dk::Vec3& shard = layout.shard_positions[index];
        if (shard_position_clear(shard, layout.arena_radius, layout.obstacles)) {
            continue;
        }
        const dk::f32 original_radius = dk::length(position_2d(shard));
        const dk::f32 original_angle = std::atan2(shard.x, shard.z);
        bool placed = false;
        for (dk::u32 attempt = 0; attempt < 48U && !placed; ++attempt) {
            const dk::f32 ring = static_cast<dk::f32>(attempt / 8U);
            const dk::f32 step = static_cast<dk::f32>(attempt % 8U);
            const dk::f32 sign = (attempt % 2U) == 0U ? 1.0F : -1.0F;
            const dk::f32 angle = original_angle + sign * step * 0.22F;
            const dk::f32 radius =
                dk::clamp(original_radius - ring * 0.55F, layout.arena_radius * 0.22F, layout.arena_radius - 0.9F);
            const dk::Vec3 candidate{std::sin(angle) * radius, shard.y, std::cos(angle) * radius};
            if (!shard_position_clear(candidate, layout.arena_radius, layout.obstacles)) {
                continue;
            }
            shard = candidate;
            placed = true;
        }
    }
}

}  // namespace

auto to_string(PropKind kind) noexcept -> const char* {
    switch (kind) {
        case PropKind::Pillar:
            return "pillar";
        case PropKind::Rock:
            return "rock";
        case PropKind::Tree:
            return "tree";
        case PropKind::Arch:
            return "arch";
        case PropKind::Crystal:
            return "crystal";
        case PropKind::DistantIsland:
            return "distant-island";
    }
    return "rock";
}

auto inside_circle(dk::Vec2 point, dk::f32 radius) noexcept -> bool {
    return dk::length_squared(point) <= radius * radius;
}

auto WorldLayout::valid() const -> bool {
    if (island_radius <= arena_radius || arena_radius <= 0.0F) {
        return false;
    }
    if (!inside_circle(position_2d(player_start), arena_radius)) {
        return false;
    }
    if (shard_positions.empty()) {
        return false;
    }
    for (const dk::Vec3& shard : shard_positions) {
        if (!inside_circle(position_2d(shard), arena_radius - 0.85F)) {
            return false;
        }
        if (blocked(position_2d(shard), 0.55F, obstacles)) {
            return false;
        }
    }
    for (const PropPlacement& prop : props) {
        if (prop.kind == PropKind::DistantIsland) {
            continue;
        }
        if (!inside_circle(position_2d(prop.position), island_radius - 0.5F)) {
            return false;
        }
    }
    return true;
}

auto WorldLayout::generate(dk::u64 seed, dk::u32 shard_count, WorldStyle style) -> WorldLayout {
    WorldLayout layout;
    layout.arena_radius = dk::clamp(style.arena_radius, 4.0F, 40.0F);
    layout.island_radius = std::max(style.island_radius, layout.arena_radius + 1.0F);
    layout.player_start = {0.0F, 0.0F, std::min(5.5F, layout.arena_radius * 0.46F)};

    dk::Random random(seed);
    const dk::u32 total_shards = dk::clamp(shard_count, 1U, 12U);
    const dk::f32 shard_limit = layout.arena_radius - 1.0F;

    for (dk::u32 index = 0; index < total_shards; ++index) {
        const dk::f32 base_angle = (static_cast<dk::f32>(index) / static_cast<dk::f32>(total_shards)) * dk::kTau;
        const dk::f32 angle = base_angle + random.range(-0.12F, 0.12F);
        const dk::f32 radius =
            style.shard_radius_base + (static_cast<dk::f32>(index % 3U) * style.shard_radius_step) +
            random.range(-style.shard_radius_jitter, style.shard_radius_jitter);
        dk::Vec3 position{std::sin(angle) * radius, 1.05F, std::cos(angle) * radius};
        if (distance_squared_2d(position_2d(position), position_2d(layout.player_start)) < 2.25F) {
            position.x += 2.0F;
        }
        position.x = dk::clamp(position.x, -shard_limit, shard_limit);
        position.z = dk::clamp(position.z, -shard_limit, shard_limit);
        layout.shard_positions.push_back(position);
    }

    for (dk::u32 index = 0; index < style.pillar_count; ++index) {
        const dk::f32 angle =
            (static_cast<dk::f32>(index) / static_cast<dk::f32>(std::max(style.pillar_count, 1U))) * dk::kTau + 0.22F;
        const dk::f32 radius = (layout.arena_radius * 0.68F) + random.range(-0.4F, 0.4F);
        const dk::f32 scale = random.range(0.9F, 1.15F);
        PropPlacement pillar{};
        pillar.kind = PropKind::Pillar;
        pillar.position = {std::sin(angle) * radius, 0.0F, std::cos(angle) * radius};
        pillar.scale = scale;
        pillar.yaw = random.range(0.0F, dk::kTau);
        pillar.tint = dk::palette::kStone;
        layout.props.push_back(pillar);
        layout.obstacles.push_back(
            {{pillar.position.x, pillar.position.z}, 0.55F * scale + 0.15F, 3.2F * scale, true});
    }

    for (dk::u32 index = 0; index < style.rock_count; ++index) {
        for (dk::u32 attempt = 0; attempt < 16U; ++attempt) {
            const dk::f32 angle = random.range(0.0F, dk::kTau);
            const dk::f32 radius =
                random.range(std::min(style.rock_radius_min, layout.arena_radius - 0.5F),
                             std::min(style.rock_radius_max, layout.arena_radius - 0.5F));
            const dk::Vec2 point{std::sin(angle) * radius, std::cos(angle) * radius};
            const dk::f32 scale = random.range(0.55F, 1.15F);
            if (blocked(point, 0.45F, layout.obstacles) ||
                distance_squared_2d(point, position_2d(layout.player_start)) < 2.4F) {
                continue;
            }
            bool near_shard = false;
            for (const dk::Vec3& shard : layout.shard_positions) {
                if (distance_squared_2d(point, position_2d(shard)) < 2.56F) {
                    near_shard = true;
                    break;
                }
            }
            if (near_shard) {
                continue;
            }
            PropPlacement rock{};
            rock.kind = PropKind::Rock;
            rock.position = {point.x, 0.0F, point.y};
            rock.scale = scale;
            rock.yaw = random.range(0.0F, dk::kTau);
            rock.tint = dk::palette::kStone * random.range(0.88F, 1.05F);
            layout.props.push_back(rock);
            layout.obstacles.push_back({point, (0.65F * scale) + 0.1F, 1.05F * scale, true});
            break;
        }
    }

    for (dk::u32 index = 0; index < style.tree_count; ++index) {
        const dk::f32 angle = random.range(0.0F, dk::kTau);
        const dk::f32 radius = random.range(layout.arena_radius * 0.85F, layout.arena_radius * 1.02F);
        const dk::f32 scale = random.range(0.9F, 1.25F);
        PropPlacement tree{};
        tree.kind = PropKind::Tree;
        tree.position = {std::sin(angle) * radius, 0.0F, std::cos(angle) * radius};
        tree.scale = scale;
        tree.yaw = random.range(0.0F, dk::kTau);
        tree.tint = dk::Rgba{};
        layout.props.push_back(tree);
        layout.obstacles.push_back({{tree.position.x, tree.position.z}, 0.32F});
    }

    const dk::f32 arch_z = -layout.arena_radius * 0.87F;
    PropPlacement arch{};
    arch.kind = PropKind::Arch;
    arch.position = {0.0F, 0.0F, arch_z};
    arch.scale = 1.0F;
    arch.yaw = 0.0F;
    arch.tint = dk::palette::kStone;
    layout.props.push_back(arch);
    layout.obstacles.push_back({{-1.48F, arch_z}, 0.32F});
    layout.obstacles.push_back({{1.48F, arch_z}, 0.32F});

    for (dk::u32 index = 0; index < 3U; ++index) {
        const dk::f32 angle = (static_cast<dk::f32>(index) / 3.0F) * dk::kTau + 0.9F;
        const dk::f32 radius = random.range(layout.arena_radius * 0.46F, layout.arena_radius * 0.75F);
        PropPlacement crystal{};
        crystal.kind = PropKind::Crystal;
        crystal.position = {std::sin(angle) * radius, 0.75F, std::cos(angle) * radius};
        crystal.scale = random.range(0.6F, 0.9F);
        crystal.yaw = random.range(0.0F, dk::kTau);
        crystal.tint = dk::palette::kShard;
        layout.props.push_back(crystal);
    }

    for (dk::u32 index = 0; index < 4U; ++index) {
        const dk::f32 angle = (static_cast<dk::f32>(index) / 4.0F) * dk::kTau + 1.7F;
        const dk::f32 radius = (layout.arena_radius * 4.5F) + random.range(-4.0F, 6.0F);
        PropPlacement distant{};
        distant.kind = PropKind::DistantIsland;
        distant.position = {std::sin(angle) * radius, random.range(1.0F, 3.5F), std::cos(angle) * radius};
        distant.scale = random.range(0.35F, 0.46F);
        distant.yaw = random.range(0.0F, dk::kTau);
        distant.tint = dk::palette::kStoneDark;
        layout.props.push_back(distant);
    }

    resolve_shard_positions(layout);
    return layout;
}  // GCOVR_EXCL_LINE

}  // namespace shard_run
