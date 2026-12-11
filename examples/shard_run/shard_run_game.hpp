#pragma once

#include "domkrat3d/assets/mesh.hpp"
#include "domkrat3d/engine/game.hpp"
#include "domkrat3d/render/frame.hpp"
#include "game_logic.hpp"

namespace shard_run {

class ShardRunGame final : public dk::Game {
  public:
    ShardRunGame(dk::u64 seed, dk::PostFxSettings post, bool auto_start = false);

    void on_start() override;
    [[nodiscard]] auto mesh_library() const noexcept -> const dk::MeshLibrary& override;
    void update(const dk::InputState& input, dk::f32 delta_seconds) override;
    void build_frame(dk::Frame& frame) override;

    [[nodiscard]] auto logic() noexcept -> ShardRunLogic& {
        return logic_;
    }
    [[nodiscard]] auto logic() const noexcept -> const ShardRunLogic& {
        return logic_;
    }

  private:
    void add_world(dk::Frame& frame);
    void add_player(dk::Frame& frame);
    void add_shards(dk::Frame& frame);
    void add_particles(dk::Frame& frame);
    void add_lights(dk::Frame& frame);
    [[nodiscard]] auto shadow_material() const noexcept -> dk::Material;

    ShardRunLogic logic_;
    dk::MeshLibrary library_;
    dk::PostFxSettings post_{};
    bool auto_start_{false};
    dk::f32 time_{0.0F};

    dk::MeshId island_{dk::kInvalidMesh};
    dk::MeshId box_{dk::kInvalidMesh};
    dk::MeshId rock_{dk::kInvalidMesh};
    dk::MeshId tree_{dk::kInvalidMesh};
    dk::MeshId arch_{dk::kInvalidMesh};
    dk::MeshId pillar_{dk::kInvalidMesh};
    dk::MeshId octahedron_{dk::kInvalidMesh};
    dk::MeshId shard_{dk::kInvalidMesh};
    dk::MeshId shard_core_{dk::kInvalidMesh};
    dk::MeshId shadow_{dk::kInvalidMesh};
};

}  // namespace shard_run
