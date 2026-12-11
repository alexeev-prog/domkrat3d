#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <ostream>
#include <streambuf>
#include <string>
#include <string_view>
#include <vector>

#include "domkrat3d/assets/mesh_factory.hpp"
#include "domkrat3d/game/cli.hpp"
#include "domkrat3d/game/input.hpp"
#include "domkrat3d/game/particles.hpp"
#include "domkrat3d/game/player.hpp"
#include "domkrat3d/render/null_renderer.hpp"
#include "domkrat3d/render/post_fx.hpp"
#include "domkrat3d/render/screenshot.hpp"
#include "domkrat3d/render/ui.hpp"
#include "support/test_framework.hpp"

using namespace dk;

namespace {

auto parse(std::initializer_list<std::string_view> arguments) -> CliParseResult {
    std::vector<std::string_view> storage(arguments);
    return parse_cli(storage);
}

}  // namespace

DK_TEST_CASE(game_cli_defaults_and_help) {
    const CliParseResult defaults = parse({});
    DK_REQUIRE(defaults.ok);
    DK_REQUIRE(!defaults.options.headless);
    DK_REQUIRE(!defaults.options.validation);
    DK_REQUIRE(!defaults.options.help);
    DK_REQUIRE_EQ(defaults.options.frames, 1U);
    DK_REQUIRE_EQ(defaults.options.width, 1280U);
    DK_REQUIRE_EQ(defaults.options.height, 720U);
    DK_REQUIRE_EQ(defaults.options.seed, 0x5EED5EEDULL);
    DK_REQUIRE_EQ(defaults.options.preset, std::string("ps2-wide"));

    DK_REQUIRE(parse({"--help"}).options.help);
    DK_REQUIRE(parse({"-h"}).options.help);
    DK_REQUIRE(cli_usage().find("--headless") != std::string::npos);
    DK_REQUIRE(cli_usage().find("gameboy") != std::string::npos);
}

DK_TEST_CASE(game_cli_options) {
    const CliParseResult result = parse({"--headless",
                                         "--validation",
                                         "--frames=3",
                                         "--width",
                                         "800",
                                         "--height=600",
                                         "--seed",
                                         "42",
                                         "--screenshot",
                                         "shot.ppm",
                                         "--preset",
                                         "ps2-classic"});
    DK_REQUIRE(result.ok);
    DK_REQUIRE(result.options.headless);
    DK_REQUIRE(result.options.validation);
    DK_REQUIRE_EQ(result.options.frames, 3U);
    DK_REQUIRE_EQ(result.options.width, 800U);
    DK_REQUIRE_EQ(result.options.height, 600U);
    DK_REQUIRE_EQ(result.options.seed, 42U);
    DK_REQUIRE_EQ(result.options.screenshot_path, std::string("shot.ppm"));
    DK_REQUIRE_EQ(result.options.preset, std::string("ps2-classic"));

    const CliParseResult maximum_seed = parse({"--seed", "18446744073709551615"});
    DK_REQUIRE(maximum_seed.ok);
    DK_REQUIRE_EQ(maximum_seed.options.seed, std::numeric_limits<u64>::max());
}

DK_TEST_CASE(game_cli_errors) {
    DK_REQUIRE(!parse({""}).ok);
    DK_REQUIRE(!parse({"--unknown"}).ok);
    DK_REQUIRE(!parse({"--headless=1"}).ok);
    DK_REQUIRE(!parse({"--validation=yes"}).ok);
    DK_REQUIRE(!parse({"--frames", ""}).ok);
    DK_REQUIRE(!parse({"--frames"}).ok);
    DK_REQUIRE(!parse({"--frames", "abc"}).ok);
    DK_REQUIRE(!parse({"--frames", "-1"}).ok);
    DK_REQUIRE(!parse({"--width"}).ok);
    DK_REQUIRE(!parse({"--width", "abc"}).ok);
    DK_REQUIRE(!parse({"--width", "0"}).ok);
    DK_REQUIRE(!parse({"--height", "0"}).ok);
    DK_REQUIRE(!parse({"--height", "abc"}).ok);
    DK_REQUIRE(!parse({"--seed", ""}).ok);
    DK_REQUIRE(!parse({"--seed"}).ok);
    DK_REQUIRE(!parse({"--seed", "12x"}).ok);
    DK_REQUIRE(!parse({"--screenshot"}).ok);
    DK_REQUIRE(!parse({"--screenshot="}).ok);
    DK_REQUIRE(!parse({"--preset"}).ok);
    DK_REQUIRE(!parse({"--preset="}).ok);
    DK_REQUIRE(!parse({"--width", "7681"}).ok);
    DK_REQUIRE(!parse({"--height", "4321"}).ok);
    DK_REQUIRE(!parse({"--no-vsync=1"}).ok);
    DK_REQUIRE(!parse({"--stats=1"}).ok);
    DK_REQUIRE(!parse({"--menu=1"}).ok);
    DK_REQUIRE(!parse({"--settings=1"}).ok);
    DK_REQUIRE(!parse({"--debug=1"}).ok);
    DK_REQUIRE(!parse({"--fps", "x"}).ok);
    DK_REQUIRE(!parse({"--fps"}).ok);
    DK_REQUIRE(!parse({"--level", "3"}).ok);
    DK_REQUIRE(!parse({"--level"}).ok);
    DK_REQUIRE(!parse({"--assets"}).ok);
    DK_REQUIRE(!parse({"--assets="}).ok);

    const CliParseResult extended = parse({"--no-vsync", "--stats", "--menu", "--settings", "--debug", "--fps", "60",
                                           "--level", "2", "--assets", "data"});
    DK_REQUIRE(extended.options.debug);
    DK_REQUIRE(extended.ok);
    DK_REQUIRE(!extended.options.vsync);
    DK_REQUIRE(extended.options.stats);
    DK_REQUIRE(extended.options.menu);
    DK_REQUIRE(extended.options.settings);
    DK_REQUIRE_EQ(extended.options.fps, 60U);
    DK_REQUIRE_EQ(extended.options.level, 2U);
    DK_REQUIRE_EQ(extended.options.assets, std::string("data"));
}

DK_TEST_CASE(game_input_edges) {
    InputState input;
    DK_REQUIRE(!input.is_down(Key::W));
    input.set_key(Key::W, true);
    DK_REQUIRE(input.is_down(Key::W));
    DK_REQUIRE(input.was_pressed(Key::W));
    DK_REQUIRE(!input.was_released(Key::W));
    input.set_key(Key::W, true);
    DK_REQUIRE(input.was_pressed(Key::W));
    input.new_frame();
    DK_REQUIRE(input.is_down(Key::W));
    DK_REQUIRE(!input.was_pressed(Key::W));
    input.set_key(Key::W, false);
    DK_REQUIRE(input.was_released(Key::W));
    DK_REQUIRE(!input.is_down(Key::W));
    input.new_frame();
    DK_REQUIRE(!input.was_released(Key::W));

    input.set_key(Key::Count, true);
    DK_REQUIRE(!input.is_down(Key::Count));
    DK_REQUIRE(!input.was_pressed(Key::Count));
    DK_REQUIRE(!input.was_released(Key::Count));

    input.set_mouse(MouseButton::Left, true);
    DK_REQUIRE(input.is_mouse_down(MouseButton::Left));
    DK_REQUIRE(input.was_mouse_pressed(MouseButton::Left));
    input.set_mouse(MouseButton::Left, false);
    DK_REQUIRE(!input.is_mouse_down(MouseButton::Left));
    input.set_mouse(MouseButton::Count, true);
    DK_REQUIRE(!input.is_mouse_down(MouseButton::Count));

    input.mouse_delta_x = 4.0F;
    input.mouse_delta_y = -2.0F;
    input.wheel = 1.0F;
    input.quit = true;
    input.new_frame();
    DK_REQUIRE_EQ(input.mouse_delta_x, 0.0F);
    DK_REQUIRE_EQ(input.mouse_delta_y, 0.0F);
    DK_REQUIRE_EQ(input.wheel, 0.0F);
    DK_REQUIRE(input.quit);

    input.set_key(Key::A, true);
    input.set_key(Key::D, true);
    DK_REQUIRE_EQ(input.axis(Key::A, Key::D), 0.0F);
    input.set_key(Key::A, false);
    DK_REQUIRE_EQ(input.axis(Key::A, Key::D), 1.0F);
    DK_REQUIRE_EQ(input.axis(Key::D, Key::A), -1.0F);
}

DK_TEST_CASE(game_particles) {
    ParticleSystem system(3U, 10U);
    DK_REQUIRE_EQ(system.capacity(), 3U);
    DK_REQUIRE_EQ(system.alive_count(), 0U);
    system.spawn_burst({0.0F, 1.0F, 0.0F}, {1.0F, 0.5F, 0.25F, 1.0F}, 10U);
    DK_REQUIRE_EQ(system.particles().size(), 3U);
    DK_REQUIRE_EQ(system.alive_count(), 3U);
    for (const Particle& particle : system.particles()) {
        DK_REQUIRE(particle.lifetime > 0.0F);
        DK_REQUIRE(particle.size > 0.0F);
        DK_REQUIRE(particle.alive());
    }

    ParticleSystem other(3U, 10U);
    other.spawn_burst({0.0F, 1.0F, 0.0F}, {1.0F, 0.5F, 0.25F, 1.0F}, 10U);
    DK_REQUIRE_EQ(system.particles().front().velocity, other.particles().front().velocity);

    const Vec3 before = system.particles().front().position;
    system.update(0.016F);
    DK_REQUIRE(length(system.particles().front().position - before) > 1.0e-4F);
    system.update(0.0F);
    system.update(-1.0F);
    system.update(std::numeric_limits<f32>::quiet_NaN());
    DK_REQUIRE_EQ(system.alive_count(), 3U);
    for (int index = 0; index < 10; ++index) {
        system.update(0.1F);
    }
    DK_REQUIRE_EQ(system.alive_count(), 0U);
    system.spawn_burst({0.0F, 0.0F, 0.0F}, {1.0F, 1.0F, 1.0F, 1.0F}, 0U);
    DK_REQUIRE_EQ(system.alive_count(), 0U);
    system.clear();
    DK_REQUIRE(system.particles().empty());

    ParticleSystem single(0U, 1U);
    DK_REQUIRE_EQ(single.capacity(), 1U);
    DK_REQUIRE(ParticleSystem::gravity() < 0.0F);
}

DK_TEST_CASE(game_player_movement) {
    Player player;
    player.spawn({0.0F, 0.0F, 0.0F});
    DK_REQUIRE(player.grounded());
    DK_REQUIRE_EQ(player.position(), (Vec3{}));

    PlayerInput input{};
    input.move = {0.0F, 1.0F};
    for (int index = 0; index < 60; ++index) {
        player.update(1.0F / 60.0F, input, 0.0F, 20.0F, {});
    }
    DK_REQUIRE(player.position().z < -1.0F);
    DK_REQUIRE(player.horizontal_speed() > 1.0F);
    DK_REQUIRE(player.walk_phase() > 0.0F);
    DK_REQUIRE(std::isfinite(player.facing_yaw()));

    const f32 walk_speed = player.horizontal_speed();
    input.sprint = true;
    for (int index = 0; index < 60; ++index) {
        player.update(1.0F / 60.0F, input, 0.0F, 20.0F, {});
    }
    DK_REQUIRE(player.horizontal_speed() > walk_speed);

    input = {};
    for (int index = 0; index < 120; ++index) {
        player.update(1.0F / 60.0F, input, 0.0F, 20.0F, {});
    }
    DK_REQUIRE(player.horizontal_speed() < 0.01F);

    Player yawed;
    yawed.spawn({0.0F, 0.0F, 0.0F});
    PlayerInput side{};
    side.move = {1.0F, 0.0F};
    yawed.update(0.1F, side, kHalfPi, 20.0F, {});
    DK_REQUIRE(yawed.position().z < -0.01F);
}

DK_TEST_CASE(game_player_jump_and_landing) {
    Player player;
    player.spawn({0.0F, 0.0F, 0.0F});
    PlayerInput jump{};
    jump.jump = true;
    player.update(1.0F / 60.0F, jump, 0.0F, 20.0F, {});
    DK_REQUIRE(!player.grounded());
    DK_REQUIRE(player.velocity().y > 0.0F);
    jump.jump = false;
    bool landed = false;
    f32 impact = 0.0F;
    for (int index = 0; index < 120; ++index) {
        player.update(1.0F / 60.0F, jump, 0.0F, 20.0F, {});
        if (player.grounded()) {
            landed = true;
            impact = player.consume_landing_impact();
            break;
        }
    }
    DK_REQUIRE(landed);
    DK_REQUIRE(impact > 0.0F);
    DK_REQUIRE_EQ(player.consume_landing_impact(), 0.0F);
    DK_REQUIRE_NEAR(player.position().y, 0.0, 1.0e-5);

    player.spawn({0.0F, 0.0F, 0.0F});
    DK_REQUIRE(player.grounded());
    DK_REQUIRE_EQ(player.consume_landing_impact(), 0.0F);
}

DK_TEST_CASE(game_player_boundaries_and_obstacles) {
    Player player;
    player.spawn({0.0F, 0.0F, 0.0F});
    PlayerInput input{};
    input.move = {0.0F, 1.0F};
    for (int index = 0; index < 240; ++index) {
        player.update(1.0F / 60.0F, input, 0.0F, 1.0F, {});
    }
    DK_REQUIRE(length(Vec2{player.position().x, player.position().z}) <= 1.0F);

    Player blocked;
    blocked.spawn({0.0F, 0.0F, 0.0F});
    const CircleObstacle obstacle{{0.0F, 0.0F}, 1.0F};
    blocked.update(1.0F / 60.0F, {}, 0.0F, 20.0F, std::span<const CircleObstacle>(&obstacle, 1U));
    DK_REQUIRE(length(Vec2{blocked.position().x, blocked.position().z}) > 1.0F);

    Player diagonal;
    diagonal.spawn({0.0F, 0.0F, 0.0F});
    PlayerInput diagonal_input{};
    diagonal_input.move = {1.0F, 1.0F};
    diagonal.update(1.0F / 60.0F, diagonal_input, 0.0F, 20.0F, {});
    DK_REQUIRE(diagonal.horizontal_speed() > 0.0F);

    Player pusher;
    pusher.spawn({0.0F, 0.0F, 1.4F});
    const CircleObstacle wall{{0.0F, 0.0F}, 1.2F};
    PlayerInput toward{};
    toward.move = {0.0F, 1.0F};
    for (int index = 0; index < 20; ++index) {
        pusher.update(1.0F / 60.0F, toward, 0.0F, 20.0F, std::span<const CircleObstacle>(&wall, 1U));
    }
    DK_REQUIRE(length(Vec2{pusher.position().x, pusher.position().z}) >= 1.2F);

    Player invalid;
    invalid.spawn({0.0F, 0.0F, 0.0F});
    invalid.update(std::numeric_limits<f32>::quiet_NaN(), input, 0.0F, 20.0F, {});
    invalid.update(1.0F, input, 0.0F, 20.0F, {});
    DK_REQUIRE(std::isfinite(invalid.position().x));
    DK_REQUIRE(invalid.config().walk_speed > 0.0F);
}

DK_TEST_CASE(game_player_climb_and_dash) {
    Player climber;
    climber.spawn({0.72F, 0.0F, 0.0F});
    const CircleObstacle pillar{{0.0F, 0.0F}, 0.5F, 2.0F, true};
    const std::array<CircleObstacle, 1> obstacles{pillar};
    PlayerInput climb{};
    climb.climb = true;
    climber.update(1.0F / 60.0F, climb, 0.0F, 20.0F, obstacles);
    DK_REQUIRE(climber.climbing());
    DK_REQUIRE((climber.consume_action_flags() & kPlayerActionClimb) != 0U);
    for (int index = 0; index < 200 && climber.climbing(); ++index) {
        climber.update(1.0F / 60.0F, climb, 0.0F, 20.0F, obstacles);
    }
    DK_REQUIRE(!climber.climbing());
    DK_REQUIRE(climber.grounded());
    DK_REQUIRE_NEAR(climber.position().y, 2.0, 1.0e-4);
    DK_REQUIRE(climber.climb_progress() >= 0.99F);

    climb.climb = false;
    climb.move = {1.0F, 0.0F};
    for (int index = 0; index < 180; ++index) {
        climber.update(1.0F / 60.0F, climb, 0.0F, 20.0F, obstacles);
    }
    DK_REQUIRE_NEAR(climber.position().y, 0.0, 1.0e-4);

    Player dasher;
    dasher.spawn({0.0F, 0.0F, 0.0F});
    PlayerInput dash{};
    dash.dash = true;
    dasher.update(1.0F / 60.0F, dash, 0.0F, 20.0F, {});
    DK_REQUIRE(dasher.dashing());
    DK_REQUIRE((dasher.consume_action_flags() & kPlayerActionDash) != 0U);
    DK_REQUIRE(dasher.horizontal_speed() > dasher.config().walk_speed);
    for (int index = 0; index < 30; ++index) {
        dasher.update(1.0F / 60.0F, {}, 0.0F, 20.0F, {});
    }
    DK_REQUIRE(!dasher.dashing());
    DK_REQUIRE(dasher.dash_cooldown() > 0.0F);

    PlayerInput climb_again{};
    climb_again.climb = true;

    Player monk;
    monk.spawn({0.0F, 0.0F, 0.0F});
    const CircleObstacle rock{{0.0F, 0.0F}, 0.5F, 0.6F, false};
    monk.update(1.0F / 60.0F, climb_again, 0.0F, 20.0F, std::span<const CircleObstacle>(&rock, 1U));
    DK_REQUIRE(!monk.climbing());

    Player far;
    far.spawn({6.0F, 0.0F, 0.0F});
    far.update(1.0F / 60.0F, climb_again, 0.0F, 20.0F, obstacles);
    DK_REQUIRE(!far.climbing());
    Player jumper;
    jumper.spawn({0.72F, 0.0F, 0.0F});
    jumper.update(1.0F / 60.0F, climb_again, 0.0F, 20.0F, obstacles);
    DK_REQUIRE(jumper.climbing());
    PlayerInput jump_off{};
    jump_off.jump = true;
    jumper.update(1.0F / 60.0F, jump_off, 0.0F, 20.0F, obstacles);
    DK_REQUIRE(!jumper.climbing());
    DK_REQUIRE(jumper.velocity().y > 0.0F);

    Player release;
    release.spawn({0.72F, 0.0F, 0.0F});
    release.update(1.0F / 60.0F, climb_again, 0.0F, 20.0F, obstacles);
    DK_REQUIRE(release.climbing());
    release.update(1.0F / 60.0F, {}, 0.0F, 20.0F, obstacles);
    DK_REQUIRE(!release.climbing());
}

DK_TEST_CASE(game_player_jump_buffer) {
    Player player;
    player.spawn({0.0F, 0.0F, 0.0F});
    PlayerInput jump{};
    jump.jump = true;
    player.update(1.0F / 60.0F, jump, 0.0F, 20.0F, {});
    DK_REQUIRE(player.jump_buffer() >= 0.0F);
    DK_REQUIRE(player.coyote_timer() >= 0.0F);
    DK_REQUIRE(!player.grounded());
    jump.jump = false;
    player.update(0.016F, jump, 0.0F, 20.0F, {});
    DK_REQUIRE(player.jump_buffer() <= 0.12F);
}

DK_TEST_CASE(game_ui_layout) {
    UiBatch batch(4U);
    DK_REQUIRE(batch.empty());
    DK_REQUIRE_EQ(batch.vertices().size(), 0U);
    batch.add_rect({10.0F, 20.0F, 30.0F, 40.0F}, {1.0F, 1.0F, 1.0F, 1.0F});
    DK_REQUIRE_EQ(batch.quad_count(), 1U);
    DK_REQUIRE_EQ(batch.vertices().size(), 6U);
    DK_REQUIRE(!batch.empty());
    batch.add_rect({0.0F, 0.0F, 0.0F, 10.0F}, {1.0F, 1.0F, 1.0F, 1.0F});
    DK_REQUIRE_EQ(batch.quad_count(), 1U);
    batch.add_quad({0.0F, 0.0F, 10.0F, 10.0F}, {0.0F, 0.0F, 10.0F, 10.0F}, {1.0F, 1.0F, 1.0F, 1.0F});
    DK_REQUIRE_EQ(batch.quad_count(), 2U);
    batch.clear();
    DK_REQUIRE(batch.empty());

    DK_REQUIRE_EQ(UiBatch::measure_text("ABC", 2.0F).x, 34.0F);
    DK_REQUIRE_EQ(UiBatch::measure_text("", 2.0F).x, 0.0F);
    DK_REQUIRE_EQ(UiBatch::measure_text("A", 0.0F).x, 0.0F);
    DK_REQUIRE(UiBatch::measure_text("A\nBC", 1.0F).y > 10.0F);

    batch.add_text({0.0F, 0.0F}, "Hello\nworld", 1.0F, {1.0F, 1.0F, 1.0F, 1.0F});
    DK_REQUIRE(batch.quad_count() > 5U);
    const usize after_text = batch.quad_count();
    batch.add_text({0.0F, 0.0F}, "a b~", 1.0F, {1.0F, 1.0F, 1.0F, 1.0F});
    DK_REQUIRE(batch.quad_count() > after_text);
    batch.add_text({0.0F, 0.0F}, "ignored", 0.0F, {1.0F, 1.0F, 1.0F, 1.0F});
    batch.add_text_centered({100.0F, 100.0F}, "CENTER", 2.0F, {1.0F, 1.0F, 1.0F, 1.0F});
    batch.add_text_right({200.0F, 50.0F}, "RIGHT", 2.0F, {1.0F, 1.0F, 1.0F, 1.0F});
    batch.add_text_shadow({0.0F, 0.0F}, "SHADOW", 2.0F, {1.0F, 1.0F, 1.0F, 1.0F},
                          {0.0F, 0.0F, 0.0F, 0.5F});
    DK_REQUIRE(batch.vertices().size() == batch.quad_count() * 6U);

    DK_REQUIRE_EQ(format_time(65.2F), std::string("01:05.2"));
    DK_REQUIRE_EQ(format_time(-3.0F), std::string("00:00.0"));
    DK_REQUIRE_EQ(format_time(std::numeric_limits<f32>::quiet_NaN()), std::string("00:00.0"));
    DK_REQUIRE_EQ(digit_count(0U), 1U);
    DK_REQUIRE_EQ(digit_count(9U), 1U);
    DK_REQUIRE_EQ(digit_count(10U), 2U);
    DK_REQUIRE_EQ(digit_count(999U), 3U);
}

DK_TEST_CASE(game_post_fx) {
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Ps2Classic)), std::string("ps2-classic"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Ps2Wide)), std::string("ps2-wide"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::CleanLowPoly)), std::string("clean-lowpoly"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Ps2Hd)), std::string("ps2-hd"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::ModernFhd)), std::string("modern-fhd"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::ModernQhd)), std::string("modern-qhd"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::ModernUhd)), std::string("modern-uhd"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Cinematic)), std::string("cinematic"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Ps1)), std::string("ps1"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::N64)), std::string("n64"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Dreamcast)), std::string("dreamcast"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Crt)), std::string("crt"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::Vhs)), std::string("vhs"));
    DK_REQUIRE_EQ(std::string(to_string(Ps2Preset::GameBoy)), std::string("gameboy"));
    DK_REQUIRE_EQ(std::string(to_string(static_cast<Ps2Preset>(99))), std::string("ps2-wide"));
    DK_REQUIRE(parse_preset("ps2-classic") == Ps2Preset::Ps2Classic);
    DK_REQUIRE(parse_preset("clean-lowpoly") == Ps2Preset::CleanLowPoly);
    DK_REQUIRE(parse_preset("ps2-wide") == Ps2Preset::Ps2Wide);
    DK_REQUIRE(parse_preset("ps2-hd") == Ps2Preset::Ps2Hd);
    DK_REQUIRE(parse_preset("modern") == Ps2Preset::ModernFhd);
    DK_REQUIRE(parse_preset("1080p") == Ps2Preset::ModernFhd);
    DK_REQUIRE(parse_preset("qhd") == Ps2Preset::ModernQhd);
    DK_REQUIRE(parse_preset("4k") == Ps2Preset::ModernUhd);
    DK_REQUIRE(parse_preset("film") == Ps2Preset::Cinematic);
    DK_REQUIRE(parse_preset("ps1") == Ps2Preset::Ps1);
    DK_REQUIRE(parse_preset("playstation") == Ps2Preset::Ps1);
    DK_REQUIRE(parse_preset("n64") == Ps2Preset::N64);
    DK_REQUIRE(parse_preset("dreamcast") == Ps2Preset::Dreamcast);
    DK_REQUIRE(parse_preset("crt") == Ps2Preset::Crt);
    DK_REQUIRE(parse_preset("vhs") == Ps2Preset::Vhs);
    DK_REQUIRE(parse_preset("gameboy") == Ps2Preset::GameBoy);
    DK_REQUIRE(parse_preset("unknown") == Ps2Preset::Ps2Wide);
    DK_REQUIRE_EQ(preset_index(Ps2Preset::ModernUhd), 6U);
    DK_REQUIRE(preset_at(7U) == Ps2Preset::Cinematic);
    DK_REQUIRE(preset_at(13U) == Ps2Preset::GameBoy);
    DK_REQUIRE(preset_at(99U) == Ps2Preset::Ps2Wide);
    DK_REQUIRE_EQ(kStylePresetCount, 14U);

    const PostFxSettings classic = PostFxSettings::preset(Ps2Preset::Ps2Classic);
    const PostFxSettings wide = PostFxSettings::preset(Ps2Preset::Ps2Wide);
    const PostFxSettings clean = PostFxSettings::preset(Ps2Preset::CleanLowPoly);
    const PostFxSettings hd = PostFxSettings::preset(Ps2Preset::Ps2Hd);
    const PostFxSettings fhd = PostFxSettings::preset(Ps2Preset::ModernFhd);
    const PostFxSettings qhd = PostFxSettings::preset(Ps2Preset::ModernQhd);
    const PostFxSettings uhd = PostFxSettings::preset(Ps2Preset::ModernUhd);
    const PostFxSettings cinematic = PostFxSettings::preset(Ps2Preset::Cinematic);
    const PostFxSettings ps1 = PostFxSettings::preset(Ps2Preset::Ps1);
    const PostFxSettings n64 = PostFxSettings::preset(Ps2Preset::N64);
    const PostFxSettings dreamcast = PostFxSettings::preset(Ps2Preset::Dreamcast);
    const PostFxSettings crt = PostFxSettings::preset(Ps2Preset::Crt);
    const PostFxSettings vhs = PostFxSettings::preset(Ps2Preset::Vhs);
    const PostFxSettings gameboy = PostFxSettings::preset(Ps2Preset::GameBoy);
    DK_REQUIRE_EQ(classic.virtual_height, 448U);
    DK_REQUIRE_EQ(wide.virtual_height, 360U);
    DK_REQUIRE_EQ(clean.virtual_height, 540U);
    DK_REQUIRE_EQ(hd.virtual_height, 720U);
    DK_REQUIRE_EQ(fhd.virtual_height, 1080U);
    DK_REQUIRE_EQ(qhd.virtual_height, 1440U);
    DK_REQUIRE_EQ(uhd.virtual_height, 2160U);
    DK_REQUIRE_EQ(cinematic.virtual_height, 1080U);
    DK_REQUIRE_EQ(ps1.virtual_height, 240U);
    DK_REQUIRE_EQ(n64.virtual_height, 360U);
    DK_REQUIRE_EQ(dreamcast.virtual_height, 480U);
    DK_REQUIRE_EQ(crt.virtual_height, 720U);
    DK_REQUIRE_EQ(vhs.virtual_height, 360U);
    DK_REQUIRE_EQ(gameboy.virtual_height, 240U);
    DK_REQUIRE_EQ(ps1.color_levels, 16U);
    DK_REQUIRE_EQ(gameboy.color_levels, 16U);
    DK_REQUIRE(!gameboy.dither);
    DK_REQUIRE_NEAR(gameboy.tint_g, 0.85, 1.0e-5);
    DK_REQUIRE(ps1.validate());
    DK_REQUIRE(n64.validate());
    DK_REQUIRE(dreamcast.validate());
    DK_REQUIRE(crt.validate());
    DK_REQUIRE(vhs.validate());
    DK_REQUIRE(gameboy.validate());
    DK_REQUIRE_EQ(clean.snap_strength, 0.0F);
    DK_REQUIRE(!clean.dither);
    DK_REQUIRE(!fhd.dither);
    DK_REQUIRE(fhd.fxaa > 0.0F);
    DK_REQUIRE(cinematic.letterbox > 0.0F);
    DK_REQUIRE(cinematic.tone_map);
    DK_REQUIRE(wide.validate());
    DK_REQUIRE(classic.validate());
    DK_REQUIRE(clean.validate());
    DK_REQUIRE(hd.validate());
    DK_REQUIRE(fhd.validate());
    DK_REQUIRE(qhd.validate());
    DK_REQUIRE(uhd.validate());
    DK_REQUIRE(cinematic.validate());
    DK_REQUIRE(ps1.style == Ps2Preset::Ps1);
    DK_REQUIRE(n64.style == Ps2Preset::N64);
    DK_REQUIRE(dreamcast.style == Ps2Preset::Dreamcast);
    DK_REQUIRE(crt.style == Ps2Preset::Crt);
    DK_REQUIRE(vhs.style == Ps2Preset::Vhs);
    DK_REQUIRE(gameboy.style == Ps2Preset::GameBoy);

    PostFxSettings bad = wide;
    bad.tint_r = -1.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.music_volume = 2.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.sfx_volume = -1.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.virtual_height = 100U;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.snap_strength = -1.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.affine_strength = 2.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.scanlines = 2.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.vignette = 2.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.grain = -1.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.chromatic_aberration = 9.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.barrel = 0.5F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.bloom = 2.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.exposure = 0.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.flash = 2.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.fade = -1.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.color_levels = 1U;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.render_scale = 0.25F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.fxaa = 2.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.sharpening = -1.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.saturation = 3.0F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.contrast = 0.25F;
    DK_REQUIRE(!bad.validate());
    bad = wide;
    bad.letterbox = 0.5F;
    DK_REQUIRE(!bad.validate());
    std::string validation_error;
    DK_REQUIRE(!bad.validate(&validation_error));
    DK_REQUIRE(!validation_error.empty());
    std::string error = "set";
    DK_REQUIRE(wide.validate(&error));
    DK_REQUIRE(error.empty());

    const VirtualSize standard = compute_virtual_size(16.0F / 9.0F, 360U);
    DK_REQUIRE_EQ(standard.width, 640U);
    DK_REQUIRE_EQ(standard.height, 360U);
    DK_REQUIRE_EQ(compute_virtual_size(4.0F / 3.0F, 360U).width, 480U);
    DK_REQUIRE_EQ(compute_virtual_size(0.0F, 0U).width, 1080U);
    DK_REQUIRE_EQ(compute_virtual_size(100.0F, 5000U).width, 5120U);
    DK_REQUIRE(compute_virtual_size(1.777F, 361U).width % 2U == 0U);
    const VirtualSize full_hd = compute_virtual_size(16.0F / 9.0F, 1080U, 1080U);
    DK_REQUIRE_EQ(full_hd.width, 1920U);
    DK_REQUIRE_EQ(full_hd.height, 1080U);
    const VirtualSize quarter = compute_virtual_size(16.0F / 9.0F, 1080U, 1080U, 0.5F);
    DK_REQUIRE_EQ(quarter.width, 960U);
    DK_REQUIRE_EQ(quarter.height, 540U);
    const VirtualSize native = compute_virtual_size(16.0F / 9.0F, 0U, 1440U);
    DK_REQUIRE_EQ(native.height, 1440U);
    DK_REQUIRE_EQ(native.width, 2560U);
}

DK_TEST_CASE(game_screenshot_streams) {
    struct LimitedBuffer final : std::streambuf {
        explicit LimitedBuffer(usize maximum)
            : limit(maximum) {}
        auto xsputn(const char* data, std::streamsize count) -> std::streamsize override {
            static_cast<void>(data);
            if (written >= limit) {
                return 0;
            }
            const usize allowed = std::min<usize>(limit - written, static_cast<usize>(count));
            written += allowed;
            return static_cast<std::streamsize>(allowed);
        }
        auto overflow(int_type character) -> int_type override {
            if (written >= limit) {
                return traits_type::eof();
            }
            ++written;
            return character;
        }
        usize limit;
        usize written{0};
    };

    const std::vector<u8> pixels{255U, 0U, 0U, 255U, 0U, 255U, 0U, 128U};
    std::string error;
    LimitedBuffer header_buffer(0U);
    std::ostream header_stream(&header_buffer);
    DK_REQUIRE(!write_ppm(header_stream, pixels, 2U, 1U, &error));
    DK_REQUIRE(!error.empty());

    error.clear();
    LimitedBuffer row_buffer(11U);
    std::ostream row_stream(&row_buffer);
    DK_REQUIRE(!write_ppm(row_stream, pixels, 2U, 1U, &error));
    DK_REQUIRE(!error.empty());

    error.clear();
    DK_REQUIRE(!write_ppm(header_stream, pixels, 0U, 1U, &error));
    DK_REQUIRE(!error.empty());
}

DK_TEST_CASE(game_screenshot) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "domkrat3d_test.ppm";
    std::error_code ignored;
    std::filesystem::remove(path, ignored);

    const std::vector<u8> pixels{255U, 0U, 0U, 255U, 0U, 255U, 0U, 128U};
    std::string error = "dirty";
    DK_REQUIRE(write_ppm(path, pixels, 2U, 1U, &error));
    DK_REQUIRE(error.empty());

    std::ifstream stream(path, std::ios::binary);
    std::string content((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    DK_REQUIRE(content.size() > 10U);
    DK_REQUIRE_EQ(content.substr(0U, 2U), std::string("P6"));
    DK_REQUIRE_EQ(ppm_header(2U, 1U), std::string("P6\n2 1\n255\n"));
    stream.close();
    std::filesystem::remove(path, ignored);

    std::string dimension_error;
    DK_REQUIRE(!write_ppm(path, pixels, 0U, 1U, &dimension_error));
    DK_REQUIRE(!dimension_error.empty());
    DK_REQUIRE(!write_ppm(path, std::vector<u8>{1U, 2U, 3U}, 2U, 1U));
    const std::filesystem::path missing =
        std::filesystem::temp_directory_path() / "domkrat3d_missing_dir_xyz" / "out.ppm";
    DK_REQUIRE(!write_ppm(missing, pixels, 1U, 1U));
}

DK_TEST_CASE(game_null_renderer) {
    NullRenderer renderer;
    RendererConfig config{};
    config.width = 640U;
    config.height = 360U;
    config.headless = true;
    renderer.initialize(config, make_standard_library());
    DK_REQUIRE(renderer.headless());
    DK_REQUIRE_EQ(renderer.width(), 640U);
    DK_REQUIRE_EQ(renderer.height(), 360U);

    Frame frame;
    frame.stats.instances = 3U;
    frame.stats.triangles = 12U;
    renderer.render(frame);
    renderer.render(frame);
    DK_REQUIRE_EQ(renderer.frame_count(), 2U);
    DK_REQUIRE_EQ(renderer.last_stats().instances, 3U);

    renderer.resize(800U, 600U);
    DK_REQUIRE_EQ(renderer.width(), 800U);
    DK_REQUIRE_EQ(renderer.height(), 600U);
    std::vector<u8> pixels;
    u32 width = 0;
    u32 height = 0;
    DK_REQUIRE(!renderer.capture(pixels, width, height));
    DK_REQUIRE_EQ(width, 800U);
    DK_REQUIRE_EQ(height, 600U);

    renderer.shutdown();
    DK_REQUIRE_EQ(renderer.frame_count(), 0U);
}
