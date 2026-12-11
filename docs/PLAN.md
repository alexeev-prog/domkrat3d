# Plan

Status: 0.2.0, delivered as a small but complete engine slice with a modern render path.

## Vision

Domkrat3D is a compact C++20/Vulkan engine that is small enough to read in an
afternoon and complete enough to ship a playable example. The target look is
the PlayStation 2 era: low triangle counts, tiny textures, vertex snapping,
affine texture mapping, dithered colour, fog and a deliberately limited palette.
Modern presets keep the geometry and palette but render at native FHD/2K/4K
with FXAA, linear texture sampling and colour grading.

The engine is not a framework for AAA production. It is a reference-quality
mini engine that demonstrates how a modern renderer can reproduce a specific
aesthetic without hiding the details behind a large abstraction layer.

## Goals

1. A portable core that builds and runs without a GPU, a window or Vulkan.
2. One Vulkan renderer with a readable frame graph: scene pass, post pass,
   UI pass, swapchain or headless output.
3. A deterministic example game (`Shard Run`) with three levels, menus,
   pause/settings screens, cutscenes and a compass HUD.
4. Visual rules that are measurable, not vibes: virtual resolution, texture
   size, colour levels, UV interpolation, fog range, palette.
5. Runtime asset loading for OBJ models and PPM textures.
6. Tests and a coverage gate for all deterministic code.
6. Documentation that explains both the architecture and the visual design.
7. Reproducible builds on Linux, with CI and a published documentation site.

## Non-goals

- Editor, scene serialisation, asset baking pipeline, audio, networking.
- Skeletal animation, physics engine, ECS, multi-threading of the renderer.
- Vulkan 1.3 dynamic rendering, ray tracing, bindless descriptors.
- Windows/macOS release binaries. The code is portable, but Linux is the
  supported build target for 0.2.0.
- Drop-in compatibility with the previous OpenGL prototype in this repository.

## Quality attributes

| Attribute | How it is enforced |
| --- | --- |
| Correctness | Unit tests for maths, geometry, assets, scene, culling, game logic; `-Werror`; Vulkan validation in debug |
| Determinism | Seeded `Random`; game logic depends only on seed and inputs; no wall-clock in simulation |
| Testability | `core` has no Vulkan/GLFW dependency; `IRenderer` + `NullRenderer`; headless capture |
| Performance | One vertex/index buffer per mesh, per-instance push constants, two frames in flight, no per-frame heap growth in the render path |
| Readability | Small headers, value types, explicit ownership, no hidden globals |
| Portability | C++20 only, no compiler extensions, platform code isolated in `src/platform` |
| Reproducibility | CMake presets, pinned CI images, shader compilation at build time |

## Design principles

### SOLID

- **Single responsibility**: `MeshFactory` builds meshes, `Scene` stores
  instances, `DrawList` is the renderer's input, `VulkanRenderer` records GPU
  work. `Application` owns the loop, not the game.
- **Open/closed**: new meshes are data (`MeshLibrary`), new materials are
  parameter changes, new post effects are presets plus shader parameters.
  Adding a prop does not require editing the renderer.
- **Liskov substitution**: `NullRenderer` and `VulkanRenderer` are
  interchangeable through `IRenderer`; tests use the null backend.
- **Interface segregation**: `IRenderer` exposes only initialise, resize,
  render, capture and shutdown. `Game` exposes only the four hooks the loop
  needs.
- **Dependency inversion**: the portable core does not include Vulkan or GLFW;
  the runtime depends on the core, not the other way round.

### DRY

- One vertex format (`Vertex`) and one index type (`u16`) for all meshes.
- One uniform block (`UniformData`) shared by scene, sky and UI shaders.
- One push-constant block (`ScenePush`) for every mesh draw.
- One source of palette colours (`palette.hpp`), reused by the demo and docs.
- One coverage gate script used by developers and CI.

### KISS

- No ECS, no reflection, no runtime shader compiler, no plugin system.
- The scene is a snapshot. The renderer does not retain game state.
- Geometry is procedural. There is no asset loader to configure.
- The test framework is one header and one `main`.

### ACID for frames

The acronym is used here in the database sense, applied to a frame:

- **Atomic**: a frame is built completely before it is submitted. The renderer
  never sees a half-updated scene.
- **Consistent**: `Scene::validate` checks meshes, transforms, lights and
  camera before the draw list is built.
- **Isolated**: game state, frame snapshot and GPU resources are separate
  lifetimes. A resize or preset change does not mutate game logic.
- **Durable**: deterministic state advances only through `update`; replaying
  the same seed and inputs produces the same simulation state.

## Milestones

| Milestone | Deliverable | Acceptance |
| --- | --- | --- |
| M0 | Repository audit | Old OpenGL prototype understood; dependencies and build removed or isolated |
| M1 | Portable core | C++20 library builds with no GPU; maths, geometry, assets, scene, input, CLI |
| M2 | Deterministic demo logic | `Shard Run` world, player, shards, timer, win/lose; unit tests |
| M3 | Vulkan renderer | Swapchain and headless output; scene, sky, UI and post passes |
| M4 | PS2 look | virtual targets from 360p to 4K, vertex snap, affine UV, dither, fog, scanlines, palette |
| M5 | Quality gate | 99.5% line / 100% function coverage of portable code; sanitizer build; CI |
| M6 | Publication | README, architecture/design docs, Doxygen, Pages workflow, screenshots | Pages workflow ready; deployment runs on push to `main` |

All code and documentation milestones are complete for 0.2.0. The Pages deployment is triggered by the next push to `main`.

## Risks and mitigations

| Risk | Mitigation |
| --- | --- |
| Vulkan is verbose and easy to get subtly wrong | Classic render passes, one code path, validation layers, headless smoke test |
| Visual tuning becomes subjective | Written style rules and numeric presets in `PS2_STYLE.md` |
| Portable code accidentally depends on the GPU | Separate `domkrat3d_core` target; headers never include Vulkan |
| Coverage becomes a vanity metric | Coverage scope is documented; renderer is covered by integration smoke tests |
| Procedural assets look generic | Curated palette, constrained triangle budget, hand-tuned world layout |

## Roadmap after 0.2.0

- Textured sprite particles and a simple material graph.
- Camera rails and cinematic triggers.
- Scene serialisation to a compact text format.
- Optional dynamic rendering backend behind the same `IRenderer`.
- Windows build via vcpkg presets.

These are intentionally outside the 0.2.0 contract.

## Definition of done for 0.2.0

- `cmake --preset dev && cmake --build --preset dev && ctest --preset dev`
  passes.
- `tools/coverage_gate.py` reports 99.5% lines and 100% functions for the portable
  scope.
- `shard_run --headless --frames 120 --screenshot out.ppm` exits 0 and writes a
  non-empty image on a machine with a Vulkan 1.1 driver.
- Documentation builds with Doxygen and is deployed by the Pages workflow.
- README, BUILDING, CHANGELOG and CONTRIBUTING describe the current tree, not
  the old prototype.
