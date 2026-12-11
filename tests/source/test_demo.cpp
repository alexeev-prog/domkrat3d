#include <cmath>
#include <limits>
#include <memory>
#include <string>

#include "domkrat3d/assets/mesh_factory.hpp"
#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/engine/game.hpp"
#include "domkrat3d/render/null_renderer.hpp"
#include "domkrat3d/render/post_fx.hpp"
#include "game_logic.hpp"
#include "hud.hpp"
#include "levels.hpp"
#include "menu.hpp"
#include "robot.hpp"
#include "shard_run_game.hpp"
#include "support/test_framework.hpp"
#include "world_layout.hpp"

using namespace dk;
using namespace shard_run;

DK_TEST_CASE(demo_world_layout) {
    const WorldLayout layout = WorldLayout::generate(42U, 8U);
    DK_REQUIRE(layout.valid());
    DK_REQUIRE_EQ(layout.shard_positions.size(), 8U);
    DK_REQUIRE(!layout.obstacles.empty());
    DK_REQUIRE(layout.props.size() > 10U);
    DK_REQUIRE_EQ(layout.player_start, (Vec3{0.0F, 0.0F, 5.5F}));

    const WorldLayout same = WorldLayout::generate(42U, 8U);
    DK_REQUIRE_EQ(same.shard_positions.front(), layout.shard_positions.front());
    DK_REQUIRE_EQ(same.props.size(), layout.props.size());

    const WorldLayout different = WorldLayout::generate(43U, 8U);
    DK_REQUIRE(different.shard_positions.front() != layout.shard_positions.front());

    DK_REQUIRE_EQ(WorldLayout::generate(1U, 0U).shard_positions.size(), 1U);
    DK_REQUIRE_EQ(WorldLayout::generate(1U, 99U).shard_positions.size(), 12U);

    DK_REQUIRE(inside_circle({0.0F, 0.0F}, 1.0F));
    DK_REQUIRE(!inside_circle({2.0F, 0.0F}, 1.0F));

    DK_REQUIRE_EQ(std::string(to_string(PropKind::Pillar)), std::string("pillar"));
    DK_REQUIRE_EQ(std::string(to_string(PropKind::Rock)), std::string("rock"));
    DK_REQUIRE_EQ(std::string(to_string(PropKind::Tree)), std::string("tree"));
    DK_REQUIRE_EQ(std::string(to_string(PropKind::Arch)), std::string("arch"));
    DK_REQUIRE_EQ(std::string(to_string(PropKind::Crystal)), std::string("crystal"));
    DK_REQUIRE_EQ(std::string(to_string(PropKind::DistantIsland)), std::string("distant-island"));
    DK_REQUIRE_EQ(std::string(to_string(static_cast<PropKind>(99))), std::string("rock"));

    WorldLayout broken = layout;
    broken.island_radius = broken.arena_radius;
    DK_REQUIRE(!broken.valid());
    broken = layout;
    broken.player_start = {100.0F, 0.0F, 100.0F};
    DK_REQUIRE(!broken.valid());
    broken = layout;
    broken.shard_positions.clear();
    DK_REQUIRE(!broken.valid());
    broken = layout;
    broken.shard_positions[0] = {100.0F, 1.0F, 0.0F};
    DK_REQUIRE(!broken.valid());
    broken = layout;
    broken.shard_positions[0] = {broken.obstacles[0].center.x, 1.0F, broken.obstacles[0].center.y};
    DK_REQUIRE(!broken.valid());
    broken = layout;
    broken.props.push_back({{}, {100.0F, 0.0F, 0.0F}, 1.0F, 0.0F, {}});
    DK_REQUIRE(!broken.valid());
    broken = layout;
    broken.props.push_back({PropKind::DistantIsland, {100.0F, 0.0F, 0.0F}, 1.0F, 0.0F, {}});
    DK_REQUIRE(broken.valid());
}

DK_TEST_CASE(demo_every_shard_is_reachable) {
    for (u64 seed = 1U; seed <= 24U; ++seed) {
        WorldLayout layout = WorldLayout::generate(seed * 7919U, 8U);
        DK_REQUIRE(layout.valid());

        ShardRunLogic logic(seed * 7919U, GameConfig{120.0F, 8U});
        logic.start();
        for (usize index = 0; index < logic.shards().size(); ++index) {
            const Vec3 shard = logic.shards()[index].position;
            bool placed = false;
            for (u32 step = 0; step < 32U && !placed; ++step) {
                const f32 angle = (static_cast<f32>(step) / 32.0F) * kTau;
                for (f32 distance : {1.0F, 1.35F, 1.65F}) {
                    const Vec3 stand{shard.x + (std::sin(angle) * distance),
                                     shard.y,
                                     shard.z + (std::cos(angle) * distance)};
                    const Vec2 flat{stand.x, stand.z};
                    if (!inside_circle(flat, layout.arena_radius - kPlayerCollisionRadius - 0.02F)) {
                        continue;
                    }
                    bool blocked_by_obstacle = false;
                    for (const CircleObstacle& obstacle : layout.obstacles) {
                        const f32 minimum = obstacle.radius + kPlayerCollisionRadius + 0.02F;
                        if (length(flat - obstacle.center) < minimum) {
                            blocked_by_obstacle = true;
                            break;
                        }
                    }
                    if (blocked_by_obstacle) {
                        continue;
                    }
                    logic.teleport_player(stand);
                    logic.update(1.0F / 60.0F, GameInput{});
                    DK_REQUIRE(logic.shards()[index].collected);
                    placed = true;
                    break;
                }
            }
            DK_REQUIRE(placed);
        }
        DK_REQUIRE(logic.phase() == GamePhase::Won);
        DK_REQUIRE_EQ(logic.collected(), 8U);
    }
}

DK_TEST_CASE(demo_game_phases) {
    ShardRunLogic logic(7U, GameConfig{90.0F, 8U});
    DK_REQUIRE(logic.phase() == GamePhase::Title);
    DK_REQUIRE_EQ(std::string(to_string(GamePhase::Title)), std::string("title"));
    DK_REQUIRE_EQ(std::string(to_string(GamePhase::Playing)), std::string("playing"));
    DK_REQUIRE_EQ(std::string(to_string(GamePhase::Won)), std::string("won"));
    DK_REQUIRE_EQ(std::string(to_string(GamePhase::Lost)), std::string("lost"));
    DK_REQUIRE_EQ(std::string(to_string(static_cast<GamePhase>(99))), std::string("title"));

    const f32 fade_start = logic.fade();
    logic.update(0.016F, GameInput{});
    DK_REQUIRE(logic.title_time() > 0.0F);
    DK_REQUIRE(logic.fade() <= fade_start);

    GameInput confirm{};
    confirm.confirm = true;
    logic.update(1.0F / 60.0F, confirm);
    DK_REQUIRE(logic.phase() == GamePhase::Playing);
    DK_REQUIRE_EQ(logic.collected(), 0U);
    DK_REQUIRE_EQ(logic.total(), 8U);
    DK_REQUIRE_NEAR(logic.time_left(), 90.0, 0.2);
    DK_REQUIRE(logic.player().position() == logic.layout().player_start);

    GameInput restart{};
    restart.restart = true;
    logic.update(1.0F / 60.0F, restart);
    DK_REQUIRE(logic.phase() == GamePhase::Playing);
    DK_REQUIRE_NEAR(logic.elapsed(), 0.0, 1.0e-5);
}

DK_TEST_CASE(demo_collect_and_win) {
    ShardRunLogic logic(11U, GameConfig{90.0F, 3U});
    logic.start();
    DK_REQUIRE_EQ(logic.total(), 3U);

    logic.teleport_player(logic.shards()[0].position);
    logic.update(1.0F / 60.0F, GameInput{});
    DK_REQUIRE_EQ(logic.collected(), 1U);
    DK_REQUIRE(logic.shards()[0].collected);
    DK_REQUIRE(logic.flash() > 0.0F);
    DK_REQUIRE(logic.particles().alive_count() > 0U);
    logic.update(1.0F / 60.0F, GameInput{});
    DK_REQUIRE_EQ(logic.collected(), 1U);

    for (usize index = 1; index < logic.shards().size(); ++index) {
        logic.teleport_player(logic.shards()[index].position);
        logic.update(1.0F / 60.0F, GameInput{});
    }
    DK_REQUIRE(logic.phase() == GamePhase::Won);
    DK_REQUIRE_EQ(logic.collected(), 3U);
    DK_REQUIRE(logic.best_elapsed() > 0.0F);
    DK_REQUIRE(logic.rig().trauma() > 0.0F);

    GameInput confirm{};
    confirm.confirm = true;
    logic.update(1.0F / 60.0F, confirm);
    DK_REQUIRE(logic.phase() == GamePhase::Playing);
    DK_REQUIRE_EQ(logic.collected(), 0U);
}

DK_TEST_CASE(demo_time_loss_and_restart) {
    ShardRunLogic logic(3U, GameConfig{0.05F, 1U});
    DK_REQUIRE_NEAR(logic.duration(), 1.0, 1.0e-5);
    logic.start();
    for (int index = 0; index < 12; ++index) {
        logic.update(0.1F, GameInput{});
    }
    DK_REQUIRE(logic.phase() == GamePhase::Lost);
    DK_REQUIRE_EQ(logic.time_left(), 0.0F);

    GameInput restart{};
    restart.restart = true;
    logic.update(1.0F / 60.0F, restart);
    DK_REQUIRE(logic.phase() == GamePhase::Playing);
    DK_REQUIRE_NEAR(logic.time_left(), 1.0, 1.0e-5);

    logic.update(std::numeric_limits<f32>::quiet_NaN(), GameInput{});
    logic.update(-1.0F, GameInput{});
    DK_REQUIRE(logic.phase() == GamePhase::Playing);

    logic.reset_to_title();
    DK_REQUIRE(logic.phase() == GamePhase::Title);
    DK_REQUIRE_EQ(logic.title_time(), 0.0F);
}

DK_TEST_CASE(demo_camera) {
    ShardRunLogic logic(5U);
    const Camera title = logic.title_camera();
    DK_REQUIRE(std::isfinite(title.position.x));
    DK_REQUIRE(title.position.y > 4.0F);
    DK_REQUIRE(title.target.y < title.position.y);

    logic.update(1.0F, GameInput{});
    const Camera later_title = logic.title_camera();
    DK_REQUIRE(length(later_title.position - title.position) > 0.0F);

    logic.start();
    GameInput look{};
    look.look = {100.0F, 20.0F};
    logic.update(1.0F / 60.0F, look);
    DK_REQUIRE(std::isfinite(logic.rig().camera().position.x));
    DK_REQUIRE(logic.rig().yaw() != 0.0F);

    logic.teleport_player({2.0F, 0.0F, 2.0F});
    DK_REQUIRE_EQ(logic.player().position(), (Vec3{2.0F, 0.0F, 2.0F}));
    DK_REQUIRE(std::isfinite(logic.rig().camera().position.x));
}

DK_TEST_CASE(demo_landing_impact) {
    ShardRunLogic logic(31U, GameConfig{90.0F, 2U});
    logic.start();
    GameInput jump{};
    jump.player.jump = true;
    logic.update(1.0F / 60.0F, jump);
    jump.player.jump = false;
    for (int index = 0; index < 120; ++index) {
        logic.update(1.0F / 60.0F, jump);
    }
    DK_REQUIRE(logic.player().grounded());
    DK_REQUIRE(logic.rig().trauma() >= 0.0F);
}

DK_TEST_CASE(demo_robot_pose) {
    Player player;
    player.spawn({0.0F, 0.0F, 0.0F});
    const RobotPose idle = build_robot_pose(player, 0.0F);
    DK_REQUIRE_EQ(idle.parts.size(), 9U);
    for (const RobotPart& part : idle.parts) {
        DK_REQUIRE(std::isfinite(part.transform.position.x));
        DK_REQUIRE(std::isfinite(part.transform.position.y));
        DK_REQUIRE(std::isfinite(part.transform.position.z));
        DK_REQUIRE(part.transform.scale.x > 0.0F);
    }
    DK_REQUIRE(idle.parts[0].transform.position.y > 0.5F);
    DK_REQUIRE(idle.parts[2].transform.position.x < idle.parts[3].transform.position.x);
    DK_REQUIRE(idle.parts[2].transform.position.z > idle.parts[0].transform.position.z);
    DK_REQUIRE(idle.parts[8].glow);

    PlayerInput input{};
    input.move = {0.0F, 1.0F};
    for (int index = 0; index < 40; ++index) {
        player.update(1.0F / 60.0F, input, 0.0F, 20.0F, {});
    }
    const RobotPose walking = build_robot_pose(player, 1.0F);
    DK_REQUIRE(walking.parts[6].transform.rotation.x != 0.0F);

    Player jumping;
    jumping.spawn({0.0F, 0.0F, 0.0F});
    PlayerInput jump{};
    jump.jump = true;
    jumping.update(1.0F / 60.0F, jump, 0.0F, 20.0F, {});
    const RobotPose air = build_robot_pose(jumping, 1.0F);
    DK_REQUIRE(!jumping.grounded());
    DK_REQUIRE(air.parts[4].transform.rotation.x != air.parts[5].transform.rotation.x);

    Player idle_player;
    idle_player.spawn({0.0F, 0.0F, 0.0F});
    const RobotPose idle_later = build_robot_pose(idle_player, 2.5F);
    DK_REQUIRE(idle_later.parts[0].transform.position.y != idle.parts[0].transform.position.y);
}

DK_TEST_CASE(demo_hud) {
    ShardRunLogic title_logic(1U);
    DK_REQUIRE_EQ(hud_score_text(title_logic), std::string("SHARDS 0/8"));
    DK_REQUIRE(hud_timer_text(title_logic).find("TIME") == 0U);
    DK_REQUIRE_EQ(std::string(hud_phase_title(GamePhase::Title)), std::string("SHARD RUN"));
    DK_REQUIRE_EQ(std::string(hud_phase_title(GamePhase::Playing)), std::string("SHARD RUN"));
    DK_REQUIRE_EQ(std::string(hud_phase_title(GamePhase::Won)), std::string("ALL SHARDS FOUND"));
    DK_REQUIRE_EQ(std::string(hud_phase_title(GamePhase::Lost)), std::string("TIME UP"));
    DK_REQUIRE_EQ(std::string(hud_phase_title(static_cast<GamePhase>(99))), std::string("SHARD RUN"));

    UiBatch ui;
    build_hud(ui, title_logic, 640.0F, 360.0F);
    DK_REQUIRE(ui.quad_count() > 20U);
    ui.clear();

    title_logic.start();
    build_hud(ui, title_logic, 640.0F, 360.0F);
    DK_REQUIRE(ui.quad_count() > 20U);
    ui.clear();

    ShardRunLogic lost(2U, GameConfig{0.05F, 1U});
    lost.start();
    for (int index = 0; index < 12; ++index) {
        lost.update(0.1F, GameInput{});
    }
    DK_REQUIRE(lost.phase() == GamePhase::Lost);
    build_hud(ui, lost, 640.0F, 360.0F);
    DK_REQUIRE(ui.quad_count() > 20U);
    ui.clear();

    ShardRunLogic won(3U, GameConfig{90.0F, 1U});
    won.start();
    won.teleport_player(won.shards()[0].position);
    won.update(1.0F / 60.0F, GameInput{});
    DK_REQUIRE(won.phase() == GamePhase::Won);
    build_hud(ui, won, 640.0F, 360.0F);
    DK_REQUIRE(ui.quad_count() > 20U);

    UiBatch small;
    build_hud(small, title_logic, 320.0F, 240.0F);
    DK_REQUIRE(small.quad_count() > 0U);
}

DK_TEST_CASE(demo_game_builds_frame) {
    const PostFxSettings post = PostFxSettings::preset(Ps2Preset::Ps2Wide);
    ShardRunGame game(21U, post, false);
    game.on_start();
    DK_REQUIRE(game.mesh_library().size() >= 13U);
    DK_REQUIRE_EQ(game.logic().phase(), GamePhase::Title);

    Frame frame;
    frame.context.virtual_width = 640U;
    frame.context.virtual_height = 360U;
    game.build_frame(frame);
    DK_REQUIRE(!frame.scene.instances.empty());
    DK_REQUIRE(frame.ui.quad_count() > 10U);
    DK_REQUIRE(game.logic().phase() == GamePhase::Title);
    DK_REQUIRE(frame.scene.camera.position.y > 4.0F);
    DK_REQUIRE_EQ(frame.post.virtual_height, 360U);

    InputState input;
    input.set_key(Key::Enter, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.logic().phase() == GamePhase::Playing);
    input.new_frame();

    input.set_key(Key::W, true);
    for (int index = 0; index < 60; ++index) {
        game.update(input, 1.0F / 60.0F);
    }
    DK_REQUIRE(game.logic().player().position().z < 5.0F);

    for (const Shard& shard : game.logic().shards()) {
        game.logic().teleport_player(shard.position);
        game.update(input, 1.0F / 60.0F);
    }
    DK_REQUIRE(game.logic().phase() == GamePhase::Won);

    Frame finished;
    finished.context.virtual_width = 640U;
    finished.context.virtual_height = 360U;
    game.build_frame(finished);
    DK_REQUIRE(!finished.scene.instances.empty());
    DK_REQUIRE_EQ(finished.scene.lights.size(), kMaxPointLights);
    DK_REQUIRE(finished.scene.light_count <= kMaxPointLights);
    DK_REQUIRE(finished.ui.quad_count() > 20U);

    ShardRunGame automatic(22U, post, true);
    automatic.on_start();
    DK_REQUIRE(automatic.logic().phase() == GamePhase::Playing);
    Frame auto_frame;
    auto_frame.context.virtual_width = 640U;
    auto_frame.context.virtual_height = 360U;
    automatic.build_frame(auto_frame);
    DK_REQUIRE(auto_frame.scene.instances.size() > 10U);
}

DK_TEST_CASE(demo_polymorphic_ownership) {
    std::unique_ptr<Game> game = std::make_unique<ShardRunGame>(7U, PostFxSettings{}, false);
    game.reset();
    std::unique_ptr<IRenderer> renderer = std::make_unique<NullRenderer>();
    renderer.reset();
}


DK_TEST_CASE(demo_levels_and_menus) {
    for (u32 index = 0; index < kLevelCount; ++index) {
        const LevelTheme& theme = level_at(index);
        DK_REQUIRE(theme.name != nullptr);
        DK_REQUIRE(theme.shard_count > 0U);
        DK_REQUIRE(theme.duration > 0.0F);
        const WorldLayout layout = WorldLayout::generate(theme.seed_salt, theme.shard_count, theme.style);
        DK_REQUIRE(layout.valid());
        DK_REQUIRE_EQ(layout.shard_positions.size(), theme.shard_count);
    }
    DK_REQUIRE_EQ(std::string(level_at(99U).name), std::string("DUSK ISLE"));

    const std::array<Screen, 6> screens{Screen::Title, Screen::LevelSelect, Screen::Settings,
                                       Screen::Paused, Screen::Won, Screen::Lost};
    for (Screen screen : screens) {
        const usize count = menu_item_count(screen);
        DK_REQUIRE(count > 0U);
        const MenuList list = menu_layout(screen, 640.0F, 360.0F);
        DK_REQUIRE_EQ(list.count, count);
        for (usize index = 0; index < list.count; ++index) {
            const Rect& rect = list.items[index];
            DK_REQUIRE(rect.width > 0.0F);
            DK_REQUIRE(rect.height > 0.0F);
            const auto hit = menu_hit_test(list, {rect.x + rect.width * 0.5F, rect.y + rect.height * 0.5F});
            DK_REQUIRE(hit.has_value());
            DK_REQUIRE_EQ(*hit, index);
            DK_REQUIRE(menu_item_label(screen, index, 0U)[0] != '\0');
        }
        DK_REQUIRE(!menu_hit_test(list, {-100.0F, -100.0F}).has_value());
    }

    DK_REQUIRE_EQ(menu_item_count(Screen::Playing), 0U);
    DK_REQUIRE_EQ(menu_layout(Screen::Playing, 640.0F, 360.0F).count, 0U);

    PostFxSettings post = PostFxSettings::preset(Ps2Preset::Ps2Wide);
    CameraSettings camera{};
    bool show_fps = true;
    for (usize index = 0; index < kSettingCount; ++index) {
        const auto setting = static_cast<SettingId>(index);
        DK_REQUIRE(setting_label(setting)[0] != '\0');
        DK_REQUIRE(!settings_value_text(setting, post, camera, show_fps).empty());
        apply_setting_delta(setting, 1, post, camera, show_fps);
        apply_setting_delta(setting, -1, post, camera, show_fps);
        apply_setting_delta(setting, 0, post, camera, show_fps);
    }
    DK_REQUIRE(post.validate());
    DK_REQUIRE_EQ(static_cast<u32>(SettingId::Count), 17U);

    post = PostFxSettings::preset(Ps2Preset::Ps2Wide);
    camera = CameraSettings{};
    show_fps = true;
    apply_setting_delta(SettingId::StylePreset, -1, post, camera, show_fps);
    DK_REQUIRE(post.style == Ps2Preset::Ps2Classic);
    apply_setting_delta(SettingId::StylePreset, -1, post, camera, show_fps);
    DK_REQUIRE(post.style == Ps2Preset::Cinematic);
    apply_setting_delta(SettingId::StylePreset, 1, post, camera, show_fps);
    DK_REQUIRE(post.style == Ps2Preset::Ps2Classic);
    apply_setting_delta(SettingId::ToneMap, 1, post, camera, show_fps);
    DK_REQUIRE(post.tone_map);
    apply_setting_delta(SettingId::InvertY, 1, post, camera, show_fps);
    DK_REQUIRE(camera.invert_y);
    apply_setting_delta(SettingId::ShowFps, 1, post, camera, show_fps);
    DK_REQUIRE(!show_fps);

    UiBatch ui;
    const std::array<f32, kLevelCount> best{12.0F, 0.0F, 33.0F};
    for (Screen screen : screens) {
        ui.clear();
        draw_menu(ui, screen, 0U, 0U, best, post, camera, true, 60.0F, 640.0F, 360.0F);
        DK_REQUIRE(ui.quad_count() > 10U);
    }
    ui.clear();
    draw_menu(ui, Screen::Settings, kSettingCount, 1U, best, post, camera, true, 60.0F, 1280.0F, 720.0F);
    DK_REQUIRE(ui.quad_count() > 20U);
}


DK_TEST_CASE(demo_menu_navigation) {
    ShardRunGame game(31U, PostFxSettings::preset(Ps2Preset::Ps2Wide), false, "");
    game.on_start();
    DK_REQUIRE(game.screen() == Screen::Title);

    InputState input;
    input.viewport_width = 640U;
    input.viewport_height = 360U;
    input.set_key(Key::Down, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Down, false);
    input.set_key(Key::Enter, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::LevelSelect);

    input.new_frame();
    input.set_key(Key::Enter, false);
    input.set_key(Key::Down, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Down, false);
    input.set_key(Key::Enter, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Playing);

    input.new_frame();
    input.set_key(Key::Enter, false);
    input.set_key(Key::W, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::W, false);
    input.set_key(Key::Escape, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Paused);

    input.new_frame();
    input.set_key(Key::Escape, false);
    input.set_key(Key::Down, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Down, false);
    input.set_key(Key::Enter, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Settings);

    input.new_frame();
    input.set_key(Key::Enter, false);
    input.set_key(Key::Right, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Right, false);
    input.set_key(Key::Escape, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Paused);

    input.new_frame();
    input.set_key(Key::Escape, false);
    input.set_key(Key::Enter, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Playing);

    input.new_frame();
    input.set_key(Key::Enter, false);
    input.set_key(Key::Escape, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Escape, false);
    input.set_key(Key::Down, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Down, false);
    input.set_key(Key::Down, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Down, false);
    input.set_key(Key::Down, true);
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Down, false);
    input.set_key(Key::Enter, true);
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Title);
    DK_REQUIRE(!game.wants_quit());
}


DK_TEST_CASE(demo_hud_debug_and_prompt) {
    ShardRunLogic logic(2U, GameConfig{60.0F, 2U});
    logic.start();
    UiBatch ui;
    HudInfo info{};
    info.level_name = "TEST ISLE";
    info.show_fps = true;
    info.show_debug = true;
    info.captured = false;
    info.fps = 61.4F;
    info.stats.draw_calls = 42U;
    info.stats.triangles = 1234U;
    info.stats.visible = 7U;
    info.stats.culled = 3U;
    info.stats.cpu_milliseconds = 1.5F;
    build_hud(ui, logic, 640.0F, 360.0F, info);
    DK_REQUIRE(ui.quad_count() > 30U);

    logic.teleport_player(logic.shards()[0].position);
    logic.update(1.0F / 60.0F, GameInput{});
    logic.teleport_player(logic.shards()[1].position);
    logic.update(1.0F / 60.0F, GameInput{});
    DK_REQUIRE(logic.phase() == GamePhase::Won);
    ui.clear();
    info.show_debug = false;
    info.show_fps = false;
    build_hud(ui, logic, 640.0F, 360.0F, info);
    DK_REQUIRE(ui.quad_count() > 10U);
}

DK_TEST_CASE(demo_menu_edge_cases) {
    DK_REQUIRE_EQ(menu_item_count(static_cast<Screen>(99)), 0U);
    DK_REQUIRE_EQ(menu_layout(static_cast<Screen>(99), 640.0F, 360.0F).count, 0U);
    DK_REQUIRE_EQ(std::string(menu_item_label(Screen::Playing, 0U, 0U)), std::string(""));
    DK_REQUIRE_EQ(std::string(menu_item_label(static_cast<Screen>(99), 0U, 0U)), std::string(""));

    PostFxSettings post = PostFxSettings::preset(Ps2Preset::Ps2Wide);
    CameraSettings camera{};
    bool show_fps = true;
    DK_REQUIRE(settings_value_text(SettingId::Count, post, camera, show_fps).empty());
    DK_REQUIRE(settings_value_text(static_cast<SettingId>(99), post, camera, show_fps).empty());
    apply_setting_delta(SettingId::Count, 1, post, camera, show_fps);
    apply_setting_delta(static_cast<SettingId>(99), 1, post, camera, show_fps);

    post.render_scale = 0.5F;
    apply_setting_delta(SettingId::RenderScale, -1, post, camera, show_fps);
    DK_REQUIRE_EQ(post.render_scale, 0.5F);
    post.render_scale = 2.0F;
    apply_setting_delta(SettingId::RenderScale, 1, post, camera, show_fps);
    DK_REQUIRE_EQ(post.render_scale, 2.0F);

    post.fxaa = 0.0F;
    apply_setting_delta(SettingId::Fxaa, -1, post, camera, show_fps);
    DK_REQUIRE_EQ(post.fxaa, 0.0F);
    post.fxaa = 1.0F;
    apply_setting_delta(SettingId::Fxaa, 1, post, camera, show_fps);
    DK_REQUIRE_EQ(post.fxaa, 1.0F);

    post.vignette = 2.0F;
    apply_setting_delta(SettingId::Sharpening, 1, post, camera, show_fps);
    DK_REQUIRE(post.validate());
    DK_REQUIRE(post.style == Ps2Preset::Ps2Wide);

    UiBatch ui;
    const std::array<f32, kLevelCount> best{1.0F, 2.0F, 3.0F};
    draw_menu(ui, Screen::Playing, 0U, 0U, best, post, camera, false, 60.0F, 640.0F, 360.0F);
    DK_REQUIRE(ui.quad_count() > 0U);
}


DK_TEST_CASE(demo_full_game_flow) {
    ShardRunGame game(41U, PostFxSettings::preset(Ps2Preset::Ps2Wide), false, "");
    game.on_start();
    DK_REQUIRE_EQ(game.post_settings().virtual_height, 360U);
    DK_REQUIRE(game.texture_overrides() == nullptr);
    DK_REQUIRE(!game.wants_cursor_capture());
    DK_REQUIRE(!game.wants_quit());
    DK_REQUIRE(game.screen() == Screen::Title);

    InputState input;
    input.viewport_width = 640U;
    input.viewport_height = 360U;
    const auto step = [&](Key key) {
        input.new_frame();
        input.set_key(key, true);
        game.update(input, 1.0F / 60.0F);
        input.set_key(key, false);
        input.new_frame();
    };
    const auto tap_menu = [&](u32 downs) {
        input.mouse_x = -10000.0F;
        input.mouse_y = -10000.0F;
        for (u32 index = 0; index < downs; ++index) {
            step(Key::Down);
        }
        step(Key::Enter);
    };
    const auto build = [&]() {
        Frame frame;
        frame.context.virtual_width = 640U;
        frame.context.virtual_height = 360U;
        frame.context.aspect = 16.0F / 9.0F;
        game.build_frame(frame);
        return frame;
    };
    const auto win_level = [&]() {
        for (const Shard& shard : game.logic().shards()) {
            game.logic().teleport_player(shard.position);
            input.new_frame();
            game.update(input, 1.0F / 60.0F);
        }
        DK_REQUIRE(game.screen() == Screen::Won);
    };

    input.cursor_captured = true;
    game.update(input, 1.0F / 60.0F);
    input.cursor_captured = false;
    input.viewport_width = 0U;
    input.viewport_height = 0U;
    game.update(input, 1.0F / 60.0F);
    input.viewport_width = 640U;
    input.viewport_height = 360U;
    step(Key::Up);
    step(Key::Escape);

    const MenuList title_menu = menu_layout(Screen::Title, 640.0F, 360.0F);
    input.mouse_x = title_menu.items[0].x + (title_menu.items[0].width * 0.5F);
    input.mouse_y = title_menu.items[0].y + (title_menu.items[0].height * 0.5F);
    input.set_mouse(MouseButton::Left, true);
    game.update(input, 1.0F / 60.0F);
    input.set_mouse(MouseButton::Left, false);
    input.new_frame();
    DK_REQUIRE(game.screen() == Screen::Playing);
    DK_REQUIRE(game.wants_cursor_capture());
    static_cast<void>(build());

    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }
    static_cast<void>(build());

    input.new_frame();
    input.cursor_captured = true;
    input.mouse_delta_x = 4.0F;
    input.mouse_delta_y = -2.0F;
    input.set_key(Key::W, true);
    input.set_key(Key::LeftShift, true);
    input.set_key(Key::Space, true);
    game.update(input, 1.0F / 60.0F);
    input.set_key(Key::Space, false);
    input.set_key(Key::W, false);
    input.set_key(Key::LeftShift, false);
    input.cursor_captured = false;
    input.new_frame();

    input.wheel = 2.0F;
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_key(Key::Q, true);
    game.update(input, 1.0F / 60.0F);
    input.set_key(Key::Q, false);
    input.new_frame();

    step(Key::P);
    DK_REQUIRE(game.screen() == Screen::Paused);
    static_cast<void>(build());
    tap_menu(1U);
    DK_REQUIRE(game.screen() == Screen::Settings);
    static_cast<void>(build());
    step(Key::Right);
    step(Key::Left);
    const MenuList settings_menu = menu_layout(Screen::Settings, 640.0F, 360.0F);
    input.mouse_x = settings_menu.items[0].x + 5.0F;
    input.mouse_y = settings_menu.items[0].y + 5.0F;
    input.set_mouse(MouseButton::Right, true);
    game.update(input, 1.0F / 60.0F);
    input.set_mouse(MouseButton::Right, false);
    input.new_frame();
    input.wheel = 1.0F;
    game.update(input, 1.0F / 60.0F);
    input.new_frame();
    input.set_mouse(MouseButton::Left, true);
    game.update(input, 1.0F / 60.0F);
    input.set_mouse(MouseButton::Left, false);
    input.new_frame();
    input.mouse_x = settings_menu.items[kSettingCount].x + 5.0F;
    input.mouse_y = settings_menu.items[kSettingCount].y + 5.0F;
    input.set_mouse(MouseButton::Left, true);
    game.update(input, 1.0F / 60.0F);
    input.set_mouse(MouseButton::Left, false);
    input.new_frame();
    DK_REQUIRE(game.screen() == Screen::Paused);
    step(Key::Escape);
    DK_REQUIRE(game.screen() == Screen::Playing);
    step(Key::P);
    DK_REQUIRE(game.screen() == Screen::Paused);
    tap_menu(2U);
    DK_REQUIRE(game.screen() == Screen::Playing);
    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }

    input.new_frame();
    input.set_key(Key::R, true);
    game.update(input, 1.0F / 60.0F);
    input.set_key(Key::R, false);
    input.new_frame();
    step(Key::F1);

    win_level();
    static_cast<void>(build());
    step(Key::Escape);
    DK_REQUIRE(game.screen() == Screen::Title);
    tap_menu(0U);
    DK_REQUIRE(game.screen() == Screen::Playing);

    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }
    for (int frame = 0; frame < 1200; ++frame) {
        game.logic().update(0.1F, GameInput{});
    }
    input.new_frame();
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Lost);
    static_cast<void>(build());
    step(Key::Escape);
    DK_REQUIRE(game.screen() == Screen::Title);
    tap_menu(0U);
    DK_REQUIRE(game.screen() == Screen::Playing);
    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }
    for (int frame = 0; frame < 1200; ++frame) {
        game.logic().update(0.1F, GameInput{});
    }
    input.new_frame();
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Lost);
    tap_menu(1U);
    DK_REQUIRE(game.screen() == Screen::LevelSelect);
    tap_menu(1U);
    DK_REQUIRE(game.screen() == Screen::Playing);
    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }
    for (int frame = 0; frame < 1200; ++frame) {
        game.logic().update(0.1F, GameInput{});
    }
    input.new_frame();
    game.update(input, 1.0F / 60.0F);
    DK_REQUIRE(game.screen() == Screen::Lost);
    tap_menu(2U);
    DK_REQUIRE(game.screen() == Screen::Title);

    tap_menu(1U);
    DK_REQUIRE(game.screen() == Screen::LevelSelect);
    step(Key::Escape);
    DK_REQUIRE(game.screen() == Screen::Title);
    tap_menu(1U);
    DK_REQUIRE(game.screen() == Screen::LevelSelect);
    const MenuList level_menu = menu_layout(Screen::LevelSelect, 640.0F, 360.0F);
    input.mouse_x = level_menu.items[3].x + 5.0F;
    input.mouse_y = level_menu.items[3].y + 5.0F;
    input.set_mouse(MouseButton::Left, true);
    game.update(input, 1.0F / 60.0F);
    input.set_mouse(MouseButton::Left, false);
    input.new_frame();
    DK_REQUIRE(game.screen() == Screen::Title);

    tap_menu(2U);
    DK_REQUIRE(game.screen() == Screen::Settings);
    static_cast<void>(build());
    step(Key::Escape);
    DK_REQUIRE(game.screen() == Screen::Title);

    tap_menu(1U);
    tap_menu(1U);
    DK_REQUIRE(game.screen() == Screen::Playing);
    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }
    win_level();
    tap_menu(1U);
    DK_REQUIRE(game.screen() == Screen::Playing);
    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }
    win_level();
    tap_menu(2U);
    DK_REQUIRE(game.screen() == Screen::LevelSelect);
    tap_menu(1U);
    for (int frame = 0; frame < 220; ++frame) {
        input.new_frame();
        game.update(input, 1.0F / 60.0F);
    }
    win_level();
    tap_menu(3U);
    DK_REQUIRE(game.screen() == Screen::Title);
    step(Key::Escape);
    DK_REQUIRE(game.screen() == Screen::Title);

    tap_menu(3U);
    DK_REQUIRE(game.wants_quit());
}
