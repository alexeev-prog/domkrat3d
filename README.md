# Domkrat3D

A small C++20/Vulkan engine with a PlayStation 2-era low-poly soul.

[![CI](https://github.com/alexeev-prog/domkrat3d/actions/workflows/ci.yml/badge.svg)](https://github.com/alexeev-prog/domkrat3d/actions/workflows/ci.yml)
[![Pages](https://github.com/alexeev-prog/domkrat3d/actions/workflows/pages.yml/badge.svg)](https://alexeev-prog.github.io/domkrat3d/)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](LICENSE)

Domkrat3D renders a deliberately constrained world: 640x360 virtual frames,
64x64 textures, flat-shaded geometry, vertex snapping, affine texture warping,
Bayer dithering, fog and a warm dusk palette. It is small enough to read and
complete enough to run a playable third-person game.

![Shard Run running on the PS2-wide preset](docs/shard-run-1280x720.png)

## Features

- Vulkan 1.1 renderer with a scene pass, sky, alpha pass, UI pass and a
  full-screen post pass.
- Portable core: maths, geometry, procedural meshes, texture atlas, camera rig,
  scene culling, input, player controller, particles and UI.
- Deterministic example game, **Shard Run**: collect eight shards on a floating
  island before the timer expires.
- PS2 presets: `ps2-classic`, `ps2-wide` (default), `clean-lowpoly`.
- Windowed and headless modes. Headless mode renders a fixed number of frames
  and writes a PPM screenshot, which makes the renderer testable in CI.
- 61 tests, 100% line and function coverage of the portable code, sanitizer
  build, `-Werror` in CI.
- Documentation in `docs/`, Doxygen API reference, GitHub Pages deployment.

## Requirements

- Linux (primary target) with a Vulkan 1.1 driver.
- A C++20 compiler (GCC 12+, Clang 15+).
- CMake 3.21+, Ninja.
- Vulkan loader and headers, GLFW 3.3+.
- Python 3 and either `glslc` or `glslangValidator` for shaders.
- Optional: Doxygen for the API reference, `gcovr` for the coverage gate.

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
| `Q`, `E` | Rotate camera |
| Left mouse drag | Look around |
| `Enter` | Start |
| `R` | Restart |
| `Esc` | Quit |

Collect all eight cyan shards before the timer reaches zero. The HUD shows the
shard count, the remaining time, shard pips and the best time for the session.

## Presets and headless rendering

```bash
# PS2-wide, 1280x720 window
./shard_run

# Classic 448-line look
./shard_run --preset ps2-classic

# Clean low-poly, no CRT effects
./shard_run --preset clean-lowpoly

# Render 120 frames offscreen and save a screenshot
./shard_run --headless --frames 120 --width 1280 --height 720 \
  --screenshot /tmp/shard_run.ppm
```

`--seed N` changes the world layout deterministically. `--validation` enables
Vulkan validation layers. Run `--help` for the full list.

PPM is used because it needs no image library. Convert it with ImageMagick or
`pnmtopng` if you need PNG:

```bash
convert /tmp/shard_run.ppm /tmp/shard_run.png
```

## Project layout

```
include/domkrat3d/   public headers
src/core/            maths, geometry, random, time, log, error
src/assets/          meshes, atlas, palette
src/scene/           camera, camera rig, scene, culling
src/render/          frame, renderer interface, UI, post settings, PPM
src/game/            input, player, particles, CLI
src/engine/          application loop and Vulkan backend
src/platform/        GLFW window
examples/shard_run/  deterministic example game
shaders/             GLSL 450 scene, sky, UI and post shaders
tests/               unit and demo tests
tools/               shader embedding and coverage gate
docs/                design documents, ADRs and Doxygen input
site/                static landing page for GitHub Pages
```

## Architecture in one paragraph

The portable core has no Vulkan dependency. A game implements `dk::Game` and
fills a `dk::Frame` with a `Scene`, a `UiBatch` and `PostFxSettings`.
`Application` owns the loop and hands the frame to an `IRenderer`. The Vulkan
backend validates the scene, culls instances into a `DrawList`, records the
scene and post passes with two frames in flight, and either presents to the
swapchain or reads back an offscreen image. Meshes and textures are generated
at startup; shaders are compiled to SPIR-V at build time. See
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full picture.

## Testing and coverage

```bash
cmake --preset coverage
cmake --build --preset coverage
python3 tools/coverage_gate.py --build-dir build/cov
```

The gate requires 100% line and function coverage of the compiled portable
sources (`src/` and `examples/shard_run`). The Vulkan backend is exercised by
the headless smoke test instead. The rationale and exclusion policy are in
[docs/COVERAGE.md](docs/COVERAGE.md).

Sanitizers:

```bash
cmake --preset sanitize
cmake --build --preset sanitize
ctest --preset sanitize --output-on-failure
```

## Documentation

- [Plan](docs/PLAN.md)
- [Architecture](docs/ARCHITECTURE.md)
- [PS2 style guide](docs/PS2_STYLE.md)
- [Testing and coverage](docs/COVERAGE.md)
- [Architecture decision records](docs/adr/README.md)
- [Building](BUILDING.md)
- [Contributing](CONTRIBUTING.md)

The API reference is generated by Doxygen and published at
<https://alexeev-prog.github.io/domkrat3d/docs/>.

## Status

Version 0.1.0 is an engine slice, not a production framework. The public API
may change between minor versions. Linux is the supported platform; the core
is portable, but Windows and macOS builds are not part of the 0.1.0 contract.

## Licence

GNU General Public License v3.0. See [LICENSE](LICENSE).
