# Testing and coverage

## What is measured

Coverage is enforced on the **compiled portable sources**:

- `src/core`, `src/assets`, `src/scene`, `src/game`, `src/render` (except the
  Vulkan backend);
- `examples/shard_run` logic, HUD and robot code.

These are the parts of the engine that are deterministic and can run without a
GPU, a window or a display server.

The following are intentionally outside the line-coverage gate:

- `include/` header-only inline code (templates, virtual destructors, small
  value-type helpers). It is exercised indirectly, but gcov attributes
  template instantiations and `= default` lines in ways that make a 100% gate
  meaningless.
- `src/engine/vulkan`, `src/platform`, `src/engine/application.cpp`. These are
  covered by the headless smoke test and by validation layers, not by gcov.
- `tests/`, generated SPIR-V headers and third-party code.

Closing braces are excluded with `--exclude-lines-by-pattern '^\s*}\s*$'`.
This removes the well-known gcov artefact where a function's closing brace is
reported as a separate uncovered line.

The branch percentage is reported and gated at a lower threshold. Branch
coverage of error paths and short-circuit expressions is useful, but forcing
100% would reward artificial tests. Lines and functions are the hard gate.

## Current status

| Metric | Value |
| --- | --- |
| Test cases | 82 |
| Line coverage | 100.0% (4043/4043) |
| Function coverage | 100.0% (350/350) |
| Branch coverage | 73.1% (2776/3795) |
| Gate | lines 100%, functions 100%, branches 70% |

A handful of source lines are marked `GCOVR_EXCL_LINE`: function-closing
braces reported as separate lines by the compiler, defensive branches that
cannot be reached with the fixed voice table (for example a null mixer voice),
and the unreachable `Playing` arm of the menu activation switch. They are
listed inline and excluded explicitly rather than hidden by a lower threshold.

Run the tests and the gate:

```bash
cmake -S . -B build/cov -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDOMKRAT3D_BUILD_RUNTIME=OFF \
  -DDOMKRAT3D_BUILD_TESTS=ON \
  -DDOMKRAT3D_BUILD_DEMO=ON \
  -DDOMKRAT3D_ENABLE_COVERAGE=ON
cmake --build build/cov -j
python3 tools/coverage_gate.py --build-dir build/cov \
  --xml build/cov/coverage.xml \
  --html build/cov/coverage-html
```

`tools/coverage_gate.py` removes stale `.gcda` files, runs the test executable,
calls `gcovr`, prints the summary and fails if a threshold is missed. It looks
for `gcovr` on `PATH` and falls back to `~/.local/bin/gcovr`.

Without coverage instrumentation, a normal test run is:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

## Test layers

### Unit tests

`tests/source/test_math.cpp`, `test_geometry.cpp`, `test_core.cpp` cover maths,
geometry, deterministic random, time, logging, errors and colour conversion.

### Asset tests

`test_assets.cpp` checks mesh validity, bounds, winding-independent normal
generation, UV ranges, atlas tiles, font glyphs and the standard library.

### Scene and game tests

`test_scene.cpp` covers cameras, the follow rig, materials, scene validation,
frustum culling, draw-list sorting and post-preset validation.

`test_game.cpp` covers input mapping, the player controller, particles, CLI
parsing and error handling.

`test_demo.cpp` covers the Shard Run world layout, determinism, shard
collection, win/lose transitions, HUD strings, robot poses and polymorphic
ownership of the game.

### Integration smoke test

The runtime is checked by rendering a fixed number of headless frames:

```bash
./build/runtime/examples/shard_run/shard_run \
  --headless --frames 120 --width 1280 --height 720 \
  --screenshot /tmp/shard_run.ppm
```

This exercises device creation, swapchain-independent output, all pipelines,
descriptor updates, submission fences and readback. It is part of the CI
runtime job and is the reason the Vulkan backend does not need a coverage
percentage.

## Adding tests

1. Put the test in the matching `tests/source/test_*.cpp` file.
2. Use `DK_TEST_CASE(name)` and the `DK_REQUIRE*` macros.
3. Prefer table-driven checks for value types and explicit edge cases
   (`NaN`, zero vectors, empty libraries, invalid handles).
4. Do not test private implementation details; test observable behaviour.
5. Run the coverage gate. New branches are fine, new uncovered lines are not.

If a line is genuinely unreachable (for example a defensive check that cannot
be triggered through the public API), remove it or justify an exclusion in this
document. Do not add a test that only calls a line to satisfy the number.

## CI

The `coverage` job installs `gcovr`, configures the coverage preset, builds,
runs the gate and uploads `coverage.xml` as an artifact. The job fails on any
line or function regression. The `sanitize` job runs the same tests with
AddressSanitizer and UndefinedBehaviorSanitizer.

## Why not 100% branch coverage?

Branches include compiler-generated paths, `std::optional` internals, error
messages and short-circuit guards. Chasing 100% would either require testing
implementation details or excluding so many branches that the number stops
being informative. The gate keeps branches honest at 70% while requiring every
line and function to be executed at least once.
