# ADR 0007: Headless rendering and PPM capture

- Status: accepted
- Date: 2026-06-01

## Context

The renderer must be testable on CI and on machines without a display server.
A screenshot is also needed for documentation and for comparing visual changes.
Adding an image encoder (PNG/JPEG) would bring a third-party dependency and a
larger build surface.

## Decision

Support a headless mode that:

- creates a hidden GLFW window (or uses an existing display when available);
- renders into an offscreen colour image instead of a swapchain;
- reads the image back through a host-visible buffer;
- writes a binary PPM (`P6`) file.

The application exposes `--headless`, `--frames N`, `--width`, `--height` and
`--screenshot PATH`. The PPM can be converted to PNG by any image tool; CI uses
`pnmtopng` or ImageMagick only when it needs an artifact.

## Consequences

- The backend path (device, pipelines, descriptors, fences, readback) is tested
  without a window manager.
- The output is deterministic for a fixed frame count and seed on a given
  driver; different GPUs may produce slightly different pixels.
- PPM files are large; screenshots are an artifact, not repository content.
- No new dependency for encoding.

## Alternatives considered

- Render to a window and use `glReadPixels`-style capture: requires a display
  server and a visible window.
- PNG via stb_image_write: small, but another vendored dependency and another
  licence to track.
