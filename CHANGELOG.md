# Changelog

All notable changes to this project are documented in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project follows [Semantic Versioning](https://semver.org/).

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

[0.1.0]: https://github.com/alexeev-prog/domkrat3d/releases/tag/v0.1.0
