#include <algorithm>
#include <cmath>
#include <string>
#include <system_error>
#include <utility>

#include "domkrat3d/assets/image_loader.hpp"
#include "domkrat3d/assets/mesh_factory.hpp"
#include "domkrat3d/assets/obj_loader.hpp"
#include "domkrat3d/assets/palette.hpp"
#include "domkrat3d/audio/wav.hpp"
#include "hud.hpp"
#include "robot.hpp"
#include "shard_run_game.hpp"

namespace shard_run {

using dk::SfxKind;
using dk::u32;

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

auto theme_tint(dk::Rgba base, dk::Rgba target) noexcept -> dk::Rgba {
    const auto channel = [](dk::f32 from, dk::f32 to) {
        return dk::clamp(to / std::max(from, 0.05F), 0.0F, 2.4F);
    };
    return {channel(base.r, target.r), channel(base.g, target.g), channel(base.b, target.b), 1.0F};
}

auto billboard_rotation(dk::f32 yaw, dk::f32 pitch) noexcept -> dk::Quat {
    return dk::normalized(dk::from_axis_angle({0.0F, 1.0F, 0.0F}, yaw) *
                          dk::from_axis_angle({1.0F, 0.0F, 0.0F}, pitch));
}

auto shadow_material() noexcept -> dk::Material {
    dk::Material material{};
    material.tile = dk::TextureTile::Shadow;
    material.unlit = true;
    material.alpha_blend = true;
    material.tint = dk::palette::kShadow;
    return material;
}

}  // namespace

ShardRunGame::ShardRunGame(dk::u64 seed, dk::PostFxSettings post, bool auto_start, std::filesystem::path assets)
    : base_seed_(seed)
    , post_(post)
    , auto_start_(auto_start)
    , assets_dir_(std::move(assets))
    , logic_(seed) {}

void ShardRunGame::load_assets() {
    library_ = dk::make_standard_library();
    library_.add("pillar", dk::make_tapered_cylinder(0.55F, 0.42F, 3.2F, 6, dk::Rgba{}));
    library_.add("shard", dk::make_gem(0.32F, 3U, dk::Rgba{}));
    library_.add("shard_core", dk::make_octahedron(0.13F, dk::Rgba{}));

    for (dk::u32 index = 0; index < kLevelCount; ++index) {
        const LevelTheme& theme = level_at(index);
        library_.add("island_" + std::to_string(index),
                     dk::make_island(theme.style.island_radius,
                                     5.0F,
                                     22U,
                                     5U + index,
                                     theme.grass,
                                     theme.stone * 0.55F));
    }

    box_ = *library_.find("box");
    rock_ = *library_.find("rock");
    tree_ = *library_.find("tree");
    arch_ = *library_.find("arch");
    pillar_ = *library_.find("pillar");
    octahedron_ = *library_.find("octahedron");
    shard_ = *library_.find("shard");
    shard_core_ = *library_.find("shard_core");
    shadow_ = *library_.find("shadow");
    sprite_ = *library_.find("sprite");
    level_islands_[0] = *library_.find("island_0");
    level_islands_[1] = *library_.find("island_1");
    level_islands_[2] = *library_.find("island_2");

    if (assets_dir_.empty()) {
        return;
    }

    static constexpr const char* kTileNames[6]{"checker", "grass", "stone", "sand", "shadow", "solid"};
    for (dk::usize index = 0; index < 6U; ++index) {
        const std::filesystem::path path = assets_dir_ / "textures" / (std::string(kTileNames[index]) + ".ppm");
        std::error_code error;
        if (!std::filesystem::exists(path, error)) {
            continue;
        }
        std::optional<dk::TextureData> texture = dk::load_texture_file(path);
        if (texture.has_value() && texture->valid()) {
            texture_overrides_.tiles[index] = std::move(*texture);
        }
    }

    const std::filesystem::path model_path = assets_dir_ / "models" / "shard.obj";
    std::error_code error;
    if (std::filesystem::exists(model_path, error)) {
        std::optional<dk::MeshData> mesh = dk::load_obj_file(model_path, dk::ObjLoadOptions{});
        if (mesh.has_value() && mesh->valid()) {
            shard_ = library_.add("shard_custom", dk::scale_mesh_to_fit(std::move(*mesh), 0.72F));
        }
    }
}

void ShardRunGame::load_audio_assets() {
    if (audio_ == nullptr || !audio_->available()) {
        return;
    }
    for (u32 index = 0; index < static_cast<u32>(SfxKind::Count); ++index) {
        sfx_[index] = dk::make_sfx(static_cast<SfxKind>(index));
    }
    for (u32 index = 0; index < 3U; ++index) {
        music_[index] = dk::make_music_track(0x51A7E5U + (index * 977U));
    }
    music_[3] = dk::make_music_track(0x51A7E5U + 1999U);

    static constexpr const char* kSfxNames[]{"jump", "land", "collect", "click", "dash", "climb", "win", "lose"};
    static constexpr const char* kMusicNames[]{"music_dusk", "music_frost", "music_ember", "music_menu"};
    std::error_code error;
    for (u32 index = 0; index < static_cast<u32>(SfxKind::Count) - 1U; ++index) {
        const auto path = assets_dir_ / "audio" / (std::string(kSfxNames[index]) + ".wav");
        if (std::filesystem::exists(path, error)) {
            if (auto clip = dk::load_wav_file(path)) {
                sfx_[index] = std::move(clip);
            }
        }
    }
    for (u32 index = 0; index < 4U; ++index) {
        const auto path = assets_dir_ / "audio" / (std::string(kMusicNames[index]) + ".wav");
        if (std::filesystem::exists(path, error)) {
            if (auto clip = dk::load_wav_file(path)) {
                music_[index] = std::move(clip);
            }
        }
    }
}

void ShardRunGame::set_audio(dk::AudioEngine* audio) noexcept {
    audio_ = audio;
    if (audio_ != nullptr) {
        audio_->set_master_volume(1.0F);
    }
}

void ShardRunGame::play_sfx(SfxKind kind) {
    if (audio_ == nullptr || post_.mute || post_.sfx_volume <= 0.0F) {
        return;
    }
    const auto index = static_cast<dk::usize>(kind);
    if (index < sfx_.size() && sfx_[index]) {
        audio_->play(sfx_[index], post_.sfx_volume);
    }
}

void ShardRunGame::play_music(dk::u32 index) {
    if (audio_ == nullptr) {
        return;
    }
    if (post_.mute || post_.music_volume <= 0.0F) {
        audio_->stop_music();
        return;
    }
    if (index < music_.size() && music_[index]) {
        audio_->play_music(music_[index], post_.music_volume);
    }
}

void ShardRunGame::on_start() {
    load_assets();
    load_audio_assets();
    if (auto_start_) {
        start_level(selected_level_, true);
    } else {
        screen_ = initial_screen_;
        settings_return_ = Screen::Title;
        logic_.reset_to_title();
        play_music(3U);
    }
}

auto ShardRunGame::mesh_library() const noexcept -> const dk::MeshLibrary& {
    return library_;
}

auto ShardRunGame::post_settings() const noexcept -> dk::PostFxSettings {
    return post_;
}

auto ShardRunGame::texture_overrides() const noexcept -> const dk::TextureOverrides* {
    return texture_overrides_.empty() ? nullptr : &texture_overrides_;
}

auto ShardRunGame::wants_cursor_capture() const noexcept -> bool {
    return screen_ == Screen::Playing;
}

auto ShardRunGame::wants_quit() const noexcept -> bool {
    return quit_;
}

void ShardRunGame::start_level(dk::u32 index, bool skip_intro) {
    selected_level_ = index < kLevelCount ? index : 0U;
    const LevelTheme& theme = level_at(selected_level_);
    logic_ = ShardRunLogic(base_seed_ ^ theme.seed_salt,
                           GameConfig{theme.duration, theme.shard_count, theme.style});
    logic_.start();
    screen_ = Screen::Playing;
    screen_time_ = 0.0F;
    menu_index_ = 0;
    victory_time_ = 0.0F;
    victory_.clear();
    intro_active_ = !skip_intro;
    intro_time_ = 0.0F;
    if (intro_active_) {
        intro_ = build_intro_cutscene(theme);
    } else {
        intro_.clear();
    }
    apply_camera_settings();
    play_music(selected_level_);
}

void ShardRunGame::go_title() {
    screen_ = Screen::Title;
    screen_time_ = 0.0F;
    menu_index_ = 0;
    intro_active_ = false;
    victory_.clear();
    logic_.reset_to_title();
    play_music(3U);
}

void ShardRunGame::apply_camera_settings() {
    logic_.rig().set_distance(camera_.distance);
    logic_.rig().set_fov(camera_.fov);
    logic_.rig().set_sensitivity(0.0045F * camera_.sensitivity, 0.0035F * camera_.sensitivity);
    logic_.rig().set_invert_x(camera_.invert_x);
    logic_.rig().set_invert_y(camera_.invert_y);
    logic_.rig().set_shake_enabled(camera_.shake);
}

auto ShardRunGame::build_intro_cutscene(const LevelTheme& theme) const -> dk::CameraCutscene {
    dk::CameraCutscene cutscene;
    const dk::Vec3 start = logic_.layout().player_start;
    const dk::Vec3 target{0.0F, 1.15F, 0.0F};
    const dk::f32 radius = theme.style.arena_radius;
    cutscene.add({0.0F, {std::sin(2.1F) * radius, 7.8F, std::cos(2.1F) * radius}, target, 62.0F});
    cutscene.add({1.15F, {std::sin(1.5F) * (radius * 0.8F), 5.4F, std::cos(1.5F) * (radius * 0.8F)}, target, 58.0F});
    cutscene.add({2.3F, start + dk::Vec3{std::sin(0.25F) * 4.0F, 3.1F, std::cos(0.25F) * 4.0F},
                  start + dk::Vec3{0.0F, 1.2F, 0.0F}, 54.0F});
    cutscene.add({3.0F, logic_.rig().camera().position, logic_.rig().camera().target, camera_.fov});
    return cutscene;
}  // GCOVR_EXCL_LINE

auto ShardRunGame::build_victory_cutscene() const -> dk::CameraCutscene {
    dk::CameraCutscene cutscene;
    const dk::Camera current = logic_.rig().camera();
    const dk::Vec3 player = logic_.player().position();
    const dk::Vec3 target = player + dk::Vec3{0.0F, 1.0F, 0.0F};
    const dk::f32 angle = logic_.rig().yaw();
    cutscene.add({0.0F, current.position, current.target, current.fov_y_degrees});
    cutscene.add({2.0F, player + dk::Vec3{std::sin(angle + 0.5F) * 7.0F, 3.6F, std::cos(angle + 0.5F) * 7.0F},
                  target, 52.0F});
    cutscene.add({4.5F, player + dk::Vec3{std::sin(angle + 1.5F) * 9.0F, 5.2F, std::cos(angle + 1.5F) * 9.0F},
                  target, 58.0F});
    return cutscene;
}  // GCOVR_EXCL_LINE

void ShardRunGame::finish_intro() {
    intro_active_ = false;
    intro_time_ = 0.0F;
    apply_camera_settings();
}

auto ShardRunGame::virtual_pointer(const dk::InputState& input) const -> dk::Vec2 {
    if (input.viewport_width == 0U || input.viewport_height == 0U) {
        return {-10000.0F, -10000.0F};
    }
    return {input.mouse_x * virtual_width_ / static_cast<dk::f32>(input.viewport_width),
            input.mouse_y * virtual_height_ / static_cast<dk::f32>(input.viewport_height)};
}

void ShardRunGame::update_pointer(const dk::InputState& input) {
    if (input.cursor_captured || menu_item_count(screen_) == 0U) {
        return;
    }
    const MenuList list = menu_layout(screen_, virtual_width_, virtual_height_);
    const dk::Vec2 pointer = virtual_pointer(input);
    const std::optional<dk::usize> hit = menu_hit_test(list, pointer);
    if (!hit.has_value()) {
        return;
    }
    menu_index_ = *hit;
    if (input.was_mouse_pressed(dk::MouseButton::Left)) {
        activate_menu(*hit);
        return;
    }
    if (screen_ == Screen::Settings && *hit < kSettingCount) {
        if (input.was_mouse_pressed(dk::MouseButton::Right)) {
            apply_setting_delta(static_cast<SettingId>(*hit), -1, post_, camera_, show_fps_);
            play_sfx(SfxKind::Click);
        } else if (input.wheel != 0.0F) {
            apply_setting_delta(static_cast<SettingId>(*hit), input.wheel > 0.0F ? 1 : -1, post_, camera_, show_fps_);
            play_sfx(SfxKind::Click);
        }
    }
}

void ShardRunGame::activate_menu(dk::usize index) {
    play_sfx(SfxKind::Click);
    switch (screen_) {
        case Screen::Title:
            if (index == 0U) {
                start_level(selected_level_, false);
            } else if (index == 1U) {
                screen_ = Screen::LevelSelect;
                menu_index_ = selected_level_;
            } else if (index == 2U) {
                settings_return_ = Screen::Title;
                screen_ = Screen::Settings;
                menu_index_ = 0;
            } else if (index == 3U) {
                quit_ = true;
            }
            break;
        case Screen::LevelSelect:
            if (index < kLevelCount) {
                start_level(static_cast<dk::u32>(index), false);
            } else {
                screen_ = Screen::Title;
                menu_index_ = 0;
            }
            break;
        case Screen::Settings:
            if (index < kSettingCount) {
                apply_setting_delta(static_cast<SettingId>(index), 1, post_, camera_, show_fps_);
            } else {
                menu_back();
            }
            break;
        case Screen::Paused:
            if (index == 0U) {
                screen_ = Screen::Playing;
            } else if (index == 1U) {
                settings_return_ = Screen::Paused;
                screen_ = Screen::Settings;
                menu_index_ = 0;
            } else if (index == 2U) {
                start_level(selected_level_, false);
            } else if (index == 3U) {
                go_title();
            }
            break;
        case Screen::Won:
            if (index == 0U) {
                start_level((selected_level_ + 1U) % kLevelCount, false);
            } else if (index == 1U) {
                start_level(selected_level_, false);
            } else if (index == 2U) {
                screen_ = Screen::LevelSelect;
                menu_index_ = 0;
            } else if (index == 3U) {
                go_title();
            }
            break;
        case Screen::Lost:
            if (index == 0U) {
                start_level(selected_level_, false);
            } else if (index == 1U) {
                screen_ = Screen::LevelSelect;
                menu_index_ = 0;
            } else if (index == 2U) {
                go_title();
            }
            break;
        case Screen::Playing:  // GCOVR_EXCL_LINE
            break;  // GCOVR_EXCL_LINE
    }
}

void ShardRunGame::menu_back() {
    play_sfx(SfxKind::Click);
    switch (screen_) {
        case Screen::Settings:
            screen_ = settings_return_;
            menu_index_ = 0;
            break;
        case Screen::LevelSelect:
            screen_ = Screen::Title;
            menu_index_ = 0;
            break;
        case Screen::Paused:
            screen_ = Screen::Playing;
            break;
        case Screen::Won:
        case Screen::Lost:
            go_title();
            break;
        case Screen::Title:
        case Screen::Playing:
            break;
    }
}

void ShardRunGame::update_menu(const dk::InputState& input, dk::f32 delta_seconds) {
    static_cast<void>(delta_seconds);
    const dk::usize count = menu_item_count(screen_);
    if (count == 0U) {
        return;
    }
    if (input.was_pressed(dk::Key::Up)) {
        menu_index_ = (menu_index_ + count - 1U) % count;
    }
    if (input.was_pressed(dk::Key::Down)) {
        menu_index_ = (menu_index_ + 1U) % count;
    }
    if (screen_ == Screen::Settings && menu_index_ < kSettingCount) {
        if (input.was_pressed(dk::Key::Left)) {
            apply_setting_delta(static_cast<SettingId>(menu_index_), -1, post_, camera_, show_fps_);
            play_sfx(SfxKind::Click);
        }
        if (input.was_pressed(dk::Key::Right)) {
            apply_setting_delta(static_cast<SettingId>(menu_index_), 1, post_, camera_, show_fps_);
            play_sfx(SfxKind::Click);
        }
    }
    if (input.was_pressed(dk::Key::Enter) || input.was_pressed(dk::Key::Space)) {
        activate_menu(menu_index_);
    }
    if (input.was_pressed(dk::Key::Escape)) {
        menu_back();
    }
}

void ShardRunGame::update_playing(const dk::InputState& input, dk::f32 delta_seconds) {
    if (intro_active_) {
        intro_time_ += delta_seconds;
        const bool skipped = input.was_pressed(dk::Key::Enter) || input.was_pressed(dk::Key::Space) ||
                             input.was_mouse_pressed(dk::MouseButton::Left) || input.is_down(dk::Key::W) ||
                             input.is_down(dk::Key::A) || input.is_down(dk::Key::S) || input.is_down(dk::Key::D);
        if (intro_time_ >= intro_.duration() || skipped) {
            finish_intro();
            if (!skipped) {
                return;
            }
        } else {
            return;
        }
    }

    if (input.was_pressed(dk::Key::Escape) || input.was_pressed(dk::Key::P)) {
        screen_ = Screen::Paused;
        menu_index_ = 0;
        return;
    }

    apply_camera_settings();
    if (std::abs(input.wheel) > 0.0F) {
        camera_.distance = dk::clamp(camera_.distance - (input.wheel * 0.4F), 3.0F, 10.0F);
        logic_.rig().set_distance(camera_.distance);
    }

    GameInput game_input{};
    game_input.player.move = {input.axis(dk::Key::A, dk::Key::D), input.axis(dk::Key::S, dk::Key::W)};
    game_input.player.jump = input.was_pressed(dk::Key::Space);
    game_input.player.sprint = input.is_down(dk::Key::LeftShift);
    game_input.player.climb = input.is_down(dk::Key::C);
    game_input.player.dash = input.was_pressed(dk::Key::F);
    if (input.cursor_captured || input.is_mouse_down(dk::MouseButton::Left)) {
        game_input.look.x = input.mouse_delta_x;
        game_input.look.y = -input.mouse_delta_y;
    }
    game_input.look.x += input.axis(dk::Key::Q, dk::Key::E) * 220.0F * delta_seconds;
    game_input.restart = input.was_pressed(dk::Key::R);
    game_input.confirm = input.was_pressed(dk::Key::Enter);

    logic_.update(delta_seconds, game_input);
    const dk::u32 events = logic_.consume_events();
    if ((events & static_cast<dk::u32>(GameEvent::Jump)) != 0U) {
        play_sfx(SfxKind::Jump);
    }
    if ((events & static_cast<dk::u32>(GameEvent::Land)) != 0U) {
        play_sfx(SfxKind::Land);
    }
    if ((events & static_cast<dk::u32>(GameEvent::Collect)) != 0U) {
        play_sfx(SfxKind::Collect);
    }
    if ((events & static_cast<dk::u32>(GameEvent::Restart)) != 0U) {
        play_sfx(SfxKind::Click);
    }
    if ((events & static_cast<dk::u32>(GameEvent::Climb)) != 0U) {
        play_sfx(SfxKind::Climb);
    }
    if ((events & static_cast<dk::u32>(GameEvent::Dash)) != 0U) {
        play_sfx(SfxKind::Dash);
        logic_.rig().add_trauma(0.18F);
    }

    if (logic_.phase() == GamePhase::Won) {
        const dk::f32 elapsed = logic_.elapsed();
        if (elapsed > 0.0F && (best_times_[selected_level_] <= 0.0F || elapsed < best_times_[selected_level_])) {
            best_times_[selected_level_] = elapsed;
        }
        victory_ = build_victory_cutscene();
        victory_time_ = 0.0F;
        screen_ = Screen::Won;
        menu_index_ = 0;
        if (audio_ != nullptr) {
            audio_->stop_music();
        }
        play_sfx(SfxKind::Win);
    } else if (logic_.phase() == GamePhase::Lost) {
        screen_ = Screen::Lost;
        menu_index_ = 0;
        if (audio_ != nullptr) {
            audio_->stop_music();
        }
        play_sfx(SfxKind::Lose);
    }
}

void ShardRunGame::update(const dk::InputState& input, dk::f32 delta_seconds) {
    time_ += delta_seconds;
    screen_time_ += delta_seconds;
    fps_accumulator_ += delta_seconds;
    ++fps_frames_;
    if (fps_accumulator_ >= 0.5F) {
        fps_ = static_cast<dk::f32>(fps_frames_) / fps_accumulator_;
        fps_accumulator_ = 0.0F;
        fps_frames_ = 0U;
    }
    last_captured_ = input.cursor_captured;
    if (post_.mute != audio_muted_ || std::abs(post_.music_volume - audio_music_volume_) > 0.001F) {
        const bool was_audible = !audio_muted_ && audio_music_volume_ > 0.001F;
        audio_muted_ = post_.mute;
        audio_music_volume_ = post_.music_volume;
        if (audio_ != nullptr) {
            if (audio_muted_ || post_.music_volume <= 0.0F) {
                audio_->stop_music();
            } else if (was_audible) {
                audio_->set_music_volume(post_.music_volume);
            } else if (screen_ == Screen::Playing || screen_ == Screen::Paused ||
                       (screen_ == Screen::Settings && settings_return_ == Screen::Paused)) {
                play_music(selected_level_);
            } else {
                play_music(3U);
            }
        }
    }
    if (input.was_pressed(dk::Key::F1)) {
        show_debug_ = !show_debug_;
    }

    if (screen_ == Screen::Title || screen_ == Screen::LevelSelect ||
        (screen_ == Screen::Settings && settings_return_ == Screen::Title)) {
        logic_.update(delta_seconds, GameInput{});
    }

    if (screen_ == Screen::Playing) {
        update_playing(input, delta_seconds);
    } else {
        update_pointer(input);
        if (screen_ == Screen::Won || screen_ == Screen::Lost) {
            logic_.update(delta_seconds, GameInput{});
            victory_time_ += delta_seconds;
        }
        update_menu(input, delta_seconds);
    }
}

auto ShardRunGame::current_camera() const -> dk::Camera {
    if (screen_ == Screen::Title || screen_ == Screen::LevelSelect ||
        (screen_ == Screen::Settings && settings_return_ == Screen::Title)) {
        return logic_.title_camera();
    }
    if (intro_active_) {
        return intro_.sample(intro_time_);
    }
    if (screen_ == Screen::Won && !victory_.empty()) {
        return victory_.sample(victory_time_);
    }
    return logic_.rig().camera();
}

void ShardRunGame::add_world(dk::Frame& frame) {
    dk::Scene& scene = frame.scene;
    const LevelTheme& theme = level_at(selected_level_);
    dk::Material island_material = dk::Material::lit(dk::TextureTile::Grass);
    island_material.uv_scale = 2.5F;
    scene.add_instance({level_islands_[selected_level_], dk::Transform{}, island_material});

    const dk::Rgba stone_ratio = theme_tint(dk::palette::kStone, theme.stone);
    for (const PropPlacement& prop : logic_.layout().props) {
        dk::Instance instance{};
        instance.transform = scaled_transform(prop.position, prop.yaw, prop.scale);
        instance.material.tint = prop.tint;
        switch (prop.kind) {
            case PropKind::Pillar:
                instance.mesh = pillar_;
                instance.material.tile = dk::TextureTile::Sand;
                instance.material.tint = prop.tint * stone_ratio;
                scene.add_instance(instance);
                scene.add_instance({shadow_,
                                    scaled_transform({prop.position.x, 0.02F, prop.position.z}, 0.0F,
                                                     1.4F * prop.scale),
                                    shadow_material()});
                break;
            case PropKind::Rock:
                instance.mesh = rock_;
                instance.material.tile = dk::TextureTile::Stone;
                instance.material.tint = prop.tint * stone_ratio;
                scene.add_instance(instance);
                scene.add_instance({shadow_,
                                    scaled_transform({prop.position.x, 0.02F, prop.position.z}, 0.0F,
                                                     1.8F * prop.scale),
                                    shadow_material()});
                break;
            case PropKind::Tree:
                instance.mesh = tree_;
                instance.material.tile = dk::TextureTile::Grass;
                instance.material.tint = theme_tint(dk::palette::kGrass, theme.grass);
                scene.add_instance(instance);
                scene.add_instance({shadow_,
                                    scaled_transform({prop.position.x, 0.02F, prop.position.z}, 0.0F,
                                                     1.7F * prop.scale),
                                    shadow_material()});
                break;
            case PropKind::Arch:
                instance.mesh = arch_;
                instance.material.tile = dk::TextureTile::Stone;
                instance.material.tint = prop.tint * stone_ratio;
                scene.add_instance(instance);
                break;
            case PropKind::Crystal: {
                instance.mesh = octahedron_;
                dk::Material crystal = dk::Material::lit(dk::TextureTile::Solid);
                crystal.tint = theme.stone * 0.8F;
                crystal.emissive = 0.0F;
                instance.transform.scale = instance.transform.scale * 0.45F;
                instance.material = crystal;
                scene.add_instance(instance);
                break;
            }
            case PropKind::DistantIsland:
                instance.mesh = level_islands_[selected_level_];
                instance.material.tile = dk::TextureTile::Stone;
                instance.material.tint = theme.stone * 0.55F;
                scene.add_instance(instance);
                break;
        }
    }
}

void ShardRunGame::add_shards(dk::Frame& frame) {
    const LevelTheme& theme = level_at(selected_level_);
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
        dk::Material shard_material = dk::Material::lit(dk::TextureTile::Solid);
        shard_material.tint = theme.accent.with_alpha(0.72F);
        shard_material.emissive = 0.55F;
        shard_material.alpha_blend = true;
        dk::Transform halo_transform = transform;
        halo_transform.rotation = billboard_rotation(logic_.rig().yaw(), logic_.rig().pitch());
        halo_transform.scale = {1.55F, 1.55F, 1.55F};
        dk::Material halo_material = dk::Material::glow(theme.accent.with_alpha(0.55F));
        halo_material.tile = dk::TextureTile::Shadow;
        halo_material.emissive = 0.0F;
        halo_material.alpha_blend = true;
        frame.scene.add_instance({sprite_, halo_transform, halo_material});

        frame.scene.add_instance({shard_, transform, shard_material});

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
        material.tile = dk::TextureTile::Shadow;
        material.alpha_blend = true;
        dk::Transform transform{};
        transform.position = particle.position;
        transform.rotation = billboard_rotation(logic_.rig().yaw(), logic_.rig().pitch());
        transform.scale = {particle.size, particle.size, particle.size};
        frame.scene.add_instance({sprite_, transform, material});
    }
}

void ShardRunGame::add_lights(dk::Frame& frame) {
    const LevelTheme& theme = level_at(selected_level_);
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
        light.color = theme.accent;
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
    frame.post.fade = intro_active_ ? 0.0F : logic_.fade();

    if (frame.context.virtual_width != 0U && frame.context.virtual_height != 0U) {
        virtual_width_ = static_cast<dk::f32>(frame.context.virtual_width);
        virtual_height_ = static_cast<dk::f32>(frame.context.virtual_height);
    }

    const LevelTheme& theme = level_at(selected_level_);
    dk::Scene& scene = frame.scene;
    scene.camera = current_camera();
    scene.fog = {theme.fog, theme.fog_start, theme.fog_end};
    scene.sky_zenith = theme.sky_zenith;
    scene.sun = {theme.sun_direction, theme.sun_color, 1.15F};

    frame.scene.instances.reserve(320U);
    add_world(frame);
    add_shards(frame);
    add_player(frame);
    add_particles(frame);
    add_lights(frame);

    HudInfo info{};
    info.level_name = theme.name;
    info.accent = theme.accent;
    info.stats = frame.stats;
    info.fps = fps_;
    info.show_fps = show_fps_;
    info.show_debug = show_debug_;
    info.captured = last_captured_ || screen_ != Screen::Playing;
    info.show_end_panel = screen_ == Screen::Playing;
    info.player_position = logic_.player().position();
    info.camera_position = scene.camera.position;
    info.climbing = logic_.player().climbing();
    info.dash_cooldown = logic_.player().dash_cooldown();

    if (screen_ == Screen::Title) {
        draw_menu(frame.ui, screen_, menu_index_, selected_level_, best_times_, post_, camera_, show_fps_, fps_,
                  virtual_width_, virtual_height_);
        return;
    }
    if (screen_ == Screen::LevelSelect || screen_ == Screen::Settings || screen_ == Screen::Paused ||
        screen_ == Screen::Won || screen_ == Screen::Lost) {
        if (screen_ != Screen::Settings || settings_return_ != Screen::Title) {
            build_hud(frame.ui, logic_, virtual_width_, virtual_height_, info);
        }
        draw_menu(frame.ui, screen_, menu_index_, selected_level_, best_times_, post_, camera_, show_fps_, fps_,
                  virtual_width_, virtual_height_);
        return;
    }

    if (intro_active_) {
        const dk::f32 scale = dk::clamp(virtual_height_ / 480.0F, 1.0F, 4.0F);
        frame.ui.add_rect({0.0F, virtual_height_ * 0.5F - (34.0F * scale), virtual_width_, 68.0F * scale},
                          dk::palette::kInk.with_alpha(0.45F));
        frame.ui.add_text_centered({virtual_width_ * 0.5F, virtual_height_ * 0.5F - (10.0F * scale)},
                                   std::string(theme.name) + "  /  " + theme.tagline,
                                   1.6F * scale,
                                   theme.accent);
        frame.ui.add_text_centered({virtual_width_ * 0.5F, virtual_height_ * 0.5F + (16.0F * scale)},
                                   "CLICK OR PRESS ENTER TO SKIP",
                                   0.9F * scale,
                                   dk::palette::kPaper.with_alpha(0.7F));
        return;
    }

    build_hud(frame.ui, logic_, virtual_width_, virtual_height_, info);
}

}  // namespace shard_run
