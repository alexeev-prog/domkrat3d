# Architecture

## Overview

Domkrat3D is split into a portable core and a thin Vulkan runtime. The core can
be built and tested on any machine with a C++20 compiler; the runtime adds
Vulkan, GLFW and shader compilation.

```
                 +--------------------------------------+
                 |              examples                |
                 |            shard_run game            |
                 +------------------+-------------------+
                                    |
             +----------------------+----------------------+
             |                                             |
     +-------v--------+                           +--------v--------+
     |    domkrat3d   |                           |    platform     |
     |     engine     |                           |  GLFW window    |
     |  (Vulkan impl) |                           +--------+--------+
     +-------+--------+                                    |
             |                                             |
     +-------v--------+       +---------------------+      |
     |     render     |<------|     scene/assets    |      |
     |  IRenderer/UI  |       |  mesh/camera/cull   |      |
     +-------+--------+       +----------+----------+      |
             |                           |                 |
             +-------------+-------------+-----------------+
                           |
                  +--------v--------+
                  |      core       |
                  | math/geometry/  |
                  | random/time/log |
                  +-----------------+
```

Include dependency rule: arrows never point from `core` to `render`, from
`scene` to Vulkan, or from `examples` to `src/engine/vulkan`.

## Targets

| Target | Kind | Depends on | Purpose |
| --- | --- | --- | --- |
| `domkrat3d_core` | static library | C++ standard library | Portable engine: maths, assets, scene, input, CLI, UI, post settings |
| `domkrat3d_engine` | static library | core, Vulkan, GLFW | Window, application loop, Vulkan renderer, screenshots |
| `shard_run_logic` | static library | core | Deterministic example game logic and HUD |
| `shard_run` | executable | shard_run_logic, engine | Playable example |
| `domkrat3d_tests` | executable | core, shard_run_logic | Unit and integration tests |

`DOMKRAT3D_BUILD_RUNTIME=OFF` builds only core, demo logic and tests. This is
the fast path used by CI coverage and by developers who do not have Vulkan
headers installed.

## Modules

### core

- `types.hpp`: fixed-width aliases (`u8`, `u32`, `f32`, `usize`), `kEpsilon`,
  `saturate`, `clamp`.
- `math.hpp`: `Vec2/3/4`, `Quat`, `Mat4`, transforms, perspective with Vulkan
  depth range `[0, 1]`, orthographic, projection helpers.
- `geometry.hpp`: `Ray`, `Plane`, `Sphere`, `Aabb`, `Frustum`, intersection and
  distance queries.
- `color.hpp`: linear `Rgba`, hex constructor, blending helpers.
- `random.hpp`: deterministic xorshift-style generator; the only source of
  randomness in the demo.
- `time.hpp`: monotonic clock and frame delta clamping.
- `log.hpp`: levels, sinks, formatted messages; `ConsoleSink`, `MemorySink`.
- `error.hpp`: `EngineError` with an `ErrorCode` and context string.

The core never includes Vulkan, GLFW or platform headers.

### assets

- `mesh.hpp`: `Vertex` (position, normal, uv, colour), `MeshData`, `MeshLibrary`.
- `mesh_factory.hpp`: procedural primitives (box, plane, disc, cylinder, cone,
  octahedron, rock, tree, arch, island, shadow quad) and
  `make_standard_library`.
- `texture.hpp`: 128x192 RGBA atlas with six 64x64 tiles (checker, grass,
  stone, sand, shadow, solid), a 384x8 bitmap font atlas and optional
  `TextureOverrides` loaded from PPM files.
- `obj_loader.hpp`: Wavefront OBJ parser with negative indices, polygon fans,
  generated normals and `scale_mesh_to_fit`.
- `image_loader.hpp`: P3/P6 PPM parser and nearest-neighbour texture resize.
- `palette.hpp`: the single source of truth for the demo palette.

Meshes are baked in model space and uploaded once. `MeshLibrary` owns them by
value; `MeshId` is a stable index into the library.

### scene

- `Camera`: position, target, up, FOV, near/far, roll; produces view and
  projection matrices.
- `CameraRig`: smoothed follow camera with yaw/pitch orbit, shoulder offset,
  sprint FOV, zoom, sensitivity, invert-X/invert-Y, optional trauma shake and
  trauma-based shake.
- `CameraCutscene`: sorted keyframes sampled with a smoothstep blend; used by
  the example intro and victory sequences.
- `Material`: texture tile, tint, emissive, UV scale, unlit and alpha flags.
- `Scene`: camera, fog, directional light, up to eight point lights, instances.
- `Scene::validate` checks finite values, non-zero directions and valid meshes;
  it is called before rendering in debug and tests.
- `culling`: frustum culling against world-space bounding spheres; produces
  `DrawList` split into opaque (mesh-major, near-to-far) and alpha
  (far-to-near) lists.

The scene is a snapshot. The renderer reads it and does not own it.

### audio

- `audio.hpp`: clips, `AudioEngine` and a null backend.
- `mixer.hpp`: 32-voice float mixer with looped music and sample-rate pitch.
- `synth.hpp`: deterministic SFX and chiptune track generation.
- `wav.hpp`: RIFF/WAVE PCM 8/16-bit loader.
- `src/engine/audio_engine.cpp`: ALSA playback thread when `ALSA_FOUND`.

### render

- `Frame`: scene, UI batch, post settings, context and statistics.
- `IRenderer`: the only renderer interface the application knows.
- `NullRenderer`: counts frames, validates configuration, useful in tests.
- `UiBatch`: batched quads and bitmap text in virtual screen coordinates.
- `PostFxSettings`: style presets (PS2, HD, clean, modern FHD/QHD/UHD,
  cinematic), render scale, FXAA, sharpening, colour grading, tone mapping,
  letterbox and validation; virtual resolution calculation with native mode.
- `screenshot`: PPM writer for headless capture.

### game

Game-facing portable helpers: input state, player controller, particles and CLI
parsing. These are reusable but remain outside the renderer.

### example

`examples/shard_run` adds the presentation layer:

- `levels.hpp/cpp`: three level themes and their `WorldStyle` definitions;
- `menu.hpp/cpp`: `Screen` state, layouts, hit testing, settings values and
  drawing for title, level select, pause, won/lost and settings;
- `hud.hpp/cpp`: scaled HUD, compass, nearest-shard guidance, FPS/debug;
- `shard_run_game.hpp/cpp`: level loading, cutscenes, mouse capture policy,
  settings application, runtime asset loading and frame assembly;
- `game_logic.hpp/cpp`: deterministic run state and shard pickup.

### engine (runtime)

- `Application`: owns the window, renderer and loop; supports windowed and
  headless modes, fixed frame count and screenshot capture.
- `platform/glfw_window`: creates the window, handles events and maps keys.
- `engine/vulkan/*`: device selection, swapchain, render passes, pipelines,
  descriptors, buffers, textures and readback.

### examples/shard_run

A complete game on top of the engine:

- `WorldLayout`: deterministic island, shards, obstacles and props.
- `ShardRunLogic`: player movement, jump, sprint, camera, shard collection,
  timer, win/lose phases, particles, best time.
- `Robot`: procedural limb pose from the player state.
- `Hud`: score, timer, shard pips, title and end panels.
- `ShardRunGame`: adapts the logic to `Game` and builds a `Frame` each tick.

## Frame lifecycle

Windowed and headless modes share one path:

1. `Application::run` initialises the window (windowed) or creates an
   offscreen renderer (headless), then calls `Game::on_start`.
2. Each iteration:
   - poll input, update time and delta;
   - `Game::update(input, delta)`;
   - `Game::build_frame(frame)` clears the frame, fills the scene, HUD and post
     settings;
   - `Renderer::render(frame)`:
     - `Scene::validate` (debug);
     - resize the virtual target if the aspect changed;
     - `build_draw_list` (frustum culling and sorting);
     - write `UniformData` and per-instance push constants;
     - record the scene pass: sky, opaque, alpha, UI;
     - record the post pass into the swapchain or headless image;
     - submit with two frames in flight; present or read back.
3. Headless mode stops after `--frames` and optionally writes a PPM screenshot.
4. Shutdown waits for the device, destroys resources and closes the window.

## Vulkan backend

- Vulkan 1.1, classic `VkRenderPass`/`VkFramebuffer`, no dynamic rendering.
- One graphics queue, two frames in flight.
- Scene target: `R8G8B8A8_UNORM` colour + `D32_SFLOAT` depth at the virtual
  resolution (native for modern presets, PS2 sizes for retro presets). Post upscales to the swapchain or headless
  output with nearest sampling.
- Pipelines: scene (depth write, cull), alpha (depth test, no write, blend),
  sky (fullscreen triangle, no depth), UI (virtual pixels, blend), post.
- Descriptors: one scene set (UBO + atlas), one post set (scene colour).
- Uniform block: 512 bytes, std140-compatible, updated per frame.
- Push constants: 96 bytes (`mat4 model`, `vec4 tint`, `vec4 params`).
- Meshes: one vertex buffer and one index buffer per library entry, uploaded
  through a staging buffer.
- Shaders: GLSL 450 compiled at build time to SPIR-V and embedded as a
  generated header; a prebuilt SPIR-V fallback exists for machines without
  `glslc`/`glslangValidator`.
- Headless output: an offscreen colour image, copied to a host-visible buffer
  and written as PPM.

## Two frames in flight

Frame `N` is recorded while frame `N-1` may still be executing. Per-frame
resources (command buffer, uniform buffer slice, fence, image-available and
render-finished semaphores) are indexed by `current_frame_`. Waiting on the
frame fence before recording guarantees that the uniform slice and command
buffer are no longer in use. The swapchain image index is independent of the
frame index; acquire semaphores are per frame.

## Culling and sorting

Bounding spheres are computed once per mesh and transformed by the instance
model matrix. The frustum is extracted from the view-projection matrix. Opaque
draws are sorted by mesh first (to reduce buffer switches) and distance second;
alpha draws are sorted back to front. The sky and UI are not scene instances: UI is screen-space and sky is a
fullscreen triangle. The island is a normal culled instance.

## Determinism

- All procedural content is derived from a `u64` seed.
- `Random` is a pure function of its state; no `std::random_device`.
- The simulation advances with the frame delta; fixed-step accumulation is a
  future feature, not a 0.2.0 guarantee.
- Game logic has no pointer identity, hash-map iteration or wall-clock input.
- The same seed and input sequence produce the same world, shard positions and
  prop layout. Tests assert this for the layout and logic.

## Error handling

Initialisation failures throw `EngineError` with an `ErrorCode` and a message.
The application catches them at the top level, logs and returns a non-zero exit
code. Validation failures in `Scene::validate` or `PostFxSettings::validate`
return `false` and an error string; tests exercise both paths. The render loop
itself does not throw for normal resize or frame conditions.

## Extending the engine

- **New mesh**: add a factory function returning `MeshData` and register it in
  the game's `MeshLibrary`. No renderer change.
- **New material**: set `Material` fields. If a new texture is needed, extend
  `TextureTile` and the atlas; the shader tile math derives from the enum.
- **New post effect**: add a parameter to `PostFxSettings`, pack it into the
  post push constants and read it in `post.frag`.
- **New game**: implement `Game` and pass it to `Application`. The portable
  logic can be tested without a renderer.
- **New backend**: implement `IRenderer`; the application and game do not
  change.

## Known limitations

- Single-threaded renderer; no async compute or transfer queue.
- No mipmaps; nearest filtering is intentional for the PS2 look.
- No MSAA; the low resolution and dither are part of the style.
- No scene serialisation; worlds are generated.
- Vulkan validation is enabled only when requested (`--validation`).
