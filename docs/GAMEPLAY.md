# Gameplay, levels and UI

## Loop

`ShardRunGame` owns three layers:

1. `ShardRunLogic` — deterministic run state: layout, shards, timer, player,
   particles and the title camera.
2. Presentation state — the current screen, selected level, menu index,
   camera settings, post-processing and cutscenes.
3. Frame assembly — `build_frame` writes the level scene, HUD and menu quads.

The game never reads wall-clock time. `Application` supplies a clamped delta;
the level timer and animation use that delta only.

## Levels

Three levels are defined in `levels.cpp`:

| Level | Palette | Arena | Time | Layout |
| --- | --- | --- | --- | --- |
| Dusk Isle | warm orange / green | 12.0 | 90 s | 8 shards, six pillars, ten rocks |
| Frost Reef | cold blue / pale stone | 10.6 | 100 s | tighter arena, more rocks, seven pillars |
| Ember Caldera | red / ash / amber | 9.8 | 80 s | dense props, eight pillars, two trees |

Each level supplies a `WorldStyle`, palette, fog range, sky zenith and sun
direction. `WorldLayout::generate` builds a deterministic layout, then nudges
shards out of props and keeps them inside the arena. `WorldLayout::valid`
checks the invariants used by tests.

The shard pickup radius is intentionally generous (1.9 m horizontally, 2.6 m
vertically) so a shard near a pillar or rock cannot become unreachable. The HUD
compass and the distance readout point at the nearest remaining shard.

## Screens

`Screen` is a small state machine:

- **Title** — start, level select, settings, quit.
- **LevelSelect** — three levels and back.
- **Settings** — style preset, render scale, FXAA, sharpening, bloom, vignette,
  grain, scanlines, dither, colour levels, chromatic aberration, letterbox,
  tone mapping, texture filtering, camera distance/FOV, mouse sensitivity,
  invert X/Y, camera shake, show FPS, music/SFX volume and mute.
- **Playing** — gameplay, HUD and compass.
- **Paused** — resume, settings, restart, quit to title.
- **Won / Lost** — next level, retry, level select, title (or retry, levels,
  title).

Keyboard: `Up`/`Down` select, `Left`/`Right` change a setting, `Enter`/`Space`
confirm, `Esc` back. The mouse can hover, click and (in settings) right-click to
step a value backwards; the wheel also steps values.

## Cutscenes

`dk::CameraCutscene` stores sorted `CameraKeyframe`s and samples them with a
smoothstep blend. The example uses it for:

- a three-second intro flyover around the selected island;
- a four-and-a-half-second victory orbit around the player.

The intro can be skipped with Enter, Space or a click. Gameplay input is not
processed until the intro finishes. Victory input is limited to the menu.

## Actions and animation

`C` attaches the player to a nearby climbable pillar or rock; `C` again
ascends, release or `Space` drops/jumps off, and reaching the top mantles onto
the obstacle. `Move`/`Space` on top work normally and walking off falls to the
island. `F` performs a short dash with a cooldown. The robot pose blends idle,
walk, sprint, jump, climb and dash poses. Streams emit `Jump`, `Land`,
`Collect`, `Win`, `Lose`, `Climb` and `Dash` events for audio.

## Audio

The portable audio core owns a 32-voice mixer, a deterministic chiptune
synthesiser and a PCM WAV loader. The runtime uses ALSA when available and a
null backend otherwise. The game generates a track per level plus a menu track;
files in `assets/audio/` replace the generated SFX/music. Music and SFX volumes
and mute are live settings.

## Camera

`CameraRig` exposes `set_distance`, `zoom`, `set_fov`, `set_sensitivity`,
`set_invert_y` and `set_shake_enabled`. The settings screen drives these
values; the mouse wheel changes distance during play. Raw mouse motion is
enabled by GLFW when the cursor is captured.

## Assets

`ShardRunGame` loads optional runtime assets from `--assets DIR`:

```
assets/
  models/
    shard.obj      # replaces the procedural shard mesh
  textures/
    checker.ppm
    grass.ppm
    stone.ppm
    sand.ppm
    shadow.ppm
    solid.ppm
```

PPM files may be P3 (ASCII) or P6 (binary) and are resampled into a 64x64 atlas
tile. OBJ files support positions, UVs, normals, negative indices and polygon
fan triangulation; missing normals are generated. If a file is absent the
procedural asset is kept. Modern presets sample the atlas with a linear
sampler; PS2 presets keep nearest filtering.

## HUD

The HUD draws the level name, shard count, timer, pips, compass, nearest-shard
distance, hint bar and optional FPS/debug statistics. Layout values scale with
`virtual_height / 480` (clamped to 1x–4x), so the same screen works at 360p,
720p, 1080p and 4K. At 240p the HUD switches to a compact hint and hides the
compass, while the settings screen uses two columns instead of three.
