# Contributing

Thanks for taking the time to improve Domkrat3D. The project is small on
purpose; keep changes focused and readable.

## Before you start

- Read `docs/ARCHITECTURE.md` and `docs/PS2_STYLE.md`.
- Check open issues and pull requests to avoid duplicate work.
- For a large feature, open an issue first so the design can be discussed.

## Development workflow

```bash
git clone https://github.com/alexeev-prog/domkrat3d.git
cd domkrat3d
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

For renderer work, configure the runtime preset as well:

```bash
cmake --preset runtime
cmake --build --preset runtime
./build/runtime/examples/shard_run/shard_run --headless --frames 10 \
  --screenshot /tmp/check.ppm
```

## Code style

- C++20, no compiler extensions (`CMAKE_CXX_EXTENSIONS=OFF`).
- Four spaces, 120 column soft limit, braces on the same line.
- `snake_case` for functions and variables, `PascalCase` for types,
  `kPascalCase` for constants, `lower_snake_case` for namespaces.
- Prefer values and `std::span`/`std::string_view` over owning parameters.
- Mark functions `noexcept` when they cannot allocate or throw.
- No comments that restate the code. Comments explain why, not what.
- Do not add dependencies without an ADR and a discussion.
- Keep the public API in `include/domkrat3d` free of Vulkan, GLFW and platform
  headers, except `render/vulkan_renderer.hpp`.

`clang-format` and `clang-tidy` configuration is provided. Formatting is not
enforced by CI yet, but new code should match the existing style.

## Tests

- Every bug fix needs a regression test.
- Every new public function in the portable core needs a test.
- New branches should be exercised; the coverage gate requires 99.5% lines and
  100% functions on portable sources.
- Run the gate:

```bash
cmake --preset coverage
cmake --build --preset coverage
python3 tools/coverage_gate.py --build-dir build/cov
```

If a line is genuinely unreachable, explain why in the pull request rather than
adding a test that only touches it.

## Renderer changes

- Run with `--validation` and fix all validation errors and warnings.
- Capture a before/after screenshot with the same seed and preset.
- Keep the PS2 rules: no MSAA, no mipmaps, no smooth shading on rocks, no
  high-resolution textures.
- Measure the frame before adding draw calls. The example scene is intentionally
  small.

## Documentation

- Update `docs/` when architecture, build steps or visual rules change.
- Add an ADR for decisions that affect the public API, dependencies or build.
- Keep README and BUILDING commands working; test them from a clean build
  directory.

## Commit messages

Use a short imperative subject, then a body that explains why the change is
needed:

```
Fix counter-clockwise front faces in the scene pipeline

The projection flips Y, so the previous CLOCKWISE setting culled the island
top and exposed the inside of the rock skirt. Mesh factories emit
counter-clockwise triangles; align the rasteriser with them and add a headless
screenshot check.
```

Avoid "fixes", "updates" and "misc". One logical change per commit.

## Pull requests

- Describe the problem, the approach and how it was tested.
- Include screenshots for visual changes.
- Keep the diff focused; separate refactors from behaviour changes.
- Make sure the portable, coverage and sanitizer jobs pass.

## Code of conduct

Be respectful and constructive. Harassment, personal attacks and discriminatory
language are not acceptable. Maintainers may remove comments, commits or
contributions that violate this standard.

## Licence

By contributing, you agree that your contribution is licensed under the GNU
General Public License v3.0, the same licence as the project.
