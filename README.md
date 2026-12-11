# Domkrat3D

A small C++20/Vulkan engine with a PlayStation 2-era low-poly soul.

[![CI](https://github.com/alexeev-prog/domkrat3d/actions/workflows/ci.yml/badge.svg)](https://github.com/alexeev-prog/domkrat3d/actions/workflows/ci.yml)
[![Pages](https://github.com/alexeev-prog/domkrat3d/actions/workflows/pages.yml/badge.svg)](https://alexeev-prog.github.io/domkrat3d/)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](LICENSE)

Domkrat3D renders a deliberately constrained world with a modern render path:
native FHD/2K/4K targets, 64x64 textures, flat-shaded geometry, optional vertex
snapping, affine texture warping, Bayer dithering, fog and three hand-tuned
level palettes. It is small enough to read and complete enough to run a playable
third-person game with menus, cutscenes and settings.

![Shard Run running on the modern FHD preset](docs/shard-run-modern-1280x720.png)

## Features

- Vulkan 1.1 renderer with scene, sky, alpha, UI and post passes, two frames in
  flight, swapchain and offscreen output.
- Native FHD/2K/4K rendering with a render-scale control; no mandatory 640x360
  target any more.
- Portable core: maths, geometry, procedural meshes, texture atlas, camera rig,
  scene culling, input, player controller, particles and UI.
- Mouse look with capture, wheel zoom, sprint FOV, trauma shake and fully
  adjustable camera settings (distance, FOV, sensitivity, invert X/Y, shake).
- Procedural chiptune music and SFX with an optional ALSA backend, plus WAV
  overrides from the asset directory; music/SFX volume and mute are in the
  settings screen.
- Three deterministic levels with distinct palettes, layouts, fog and sky:
  **Dusk Isle**, **Frost Reef** and **Ember Caldera**.
- Title screen, level select, pause menu and a 24-row settings screen for style
  presets, render scale, FXAA, sharpening, bloom, vignette, grain, scanlines,
  dither, colour levels, chromatic aberration, letterbox, tone mapping, texture
  filtering, camera, mouse, audio and debug controls.
- Climbable pillars/rocks with top support, a dash with cooldown, and
  idle/walk/jump/climb/dash robot poses.
- Intro and victory camera cutscenes, skippable with a click or Enter.
- Billboard particle and shard-halo sprites, rim lighting and cloud bands in
  the sky shader.
- HUD with score, timer, shard pips, level name, compass and nearest-shard
  guidance; `F1` shows frame statistics.
- Runtime asset loading: Wavefront OBJ models and PPM textures from
  `--assets DIR` (default `assets/`), with procedural fallbacks.
- Fourteen style presets: `ps2-classic`, `ps2-wide` (default), `ps2-hd`,
  `clean-lowpoly`, `modern-fhd`, `modern-qhd`, `modern-uhd`, `cinematic`,
  `ps1`, `n64`, `dreamcast`, `crt`, `vhs`, `gameboy`.
- Modern post path: FXAA, sharpening, colour grading, ACES tone mapping,
  letterbox, linear texture filtering for modern presets.
- Performance controls: vsync toggle, frame-rate cap, render scale, frustum
  culling, mesh-major sorting, reserved frame buffers and live frame statistics.
- Windowed and headless modes. Headless mode renders a fixed number of frames
  and writes a PPM screenshot, which makes the renderer testable in CI.
- Debug mode (`--debug`, `F1`) with FPS, draw calls, triangles, culling time,
  resolution, player/camera coordinates, dash cooldown and climb state;
  `--validation` enables Vulkan validation layers when available.
- 82 tests, 100% line and 100% function coverage of the portable code,
  sanitizer build, `-Werror` in CI.
- Documentation in `docs/`, Doxygen API reference, GitHub Pages deployment.

## Requirements

- Linux (primary target) with a Vulkan 1.1 driver.
- A C++20 compiler (GCC 12+, Clang 15+).
- CMake 3.21+, Ninja.
- Vulkan loader and headers, GLFW 3.3+.
- Python 3 and either `glslc` or `glslangValidator` for shaders.
- Optional: ALSA development headers for sound (`libasound2-dev`), Doxygen for
  the API reference, `gcovr` for the coverage gate.

See [BUILDING.md](BUILDING.md) for distribution packages, manual overrides and
Nix notes.

## Quick start

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

The `dev` preset builds the portable core, the example logic and the tests but
not the Vulkan runtime. To build and run the game:

```bash
cmake --preset runtime
cmake --build --preset runtime
./build/runtime/examples/shard_run/shard_run
```

If Vulkan or GLFW is in a non-standard prefix, point CMake at it:

```bash
cmake -S . -B build/runtime -G Ninja \
  -DVulkan_INCLUDE_DIR=/path/to/vulkan/include \
  -DVulkan_LIBRARY=/path/to/libvulkan.so \
  -DDOMKRAT3D_GLFW_INCLUDE_DIR=/path/to/glfw/include \
  -DDOMKRAT3D_GLFW_LIBRARY=/path/to/libglfw.so
```

## Controls

| Input | Action |
| --- | --- |
| `W`, `A`, `S`, `D` | Move |
| `Space` | Jump / confirm |
| `Left Shift` | Sprint |
| Mouse | Look around (after capture) |
| Mouse wheel | Zoom the camera |
| `Q`, `E` | Rotate camera without the mouse |
| `C` | Climb a pillar or rock |
| `F` | Dash |
| `Enter` | Confirm / start |
| `Esc` | Pause, release the mouse, or go back |
| `R` | Restart the current level |
| `F1` | Toggle frame statistics |
| `P` | Pause |

Click in the game to capture the mouse; `Esc` releases it and opens the pause
menu. The HUD shows the shard count, timer, shard pips, a compass and the
distance to the nearest remaining shard. Collect every shard before the timer
reaches zero. Level best times are kept for the session.

## Presets and headless rendering

```bash
# PS2-wide, 1280x720 window
./shard_run

# Native FHD, 2K or 4K
./shard_run --preset modern-fhd
./shard_run --preset modern-qhd
./shard_run --preset modern-uhd

# Classic and retro looks
./shard_run --preset ps2-classic
./shard_run --preset ps2-hd
./shard_run --preset ps1
./shard_run --preset n64
./shard_run --preset dreamcast
./shard_run --preset crt
./shard_run --preset vhs
./shard_run --preset gameboy

# Start a specific level and cap the frame rate
./shard_run --level 2 --fps 144

# Render 120 frames offscreen at FHD and save a screenshot
./shard_run --headless --frames 120 --width 1920 --height 1080 \
  --preset modern-fhd --screenshot /tmp/shard_run.ppm

# Capture the title or settings screen headlessly
./shard_run --headless --menu --settings --frames 30 \
  --screenshot /tmp/settings.ppm
```

`--seed N` changes the world layout deterministically, `--assets DIR` points at
OBJ/PPM/WAV assets, `--no-vsync` disables vsync, `--fps N` caps the frame rate,
`--stats` logs frame statistics, `--debug` starts with the debug overlay and
scheduled stats, `--level N` picks a level and `--validation` enables Vulkan
validation layers. Run `--help` for everything.

PPM is used because it needs no image library. Convert it with ImageMagick or
`pnmtopng` if you need PNG:

```bash
convert /tmp/shard_run.ppm /tmp/shard_run.png
```

## Project layout

```
include/domkrat3d/   public headers
assets/              sample OBJ model and PPM texture loaded at runtime
src/core/            maths, geometry, random, time, log, error
src/assets/          meshes, OBJ/PPM loaders, atlas, palette
src/audio/           mixer, procedural synth, WAV loader, null backend
src/scene/           camera, camera rig, cutscenes, scene, culling
src/render/          frame, renderer interface, UI, post settings, PPM
src/game/            input, player, particles, CLI
src/engine/          application loop, ALSA audio backend and Vulkan backend
src/platform/        GLFW window
examples/shard_run/  example game: levels, menus, HUD, settings, cutscenes
shaders/             GLSL 450 scene, sky, UI and post shaders
tests/               unit and demo tests
tools/               shader embedding and coverage gate
docs/                design documents, ADRs and Doxygen input
site/                static landing page for GitHub Pages
```

## Architecture in one paragraph

The portable core has no Vulkan dependency. A game implements `dk::Game` and
fills a `dk::Frame` with a `Scene`, a `UiBatch` and `PostFxSettings`.
`Application` owns the loop, handles mouse capture and frame pacing, and hands
the frame to an `IRenderer`. The Vulkan backend validates the scene, culls
instances into a `DrawList`, records the scene and post passes with two frames
in flight, and either presents to the swapchain or reads back an offscreen
image. Meshes are procedural or loaded from OBJ; the texture atlas can be
overridden from PPM files; shaders are compiled to SPIR-V at build time. See
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full picture.

## Testing and coverage

```bash
cmake --preset coverage
cmake --build --preset coverage
python3 tools/coverage_gate.py --build-dir build/cov
```

The gate requires 100% line and function coverage of the compiled portable
sources (`src/` and `examples/shard_run`); a few unreachable/defensive lines are
marked `GCOVR_EXCL_LINE` and explained in `docs/COVERAGE.md`. The Vulkan backend is exercised by
the headless smoke test instead. The rationale and exclusion policy are in
[docs/COVERAGE.md](docs/COVERAGE.md).

Sanitizers:

```bash
cmake --preset sanitize
cmake --build --preset sanitize
ctest --preset sanitize --output-on-failure
```

## Debugging

- `--debug` starts with the F1 overlay and periodic frame logs; `F1` toggles
  the overlay at runtime (FPS, draw calls, triangles, visible/culled instances,
  cull time, resolution, player/camera coordinates, dash cooldown, climb state).
- `--stats` logs the same counters every 120 frames without the overlay.
- `--validation` requests `VK_LAYER_KHRONOS_validation`; install the Vulkan
  validation layer package to use it. Missing layers produce a warning, not a
  crash.
- `--headless --frames N --screenshot FILE` reproduces a frame without a
  window, which is the fastest way to bisect a rendering regression.
- Build the `Debug` preset and run under `gdb`; the portable core is free of
  Vulkan/GLFW symbols, so unit failures are easy to isolate with
  `./build/dev/tests/domkrat3d_tests`.
- `cmake --preset sanitize` adds ASan/UBSan on toolchains that ship the
  sanitizer runtimes.

## Documentation

- [Plan](docs/PLAN.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Level and UI flow](docs/GAMEPLAY.md)
- [PS2 style guide](docs/PS2_STYLE.md)
- [Testing and coverage](docs/COVERAGE.md)
- [Architecture decision records](docs/adr/README.md)
- [Building](BUILDING.md)
- [Contributing](CONTRIBUTING.md)

The API reference is generated by Doxygen and published at
<https://alexeev-prog.github.io/domkrat3d/docs/>.

## Status

Version 0.2.0 is a feature-complete engine slice, not a production framework.
The public API may change between minor versions. Linux is the supported
platform; the core is portable, but Windows and macOS builds are not part of
the 0.2.0 contract.

## Licence

GNU General Public License v3.0. See [LICENSE](LICENSE).
