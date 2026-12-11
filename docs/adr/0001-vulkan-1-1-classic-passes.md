# ADR 0001: Vulkan 1.1 with classic render passes

- Status: accepted
- Date: 2026-06-01

## Context

The engine targets Linux desktops and must run on integrated GPUs and on
software rasterisers (lavapipe) in CI. Vulkan 1.3 features such as dynamic
rendering and synchronisation2 are convenient but not universally available,
and the project explicitly values a small, readable backend.

## Decision

Target Vulkan 1.1 and use `VkRenderPass`, `VkFramebuffer` and explicit
subpasses for the scene and post passes. Do not use dynamic rendering.

## Consequences

- The backend works on any Vulkan 1.1 driver, including llvmpipe/lavapipe.
- Render-pass setup is more verbose, but the synchronisation and attachment
  rules are explicit and easy to audit.
- Adding a new attachment requires editing the render-pass description; this is
  acceptable because the pass topology is stable.
- A future ADR can add a dynamic-rendering path behind the same `IRenderer`
  without changing the rest of the engine.

## Alternatives considered

- Vulkan 1.3 dynamic rendering: fewer objects, but raises the driver
  requirement and hides layout transitions.
- OpenGL: simpler, but the project goal is a Vulkan reference.
