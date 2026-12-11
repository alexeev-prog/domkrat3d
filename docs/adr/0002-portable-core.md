# ADR 0002: Portable core without GPU types

- Status: accepted
- Date: 2026-06-01

## Context

Most of the engine (maths, geometry, assets, scene, game logic, UI layout,
post settings) has nothing to do with Vulkan. Compiling it together with the
backend would make tests slow, CI brittle and the code harder to reuse.

## Decision

Split the build into `domkrat3d_core` and `domkrat3d_engine`. `core` must not
include `<vulkan/vulkan.h>`, GLFW or platform headers. The renderer consumes
core types through the `IRenderer` interface.

## Consequences

- The portable core builds and tests on machines without a Vulkan SDK.
- CI can run the full unit suite and coverage gate without a GPU.
- Crossing the boundary requires copying value types (`Frame`, `Scene`,
  `MeshLibrary`), which is cheap and keeps lifetimes clear.
- Backend-specific optimisations cannot leak into core APIs.

## Enforcement

- `cmake/Options.cmake` allows `DOMKRAT3D_BUILD_RUNTIME=OFF`.
- CI builds a runtime-off configuration first.
- Code review rule: any Vulkan include in `include/domkrat3d` outside
  `render/vulkan_renderer.hpp` is a defect.
