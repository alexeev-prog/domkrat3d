#pragma once

#include <array>
#include <filesystem>

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/audio/audio.hpp"
#include "domkrat3d/audio/synth.hpp"
#include "domkrat3d/assets/texture.hpp"
#include "domkrat3d/engine/game.hpp"
#include "domkrat3d/scene/camera_cutscene.hpp"
#include "game_logic.hpp"
#include "levels.hpp"
#include "menu.hpp"

namespace shard_run {

class ShardRunGame final : public dk::Game {
  public:
    explicit ShardRunGame(dk::u64 seed = 0x5EED5EEDULL,
                          dk::PostFxSettings post = {},
                          bool auto_start = false,
                          std::filesystem::path assets = "assets");

    void on_start() override;
    [[nodiscard]] auto mesh_library() const noexcept -> const dk::MeshLibrary& override;
    void update(const dk::InputState& input, dk::f32 delta_seconds) override;
    void build_frame(dk::Frame& frame) override;

    [[nodiscard]] auto post_settings() const noexcept -> dk::PostFxSettings override;
    [[nodiscard]] auto texture_overrides() const noexcept -> const dk::TextureOverrides* override;
    [[nodiscard]] auto wants_cursor_capture() const noexcept -> bool override;
    [[nodiscard]] auto wants_quit() const noexcept -> bool override;
    void set_audio(dk::AudioEngine* audio) noexcept override;

    [[nodiscard]] auto logic() noexcept -> ShardRunLogic& {
        return logic_;
    }
    [[nodiscard]] auto logic() const noexcept -> const ShardRunLogic& {
        return logic_;
    }
    [[nodiscard]] auto screen() const noexcept -> Screen {
        return screen_;
    }
    [[nodiscard]] auto selected_level() const noexcept -> dk::u32 {
        return selected_level_;
    }
    void set_initial_level(dk::u32 index) noexcept {
        selected_level_ = index < kLevelCount ? index : 0U;
    }
    void set_initial_screen(Screen screen) noexcept {
        initial_screen_ = screen;
    }
    void set_debug(bool enabled) noexcept {
        show_debug_ = enabled;
        if (enabled) {
            show_fps_ = true;
        }
    }

  private:
    void load_assets();
    void load_audio_assets();
    void play_sfx(dk::SfxKind kind);
    void play_music(dk::u32 index);
    void start_level(dk::u32 index, bool skip_intro);
    void go_title();
    void update_playing(const dk::InputState& input, dk::f32 delta_seconds);
    void update_menu(const dk::InputState& input, dk::f32 delta_seconds);
    void activate_menu(dk::usize index);
    void menu_back();
    void finish_intro();
    void apply_camera_settings();
    void update_pointer(const dk::InputState& input);
    [[nodiscard]] auto virtual_pointer(const dk::InputState& input) const -> dk::Vec2;
    [[nodiscard]] auto current_camera() const -> dk::Camera;
    [[nodiscard]] auto build_intro_cutscene(const LevelTheme& theme) const -> dk::CameraCutscene;
    [[nodiscard]] auto build_victory_cutscene() const -> dk::CameraCutscene;
    void add_world(dk::Frame& frame);
    void add_shards(dk::Frame& frame);
    void add_player(dk::Frame& frame);
    void add_particles(dk::Frame& frame);
    void add_lights(dk::Frame& frame);

    dk::u64 base_seed_{0};
    dk::PostFxSettings post_{};
    bool auto_start_{false};
    std::filesystem::path assets_dir_;
    dk::MeshLibrary library_{};
    dk::TextureOverrides texture_overrides_{};
    std::array<dk::MeshId, kLevelCount> level_islands_{};
    dk::MeshId box_{dk::kInvalidMesh};
    dk::MeshId rock_{dk::kInvalidMesh};
    dk::MeshId tree_{dk::kInvalidMesh};
    dk::MeshId arch_{dk::kInvalidMesh};
    dk::MeshId pillar_{dk::kInvalidMesh};
    dk::MeshId octahedron_{dk::kInvalidMesh};
    dk::MeshId shard_{dk::kInvalidMesh};
    dk::MeshId shard_core_{dk::kInvalidMesh};
    dk::MeshId shadow_{dk::kInvalidMesh};
    dk::MeshId sprite_{dk::kInvalidMesh};
    ShardRunLogic logic_;
    Screen screen_{Screen::Title};
    Screen initial_screen_{Screen::Title};
    Screen settings_return_{Screen::Title};
    dk::u32 selected_level_{0};
    dk::usize menu_index_{0};
    CameraSettings camera_{};
    bool show_fps_{true};
    bool show_debug_{false};
    bool last_captured_{false};
    dk::f32 time_{0.0F};
    dk::f32 screen_time_{0.0F};
    dk::f32 fps_{0.0F};
    dk::f32 fps_accumulator_{0.0F};
    dk::u32 fps_frames_{0};
    std::array<dk::f32, kLevelCount> best_times_{};
    dk::CameraCutscene intro_{};
    dk::CameraCutscene victory_{};
    bool intro_active_{false};
    dk::f32 intro_time_{0.0F};
    dk::f32 victory_time_{0.0F};
    bool quit_{false};
    dk::AudioEngine* audio_{nullptr};
    bool audio_muted_{false};
    dk::f32 audio_music_volume_{0.45F};
    std::array<dk::AudioClipPtr, static_cast<dk::usize>(dk::SfxKind::Count)> sfx_{};
    std::array<dk::AudioClipPtr, 4> music_{};
    dk::f32 virtual_width_{640.0F};
    dk::f32 virtual_height_{360.0F};
};

}  // namespace shard_run
