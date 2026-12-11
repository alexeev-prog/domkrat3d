#include <cmath>

#include "domkrat3d/assets/palette.hpp"
#include "robot.hpp"

namespace shard_run {

namespace {

struct Limb {
    dk::Vec3 pivot{};
    dk::Vec3 size{};
    dk::f32 swing{0.0F};
};

auto limb_transform(dk::Vec3 root, dk::Quat root_rotation, const Limb& limb, dk::Rgba color) -> RobotPart {
    const dk::Quat swing = dk::from_axis_angle({1.0F, 0.0F, 0.0F}, limb.swing);
    const dk::Vec3 half{0.0F, -limb.size.y * 0.5F, 0.0F};
    RobotPart part{};
    part.transform.position = root + dk::rotate(root_rotation, limb.pivot + dk::rotate(swing, half));
    part.transform.rotation = dk::normalized(root_rotation * swing);
    part.transform.scale = limb.size;
    part.color = color;
    return part;
}

auto part_at(dk::Vec3 root, dk::Quat root_rotation, dk::Vec3 local, dk::Vec3 size, dk::Rgba color) -> RobotPart {
    RobotPart part{};
    part.transform.position = root + dk::rotate(root_rotation, local);
    part.transform.rotation = root_rotation;
    part.transform.scale = size;
    part.color = color;
    return part;
}

}  // namespace

auto build_robot_pose(const dk::Player& player, dk::f32 time) -> RobotPose {
    RobotPose pose{};
    const dk::f32 speed = player.horizontal_speed();
    const bool walking = speed > 0.25F;
    const dk::f32 phase = player.walk_phase();
    const dk::f32 bob = walking ? std::sin(phase * 2.0F) * 0.035F : std::sin(time * 1.8F) * 0.012F;
    const dk::Vec3 root = player.position() + dk::Vec3{0.0F, bob, 0.0F};
    const dk::Quat yaw = dk::from_axis_angle({0.0F, 1.0F, 0.0F}, player.facing_yaw());
    const dk::f32 pose_lean = player.climbing() ? 0.0F : (player.dashing() ? 0.24F : -player.lean());
    const dk::Quat lean = dk::from_axis_angle({0.0F, 0.0F, 1.0F}, pose_lean);
    const dk::Quat root_rotation = dk::normalized(yaw * lean);

    pose.parts[0] = part_at(root, root_rotation, {0.0F, 0.96F, 0.0F}, {0.74F, 0.80F, 0.44F}, dk::palette::kPlayer);
    pose.parts[1] = part_at(root, root_rotation, {0.0F, 1.53F, 0.0F}, {0.54F, 0.48F, 0.46F}, dk::palette::kPlayer);
    pose.parts[2] =
        part_at(root, root_rotation, {-0.13F, 1.57F, 0.235F}, {0.09F, 0.10F, 0.04F}, dk::palette::kPlayerAccent);
    pose.parts[3] =
        part_at(root, root_rotation, {0.13F, 1.57F, 0.235F}, {0.09F, 0.10F, 0.04F}, dk::palette::kPlayerAccent);

    RobotPart chest = part_at(root,
                              root_rotation,
                              {0.0F, 1.02F, 0.23F},
                              {0.20F, 0.22F, 0.035F},
                              dk::palette::kShard);
    chest.glow = true;
    pose.parts[8] = chest;

    dk::f32 leg_swing = 0.0F;
    dk::f32 arm_swing = 0.0F;
    if (player.climbing()) {
        leg_swing = std::sin(player.climb_progress() * 14.0F) * 0.55F;
        arm_swing = -1.15F;
    } else if (player.dashing()) {
        leg_swing = 0.42F;
        arm_swing = 0.82F;
    } else if (!player.grounded()) {
        leg_swing = 0.22F;
        arm_swing = -0.58F;
    } else if (walking) {
        leg_swing = std::sin(phase) * 0.62F;
        arm_swing = -leg_swing * 0.75F;
    } else {
        leg_swing = std::sin(time * 1.4F) * 0.02F;
        arm_swing = -leg_swing;
    }

    const Limb left_leg{{-0.18F, 0.64F, 0.0F}, {0.21F, 0.58F, 0.25F}, leg_swing};
    const Limb right_leg{{0.18F, 0.64F, 0.0F}, {0.21F, 0.58F, 0.25F}, -leg_swing};
    const Limb left_arm{{-0.47F, 1.24F, 0.0F}, {0.18F, 0.58F, 0.22F}, arm_swing};
    const Limb right_arm{{0.47F, 1.24F, 0.0F}, {0.18F, 0.58F, 0.22F}, -arm_swing};

    pose.parts[4] = limb_transform(root, root_rotation, left_arm, dk::palette::kPlayerAccent);
    pose.parts[5] = limb_transform(root, root_rotation, right_arm, dk::palette::kPlayerAccent);
    pose.parts[6] = limb_transform(root, root_rotation, left_leg, dk::palette::kPlayerAccent);
    pose.parts[7] = limb_transform(root, root_rotation, right_leg, dk::palette::kPlayerAccent);

    return pose;
}

}  // namespace shard_run
