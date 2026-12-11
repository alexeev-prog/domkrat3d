# ADR 0004: Scene snapshot and draw list, no ECS

- Status: accepted
- Date: 2026-06-01

## Context

A general-purpose ECS brings query planning, archetype storage, system
scheduling and a large API surface. The example has one player, a handful of
props and shards, and a renderer that needs a flat list of draw items once per
frame.

## Decision

Use a plain `Scene` value:

- `std::vector<Instance>` with `MeshId`, `Transform` and `Material`;
- camera, fog, sun and up to eight point lights;
- a separate `DrawList` built by `build_draw_list` after validation and
  frustum culling.

The scene is rebuilt each frame by the game. Nothing in the renderer retains a
pointer into game state.

## Consequences

- The data model is small enough to read and test.
- Iteration order is deterministic, which helps reproducibility.
- Culling and sorting are explicit and easy to profile.
- No component queries or archetypes; adding a new behaviour means editing the
  game, not registering a system.
- If the project grows beyond a few thousand instances, a spatial index can be
  added inside `build_draw_list` without changing the public model.

## Alternatives considered

- EnTT: fast and mature, but an unnecessary dependency for this scope.
- Renderer-owned scene graph: couples update and render lifetimes.
