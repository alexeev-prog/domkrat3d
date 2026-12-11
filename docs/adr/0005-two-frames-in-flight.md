# ADR 0005: Two frames in flight

- Status: accepted
- Date: 2026-06-01

## Context

The renderer must keep the GPU busy without allowing the CPU to overwrite
resources still in use. More frames in flight increase latency and memory;
too few stall the CPU.

## Decision

Use two frames in flight. Each frame owns:

- a command buffer;
- a slice of the host-visible uniform buffer;
- an image-available semaphore and a render-finished semaphore;
- a fence.

The swapchain image index is tracked separately. Before recording a frame, the
renderer waits on that frame's fence and then resets it. The uniform buffer
stride is the aligned size of `UniformData` (512 bytes).

## Consequences

- One frame can be recorded while the previous one is executing.
- Input latency stays low, which matters for a third-person camera.
- Memory usage is small and predictable.
- The renderer is not triple-buffered; a future option can expose a frame count
  without changing the public API.

## Alternatives considered

- One frame in flight: simplest, but visible stalls on integrated GPUs.
- Three frames: smoother throughput, more latency and more per-frame resources
  for little benefit at 640x360.
