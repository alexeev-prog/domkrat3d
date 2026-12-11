# ADR 0003: Procedural assets and a tiny texture atlas

- Status: accepted
- Date: 2026-06-01

## Context

An asset pipeline (importers, compression, hot reload) is a large subsystem.
The example game needs a consistent PS2 look, deterministic content and a build
that works from a clean checkout without downloaded binaries.

## Decision

Generate all geometry and textures at startup:

- meshes from `mesh_factory.cpp` using flat normals and palette colours;
- a 128x192 RGBA atlas with six 64x64 tiles;
- a 384x8 font atlas for the 5x7 uppercase bitmap font.

No external asset files are loaded. The only binary inputs are GLSL shaders,
which are compiled to SPIR-V at build time.

## Consequences

- The repository stays small and every visual is reviewable in code.
- Worlds are deterministic from a seed.
- Artists cannot replace a mesh without recompiling; this is acceptable for a
  reference engine, not for a production pipeline.
- Texture resolution is fixed at 64x64, which reinforces the style.
- A future importer can implement the same `MeshData`/`TextureData` interfaces.

## Alternatives considered

- glTF loader: more realistic, but adds a dependency and a second source of
  truth for scale/orientation.
- Embedded PNG assets: still requires decoding and licensing work.
