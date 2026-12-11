# Changelog

All notable changes to this project are documented in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project follows [Semantic Versioning](https://semver.org/).

## [0.2.0] - 2026-12-11

### Added

- Native FHD/2K/4K rendering with render scale, `modern-fhd`, `modern-qhd`,
  `modern-uhd` and `cinematic` presets.
- FXAA, sharpening, saturation/contrast grading, ACES tone mapping, letterbox
  and linear atlas sampling for modern presets.
- Three levels with distinct palettes, layouts, fog and sky: Dusk Isle, Frost
  Reef and Ember Caldera.
- Title, level select, pause and settings screens with keyboard and mouse
  navigation; 24 live settings rows.
- Intro and victory camera cutscenes.
- Mouse look with cursor capture, wheel zoom, adjustable camera distance, FOV,
  sensitivity, invert-X/invert-Y and shake.
- Compass HUD, nearest-shard distance, level name, FPS and debug statistics.
- Runtime loading of Wavefront OBJ models and P3/P6 PPM textures from
  `--assets`; sample shard model and stone texture.
- `--no-vsync`, `--fps`, `--stats`, `--level`, `--menu`, `--settings` and
  `--assets` CLI options.
- Shard pickup assist: 1.9 m horizontal / 2.6 m vertical radius, layout nudging
  so shards cannot end up inside props, and regression tests across seeds.
- Procedural chiptune music and SFX, a 32-voice mixer, PCM WAV loading and an
  optional ALSA backend; per-level and menu tracks.
- Music/SFX volume and mute settings; music volume changes without restarting
  the track, and unmuting resumes the current screen track.
- `C` climbing on pillars/rocks with top support and mantling; `F` dash with
  cooldown; idle/walk/jump/climb/dash robot poses.
- Billboard particle and shard-halo sprites, rim lighting and cloud bands.
- Per-channel tints, dither/colour-level controls and retro presets `ps1`,
  `n64`, `dreamcast`, `crt`, `vhs`, `gameboy`.
- `--debug` flag, expanded F1 overlay with player/camera/dash/climb state.

### Changed

- The default `ShardRunGame` no longer quits on Escape; Escape pauses or
  releases the mouse, and the menu provides Quit.
- HUD and menu layout scale with virtual resolution instead of assuming 640x360;
  the 240p retro presets use a compact settings grid and a reduced HUD.
- Renderer statistics now include CPU cull time and draw calls.
- The coverage gate is 100% lines / 100% functions / 70% branches; unreachable
  lines are explicitly excluded inline. The suite now has 82 tests.

### Fixed

- The last shards in a run could not be collected when they spawned close to
  props; pickup radius, vertical tolerance and layout validation were fixed.
- Compact 240p menus no longer overflow their panel or drop glyph columns, and
  the compass is hidden on very low HUD resolutions to keep the view clear.
- The GameBoy preset preserves readable UI text by using 16 colour levels
  instead of four while keeping the green tint and low resolution.

## [0.1.0] - 2026-06-01

### Added

- Vulkan 1.1 renderer with scene, sky, alpha, UI and post passes, two frames in
  flight, swapchain and offscreen output.
- Portable C++20 core: maths, geometry, deterministic random, time, logging,
  errors, colour, procedural meshes, texture and font atlases.
- Scene model with camera, camera rig, fog, directional and point lights,
  materials, validation, frustum culling and draw-list sorting.
- PS2 render style: 640x360 virtual target, vertex snapping, affine-style UV
  interpolation, 32-level colour with 4x4 Bayer dither, scanlines, vignette,
  barrel distortion, chromatic aberration, bloom and film grain.
- `Shard Run` example game: deterministic island, eight shards, timer, player
  controller, particles, robot pose, HUD, win/lose states and best time.
- `IRenderer` interface with `VulkanRenderer` and `NullRenderer`.
- Windowed application loop, input mapping, resize handling and headless mode
  with `--frames` and PPM screenshot capture.
- 61 tests covering the portable core and the example logic.
- Coverage gate (`tools/coverage_gate.py`) enforcing 100% lines and functions
  on compiled portable sources.
- CMake presets, install/export rules and a `domkrat3d` package config.
- Documentation: plan, architecture, PS2 style guide, coverage policy, seven
  ADRs, Doxygen main page and a static GitHub Pages landing page.
- CI workflows for portable, coverage, sanitizer, runtime and Pages jobs.

### Changed

- Replaced the previous OpenGL/GLEW/GLM prototype with a Vulkan-only engine.
- Simplified the project layout: `include/`, `src/`, `examples/`, `tests/`,
  `shaders/`, `docs/`, `tools/`, `site/`.
- Standard library primitives now use white vertex colours; instances provide
  palette tints, removing double tinting.
- The island top now has planar UVs and tiles the grass texture.
- The camera rig exposes sprint FOV and trauma shake without external state.

### Fixed

- Front-face culling: mesh triangles are counter-clockwise and the rasteriser
  now matches, so single-sided surfaces such as the island top render.
- Barrel distortion no longer samples outside the scene texture and produces a
  black border.
- Dark stone and props caused by multiplying baked vertex colours by a second
  palette tint.

### Removed

- OpenGL, GLEW, GLM, GLU and the old example program.
- The old Doxygen layout, lint/spell CMake modules and repository-specific
  scripts that targeted the prototype.
- Stale build instructions and the outdated CI workflow.

[0.2.0]: https://github.com/alexeev-prog/domkrat3d/releases/tag/v0.2.0
[0.1.0]: https://github.com/alexeev-prog/domkrat3d/releases/tag/v0.1.0
