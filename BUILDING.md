# Building

## Supported configuration

- Linux (Fedora, Ubuntu/Debian, Arch) is the reference platform.
- C++20 compiler: GCC 12+ or Clang 15+.
- CMake 3.21+ (presets use CMake 3.25 features; CMake 4.x is tested).
- Ninja 1.11+.
- Vulkan 1.1 loader and headers.
- GLFW 3.3+.
- Python 3.8+.
- `glslc` or `glslangValidator` (shader compilation).
- Optional: ALSA development headers for sound, Doxygen, Graphviz, `gcovr`.

Windows and macOS are not supported build targets for 0.2.0. The portable core
should compile there, but the window and Vulkan setup are Linux-tested.

## Install dependencies

### Fedora

```bash
sudo dnf install gcc-c++ cmake ninja-build vulkan-loader-devel \
  vulkan-headers glfw-devel glslang python3 doxygen graphviz gcovr
```

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build libvulkan-dev \
  libglfw3-dev glslang-tools python3 doxygen graphviz gcovr
```

### Arch

```bash
sudo pacman -S base-devel cmake ninja vulkan-headers vulkan-icd-loader \
  glfw glslang python doxygen graphviz gcovr
```

### Nix

The repository does not rely on Nix, but a dev shell works if the headers and
libraries are exposed to CMake:

```bash
nix-shell -p cmake ninja gcc python3 vulkan-headers vulkan-loader glfw glslang
```

When a Nix store path is used only for headers, link against the system loader
and GLFW. Mixing Nix libraries with the host glibc can produce:

```
librt.so.1: undefined reference to __pointer_chk_guard@GLIBC_PRIVATE
```

Use `/usr/lib64/libvulkan.so.1` and `/usr/lib64/libglfw.so.3` (or your distro's
paths) as `-DVulkan_LIBRARY` and `-DDOMKRAT3D_GLFW_LIBRARY`.

## Configure and build

The simplest path uses presets:

```bash
cmake --preset dev            # portable core + demo logic + tests
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

For the playable runtime:

```bash
cmake --preset runtime        # Vulkan renderer, window, game
cmake --build --preset runtime
./build/runtime/examples/shard_run/shard_run
```

For an optimised build:

```bash
cmake --preset release
cmake --build --preset release
```

### Manual configuration

If presets do not fit your environment:

```bash
cmake -S . -B build/manual -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDOMKRAT3D_BUILD_RUNTIME=ON \
  -DDOMKRAT3D_BUILD_TESTS=ON \
  -DDOMKRAT3D_BUILD_DEMO=ON \
  -DDOMKRAT3D_WARNINGS_AS_ERRORS=ON
cmake --build build/manual -j
ctest --test-dir build/manual --output-on-failure
```

## Options

| Option | Default | Meaning |
| --- | --- | --- |
| `DOMKRAT3D_BUILD_RUNTIME` | `ON` | Build the Vulkan renderer, window and executable |
| `DOMKRAT3D_BUILD_TESTS` | `ON` | Build the test executable and register CTest |
| `DOMKRAT3D_BUILD_DEMO` | `ON` | Build the Shard Run example logic |
| `DOMKRAT3D_BUILD_DOCS` | `OFF` | Configure the Doxygen target |
| `DOMKRAT3D_WARNINGS_AS_ERRORS` | `OFF` | Add `-Werror` / `/WX` |
| `DOMKRAT3D_ENABLE_COVERAGE` | `OFF` | Add gcov instrumentation (GCC/Clang) |
| `DOMKRAT3D_SANITIZE` | `OFF` | Add ASan and UBSan |
| `DOMKRAT3D_USE_PREBUILT_SHADERS` | `OFF` | Copy committed SPIR-V instead of compiling GLSL |

Manual dependency overrides:

| Variable | Purpose |
| --- | --- |
| `Vulkan_INCLUDE_DIR` | Path containing `vulkan/vulkan.h` |
| `Vulkan_LIBRARY` | Path to the Vulkan loader |
| `DOMKRAT3D_GLFW_INCLUDE_DIR` | Path containing `GLFW/glfw3.h` |
| `DOMKRAT3D_GLFW_LIBRARY` | Path to the GLFW shared library |

If `find_package(Vulkan)` fails, the build falls back to `Vulkan_INCLUDE_DIR`
and `Vulkan_LIBRARY`. If GLFW is not found, CMake tries `glfw3` config files,
then `pkg-config`, then a `FetchContent` checkout of GLFW 3.4 (requires
network access).

## Shaders

GLSL sources live in `shaders/`. At build time `cmake/Shaders.cmake` runs
`glslc` (preferred) or `glslangValidator`, then `tools/embed_spirv.py` embeds
the SPIR-V into `generated/shaders_generated.hpp`.

If neither compiler is present, the build warns and copies prebuilt SPIR-V from
`shaders/prebuilt/`. If that directory is missing, configuration fails with:

```
Missing prebuilt shader .../shaders/prebuilt/scene.vert.spv
```

Install `glslang-tools`/`glslc`, or generate the prebuilt files (see below).

### Regenerating prebuilt SPIR-V

```bash
for shader in scene.vert scene.frag sky.vert sky.frag ui.vert ui.frag post.vert post.frag; do
  glslangValidator -V --target-env vulkan1.1 \
    -o "shaders/prebuilt/${shader}.spv" "shaders/${shader}"
done
```

Commit the resulting `*.spv` files only when the shader sources change.

## Tests

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

Directly:

```bash
./build/dev/tests/domkrat3d_tests
```

## Coverage

```bash
cmake --preset coverage
cmake --build --preset coverage
python3 tools/coverage_gate.py --build-dir build/cov
```

The preset configures a runtime-free Debug build with `--coverage`. The gate
requires 99.5% line and 100% function coverage on portable sources. See
[docs/COVERAGE.md](docs/COVERAGE.md).

## Sanitizers

```bash
cmake --preset sanitize
cmake --build --preset sanitize
ctest --preset sanitize --output-on-failure
```

The sanitizer preset is a runtime-free Debug build with ASan and UBSan. It is
slower and is intended for CI and local debugging. If GCC cannot find its ASan
runtime, configure with Clang:

```bash
CXX=clang++ cmake --preset sanitize
```

## Documentation

```bash
cmake --preset docs
cmake --build --preset docs --target docs
```

The HTML output is written to `build/docs/html/index.html`. Doxygen and
Graphviz are optional; the target is skipped if Doxygen is not found.

## Install

```bash
cmake --install build/release --prefix /usr/local
```

This installs `libdomkrat3d_core.a`, `libdomkrat3d_engine.a` (when built), the
public headers and a CMake package config. Consume it with:

```cmake
find_package(domkrat3d 0.1 CONFIG REQUIRED)
target_link_libraries(my_game PRIVATE domkrat3d::core)
```

## Headless rendering

```bash
./build/runtime/examples/shard_run/shard_run \
  --headless --frames 120 --width 1280 --height 720 \
  --screenshot /tmp/shard_run.ppm
```

Headless mode does not create a window and does not need X11 or Wayland. It
still requires a Vulkan 1.1 device; on a machine with no GPU, install a software
driver such as Mesa's lavapipe. For CI, install Mesa's software driver
(`mesa-vulkan-drivers`) and use lavapipe via `VK_ICD_FILENAMES`.

## Troubleshooting

### `Vulkan was not found`

Install `vulkan-loader-devel`/`libvulkan-dev` and `vulkan-headers`, or pass
`-DVulkan_INCLUDE_DIR` and `-DVulkan_LIBRARY`. To build without the runtime,
use `-DDOMKRAT3D_BUILD_RUNTIME=OFF`.

### GLFW is downloaded unexpectedly

CMake falls back to `FetchContent` when no system GLFW is found. Install
`glfw-devel`/`libglfw3-dev` or pass `DOMKRAT3D_GLFW_*` paths to avoid the
network dependency.

### `undefined reference to __pointer_chk_guard@GLIBC_PRIVATE`

You are linking a Nix-provided library against the host glibc. Use the host
loader and GLFW libraries instead of Nix store libraries.

### Validation errors at startup

Run with `--validation` to enable Vulkan validation layers. Install
`vulkan-validation-layers`/`vulkan-validationlayers` if the layer is missing.

### The window is blank under Wayland

The engine uses GLFW's default platform selection. If the compositor does not
provide a usable Vulkan surface, try an X11 session; the window layer does not
force a platform hint in 0.2.0.

### PPM is huge

PPM is uncompressed (about 3.7 MB at 1280x720). Convert it to PNG for
documentation or artifacts:

```bash
convert /tmp/shard_run.ppm /tmp/shard_run.png
```

## CI

The GitHub Actions workflow builds four configurations: portable
(`runtime=OFF`), coverage, sanitizers, and runtime with a headless smoke test.
The Pages workflow builds Doxygen and the static landing page. See
`.github/workflows/`.
