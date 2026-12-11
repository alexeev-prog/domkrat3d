#include <algorithm>
#include <cmath>

#include "domkrat3d/assets/mesh_factory.hpp"
#include "domkrat3d/assets/palette.hpp"
#include "hud.hpp"
#include "robot.hpp"
#include "shard_run_game.hpp"

namespace shard_run {

namespace {

auto yaw_rotation(dk::f32 yaw) noexcept -> dk::Quat {
    return dk::from_axis_angle({0.0F, 1.0F, 0.0F}, yaw);
}

auto scaled_transform(dk::Vec3 position, dk::f32 yaw, dk::f32 scale) noexcept -> dk::Transform {
    dk::Transform transform{};
    transform.position = position;
    transform.rotation = yaw_rotation(yaw);
    transform.scale = {scale, scale, scale};
    return transform;
}

}  // namespace

ShardRunGame::ShardRunGame(dk::u64 seed, dk::PostFxSettings post, bool auto_start)
    : logic_(seed)
    , post_(post)
    , auto_start_(auto_start) {}

void ShardRunGame::on_start() {
    library_ = dk::make_standard_library();
    library_.add("pillar", dk::make_tapered_cylinder(0.55F, 0.42F, 3.2F, 6, dk::Rgba{}));
    library_.add("shard", dk::make_octahedron(0.32F, dk::Rgba{}));
    library_.add("shard_core", dk::make_octahedron(0.13F, dk::Rgba{}));

    island_ = *library_.find("island");
    box_ = *library_.find("box");
    rock_ = *library_.find("rock");
    tree_ = *library_.find("tree");
    arch_ = *library_.find("arch");
    pillar_ = *library_.find("pillar");
    octahedron_ = *library_.find("octahedron");
    shard_ = *library_.find("shard");
    shard_core_ = *library_.find("shard_core");
    shadow_ = *library_.find("shadow");

    if (auto_start_) {
        logic_.start();
    }
}

auto ShardRunGame::mesh_library() const noexcept -> const dk::MeshLibrary& {
    return library_;
}

void ShardRunGame::update(const dk::InputState& input, dk::f32 delta_seconds) {
    time_ += delta_seconds;
    GameInput game_input{};
    game_input.player.move = {input.axis(dk::Key::A, dk::Key::D), input.axis(dk::Key::S, dk::Key::W)};
    game_input.player.jump = input.was_pressed(dk::Key::Space);
    game_input.player.sprint = input.is_down(dk::Key::LeftShift);
    game_input.look.x = (input.is_mouse_down(dk::MouseButton::Left) ? input.mouse_delta_x : 0.0F) +
                        (input.axis(dk::Key::Q, dk::Key::E) * 220.0F * delta_seconds);
    game_input.look.y = input.is_mouse_down(dk::MouseButton::Left) ? -input.mouse_delta_y : 0.0F;
    game_input.restart = input.was_pressed(dk::Key::R);
    game_input.confirm = input.was_pressed(dk::Key::Enter) || input.was_pressed(dk::Key::Space);
    logic_.update(delta_seconds, game_input);
}

auto ShardRunGame::shadow_material() const noexcept -> dk::Material {
    dk::Material material{};
    material.tile = dk::TextureTile::Shadow;
    material.unlit = true;
    material.alpha_blend = true;
    material.tint = dk::palette::kShadow;
    return material;
}

void ShardRunGame::add_world(dk::Frame& frame) {
    dk::Scene& scene = frame.scene;
    dk::Material island_material = dk::Material::lit(dk::TextureTile::Grass);
    island_material.uv_scale = 2.5F;
    scene.add_instance({island_, dk::Transform{}, island_material});

    for (const PropPlacement& prop : logic_.layout().props) {
        dk::Instance instance{};
        instance.transform = scaled_transform(prop.position, prop.yaw, prop.scale);
        instance.material.tint = prop.tint;
        switch (prop.kind) {
            case PropKind::Pillar:
                instance.mesh = pillar_;
                instance.material.tile = dk::TextureTile::Sand;
                scene.add_instance(instance);
                scene.add_instance(
                    {shadow_,
                     scaled_transform({prop.position.x, 0.02F, prop.position.z}, 0.0F, 1.4F * prop.scale),
                     shadow_material()});
                break;
            case PropKind::Rock:
                instance.mesh = rock_;
                instance.material.tile = dk::TextureTile::Stone;
                scene.add_instance(instance);
                scene.add_instance(
                    {shadow_,
                     scaled_transform({prop.position.x, 0.02F, prop.position.z}, 0.0F, 1.8F * prop.scale),
                     shadow_material()});
                break;
            case PropKind::Tree:
                instance.mesh = tree_;
                instance.material.tile = dk::TextureTile::Grass;
                scene.add_instance(instance);
                scene.add_instance(
                    {shadow_,
                     scaled_transform({prop.position.x, 0.02F, prop.position.z}, 0.0F, 1.7F * prop.scale),
                     shadow_material()});
                break;
            case PropKind::Arch:
                instance.mesh = arch_;
                instance.material.tile = dk::TextureTile::Stone;
                scene.add_instance(instance);
                break;
            case PropKind::Crystal:
                instance.mesh = octahedron_;
                instance.material = dk::Material::glow(prop.tint);
                scene.add_instance(instance);
                break;
            case PropKind::DistantIsland:
                instance.mesh = island_;
                instance.material.tile = dk::TextureTile::Stone;
                instance.material.tint = prop.tint;
                scene.add_instance(instance);
                break;
        }
    }
}

void ShardRunGame::add_shards(dk::Frame& frame) {
    const dk::f32 spin = time_ * 1.6F;
    for (const Shard& shard : logic_.shards()) {
        if (shard.collected) {
            continue;
        }
        const dk::f32 bob = std::sin((time_ * 2.1F) + shard.phase) * 0.17F;
        const dk::Vec3 position = shard.position + dk::Vec3{0.0F, bob, 0.0F};
        dk::Transform transform{};
        transform.position = position;
        transform.rotation = yaw_rotation(spin + shard.phase);
        frame.scene.add_instance({shard_, transform, dk::Material::glow(dk::palette::kShard)});

        dk::Transform core_transform = transform;
        core_transform.scale = {0.5F, 0.5F, 0.5F};
        frame.scene.add_instance({shard_core_, core_transform, dk::Material::glow(dk::palette::kShardCore)});

        frame.scene.add_instance({shadow_,
                                  scaled_transform({shard.position.x, 0.02F, shard.position.z}, 0.0F, 0.9F),
                                  shadow_material()});
    }
}

void ShardRunGame::add_player(dk::Frame& frame) {
    const RobotPose pose = build_robot_pose(logic_.player(), time_);
    for (const RobotPart& part : pose.parts) {
        dk::Material material =
            part.glow ? dk::Material::glow(part.color) : dk::Material::lit(dk::TextureTile::Solid);
        material.tint = part.color;
        frame.scene.add_instance({box_, part.transform, material});
    }
    frame.scene.add_instance(
        {shadow_,
         scaled_transform({logic_.player().position().x, 0.02F, logic_.player().position().z}, 0.0F, 1.3F),
         shadow_material()});
}

void ShardRunGame::add_particles(dk::Frame& frame) {
    for (const dk::Particle& particle : logic_.particles().particles()) {
        const dk::f32 fade = 1.0F - particle.normalized_age();
        dk::Material material = dk::Material::glow(particle.color.with_alpha(fade));
        material.alpha_blend = true;
        dk::Transform transform{};
        transform.position = particle.position;
        transform.scale = {particle.size, particle.size, particle.size};
        frame.scene.add_instance({box_, transform, material});
    }
}

void ShardRunGame::add_lights(dk::Frame& frame) {
    const dk::Vec3 player_position = logic_.player().position();
    dk::PointLight player_light{};
    player_light.position = player_position + dk::Vec3{0.0F, 1.6F, 0.0F};
    player_light.color = dk::Rgba{1.0F, 0.82F, 0.62F, 1.0F};
    player_light.intensity = 0.55F;
    player_light.radius = 5.0F;
    static_cast<void>(frame.scene.add_point_light(player_light));

    dk::u32 added = 1U;
    for (const Shard& shard : logic_.shards()) {
        if (shard.collected || added >= dk::kMaxPointLights) {
            continue;
        }
        dk::PointLight light{};
        light.position = shard.position + dk::Vec3{0.0F, 0.4F, 0.0F};
        light.color = dk::palette::kShard;
        light.intensity = 1.15F;
        light.radius = 4.8F;
        static_cast<void>(frame.scene.add_point_light(light));
        ++added;
    }
}

void ShardRunGame::build_frame(dk::Frame& frame) {
    frame.clear();
    frame.post = post_;
    frame.post.flash = logic_.flash();
    frame.post.fade = logic_.fade();

    dk::Scene& scene = frame.scene;
    scene.camera = logic_.phase() == GamePhase::Title ? logic_.title_camera() : logic_.rig().camera();
    scene.fog = {dk::palette::kFog, 18.0F, 64.0F};
    scene.sun = {dk::Vec3{-0.42F, -0.78F, -0.46F}, dk::Rgba{1.0F, 0.84F, 0.66F, 1.0F}, 1.15F};

    add_world(frame);
    add_shards(frame);
    add_player(frame);
    add_particles(frame);
    add_lights(frame);

    build_hud(frame.ui,
              logic_,
              static_cast<dk::f32>(frame.context.virtual_width),
              static_cast<dk::f32>(frame.context.virtual_height));
}

}  // namespace shard_run
