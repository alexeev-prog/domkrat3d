# Domkrat3D

A small C++20/Vulkan engine with a PlayStation 2-era low-poly soul.

This site documents the public API and the design of version 0.2.0. Start with
the pages below, then browse the namespaces and classes.

## Design documents

- [Plan](plan.html) — goals, quality attributes, milestones.
- [Architecture](architecture.html) — modules, frame lifecycle, Vulkan
  backend, determinism.
- [PS2 style guide](ps2_style.html) — visual rules, palette, presets,
  what to avoid.
- [Gameplay, levels and UI](gameplay.html) — screen flow, levels, cutscenes,
  settings and runtime assets.
- [Testing and coverage](coverage.html) — scope, gate, test layers.
## Architecture decisions

- [0001: Vulkan 1.1 with classic render passes](adr_0001.html#vulkan-1-1-classic-passes.html)
- [0002: Portable core without GPU types](adr_0002.html#portable-core.html)
- [0003: Procedural assets and a tiny texture atlas](adr_0003.html#procedural-assets.html)
- [0004: Scene snapshot and draw list, no ECS](adr_0004.html#scene-snapshot.html)
- [0005: Two frames in flight](adr_0005.html#two-frames-in-flight.html)
- [0006: Minimal test framework and scoped coverage gate](adr_0006.html#test-framework-and-coverage.html)
- [0007: Headless rendering and PPM capture](adr_0007.html#headless-and-ppm.html)

## Public API at a glance

| Header | Purpose |
| --- | --- |
| `domkrat3d/core/math.hpp` | vectors, quaternions, matrices, projections |
| `domkrat3d/core/geometry.hpp` | rays, planes, spheres, AABBs, frustum |
| `domkrat3d/assets/mesh.hpp` | mesh data and mesh library |
| `domkrat3d/assets/mesh_factory.hpp` | procedural primitives |
| `domkrat3d/assets/texture.hpp` | atlas, texture overrides, font atlas |
| `domkrat3d/assets/obj_loader.hpp` | Wavefront OBJ loading |
| `domkrat3d/assets/image_loader.hpp` | P3/P6 PPM loading |
| `domkrat3d/assets/palette.hpp` | demo palette |
| `domkrat3d/scene/camera.hpp` | camera and view-projection |
| `domkrat3d/scene/camera_rig.hpp` | smoothed third-person camera |
| `domkrat3d/scene/camera_cutscene.hpp` | keyframed camera sequences |
| `domkrat3d/scene/scene.hpp` | scene snapshot, lights, fog |
| `domkrat3d/scene/culling.hpp` | draw list and frustum culling |
| `domkrat3d/render/frame.hpp` | frame, context, statistics |
| `domkrat3d/render/renderer.hpp` | renderer interface and null backend |
| `domkrat3d/render/post_fx.hpp` | style presets, modern post settings and resolution |
| `domkrat3d/render/ui.hpp` | batched quads and bitmap text |
| `domkrat3d/game/*` | input, player, particles, CLI |
| `domkrat3d/engine/application.hpp` | windowed and headless loop |
| `domkrat3d/engine/game.hpp` | game interface |
| `domkrat3d/render/vulkan_renderer.hpp` | Vulkan backend (runtime only) |

## Quick start

```cpp
#include "domkrat3d/engine/application.hpp"

class MyGame final : public dk::Game {
  public:
    void on_start() override;
    auto mesh_library() const noexcept -> const dk::MeshLibrary& override;
    void update(const dk::InputState& input, dk::f32 delta) override;
    void build_frame(dk::Frame& frame) override;
};

int main() {
    dk::Logger logger;
    dk::AppConfig config{};
    dk::Application app(config, logger);
    MyGame game;
    return app.run(game);
}
```

The example game in `examples/shard_run` is the reference implementation.

## Building

See [BUILDING.md](md_BUILDING.html) in the repository root. The short version:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

## Licence

GNU General Public License v3.0. See `LICENSE`.
