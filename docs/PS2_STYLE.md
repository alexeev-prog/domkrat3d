# PS2 style guide

The look is not a post-processing filter applied to a modern renderer. It is a
set of constraints applied from geometry through final output. Every rule below
maps to code or to a value in `PostFxSettings::preset`.

## Reference constraints

| Constraint | Value | Where |
| --- | --- | --- |
| Virtual resolution | 640x360 (wide), 796x448 (classic), 1280x720 (HD), 960x540 (clean), native FHD/2K/4K (modern) | `compute_virtual_size`, presets |
| Internal colour | 32 levels per channel, 4x4 Bayer dither | `post.frag`, `color_levels` |
| Textures | 64x64 tiles in a 128x192 atlas, nearest filtering, no mips | `texture.cpp`, sampler |
| Geometry | Quads, low-segment cylinders, icosahedra; no smooth normals on props | `mesh_factory.cpp` |
| Fog | Linear, 18 to 64 world units, warm dusk colour | `scene.fog` |
| Sun | Warm directional, intensity 1.15, ambient sky/ground fill | `Scene`, `scene.vert` |
| Palette | 14 fixed colours, no gradients generated at runtime | `palette.hpp` |
| Camera | 58 degree base FOV, 68 while sprinting, smoothed follow, trauma shake | `CameraRig` |

The render target is upscaled with nearest sampling. At 1280x720 the image is a
2x integer scale of a 640x360 frame, so every pixel is a visible block. This is
intentional; do not add bilinear upscaling to the final pass.

## Geometry rules

- Build silhouettes with 6 to 24 sided primitives. A pillar is a six-sided
  tapered cylinder, not a 32-sided one.
- Use flat colours and per-face variation instead of detailed textures. A rock
  is an icosahedron with per-face brightness jitter.
- Keep the triangle budget under 20k per frame for the example scene. `Frame`
  carries `FrameStats`; log it in your own build when adding props.
- Avoid thin geometry. At 640x360, one pixel covers several centimetres at
  gameplay distances; sub-pixel details disappear.
- Bake transforms into meshes only when they are static; animate with instance
  transforms.
- Front faces are counter-clockwise. The mesh factories enforce this through
  `add_triangle_with_normal` and `add_triangle_outward`; do not hand-build
  triangles with the opposite winding.

## Textures and colour

The atlas contains six tiles:

| Tile | Use | Character |
| --- | --- | --- |
| Checker | debug and UI | 8x8 light/dark checks |
| Grass | island, trees | fine noise with sparse highlights |
| Stone | pillars, arches, rocks | brick courses with dark mortar |
| Sand | reserved | warm, low contrast |
| Shadow | blob shadows | radial alpha, white RGB |
| Solid | UI and emissive | pure white |

Tiles are grayscale; colour comes from vertex colours and material tints. Do
not bake colour into a texture and tint it again. The standard library uses
white vertex colours for generic primitives and baked colours only where one
mesh needs several colours (island, tree).

Palette:

| Name | Hex | Use |
| --- | --- | --- |
| Sky zenith | `#2A1B4A` | upper sky |
| Sky horizon | `#F09A6B` | horizon glow |
| Fog | `#D98C6B` | fog and clear colour |
| Grass | `#66915F` | island top |
| Grass dark | `#47694B` | tree leaves |
| Stone | `#9AA1AD` | pillars, arches |
| Stone dark | `#666C79` | island skirt, distant props |
| Player | `#E8D9C5` | robot body |
| Player accent | `#3B2F4A` | limbs and visor |
| Shard | `#6FF2E0` | collectibles |
| Shard core | `#FFFFFF` | inner glow |
| Danger | `#FF6B6B` | low timer |
| Ink | `#14101C` | UI shadow and pips |
| Paper | `#F6E9D2` | UI text |

## Camera and movement

- Third-person follow camera with a shoulder offset. The player stays slightly
  below the screen centre.
- Yaw and pitch are smoothed. Pitch is clamped to roughly -9 to +49 degrees.
- Sprint raises FOV from 58 to 68 degrees over 6 units per second.
- Trauma shake uses a decaying scalar; world-space offsets are applied to the
  camera position and look target, plus a small roll. Do not shake the HUD.
- Vertex snapping is applied in clip space with a 0.55 strength by default. It
  should be visible on slow camera moves, not on the HUD.
- The camera does not collide with geometry in 0.2.0. Keep props out of the
  camera path in level layout.

## Post-processing order

`post.frag` applies, in order:

1. barrel distortion around the screen centre;
2. chromatic aberration (red and blue offset, green centred);
3. a cheap bloom bleed from bright neighbours;
4. scanlines;
5. vignette;
6. film grain;
7. exposure;
8. flash and fade;
9. colour quantisation with optional 4x4 Bayer dither.

Keep this order. Quantisation must be last or banding disappears under later
blends.

## Presets

| Parameter | ps2-classic | ps2-wide (default) | clean-lowpoly |
| --- | --- | --- | --- |
| Virtual height | 448 | 360 | 540 |
| Vertex snap | 0.65 | 0.55 | 0.0 |
| Affine UV | 0.32 | 0.24 | 0.0 |
| Scanlines | 0.10 | 0.08 | 0.0 |
| Vignette | 0.34 | 0.30 | 0.16 |
| Grain | 0.06 | 0.05 | 0.02 |
| Chromatic aberration | 0.7 | 0.6 | 0.0 |
| Barrel | 0.045 | 0.035 | 0.0 |
| Bloom | 0.14 | 0.12 | 0.05 |
| Exposure | 1.10 | 1.14 | 1.04 |
| Dither | on | on | off |

Retro presets `ps1`, `n64`, `dreamcast`, `crt`, `vhs` and `gameboy` vary the
virtual resolution, colour levels, tint and CRT artefacts. `modern-fhd`,
`modern-qhd` and `modern-uhd` keep the low-poly geometry but
render at native resolution with linear texture sampling, FXAA, sharpening and
colour grading. `cinematic` adds letterboxing, grain and ACES tone mapping.
These presets are the intended way to run the game on a modern display; the
PS2 presets remain the reference look for the engine.

`clean-lowpoly` is the readability preset for screenshots and debugging. It
keeps the low-poly geometry but removes the CRT-era artefacts.

Native 640x360 frame from the default preset:

![Shard Run at the native 640x360 virtual resolution](shard-run-ps2-640x360.png)

The same scene with the clean preset:

![Shard Run with the clean low-poly preset](shard-run-clean-1280x720.png)

## What to avoid

- Smooth shading on rocks and terrain; it reads as modern low-poly, not PS2.
- High-resolution textures, normal maps, PBR, screen-space reflections.
- Thin alpha-tested foliage; use opaque cones and billboarded sprites instead.
- Fine UI type. The bitmap font is 5x7 at 1x to 5x scale; use whole scales.
- More than one directional light and eight point lights.
- Any post effect that requires a second scene render (SSAO, motion blur, DOF).
- Anti-aliasing. The jaggies are part of the look.

## Adding content

1. Add a procedural mesh in `mesh_factory.cpp`, with flat normals and UVs in
   `[0, 1]`.
2. Register it in the game's `MeshLibrary`.
3. Pick a palette colour and a texture tile. Do not invent a new tint unless it
   is added to `palette.hpp`.
4. Place it through `WorldLayout` so the layout stays deterministic and
   validated.
5. Check the triangle budget and take a 640x360 screenshot before and after.

## Quality checklist

- The horizon sits in the upper third; the player is readable against grass.
- The nearest and farthest props are separated by fog, not by detail.
- No texture shimmer on slow pans beyond the intended vertex snap.
- Shadows are soft blobs, never hard shadow maps.
- UI is legible at 640x360 and at 4x scale.
- The palette has one warm accent (shards) and one cool accent (UI lines).
