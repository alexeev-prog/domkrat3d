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
