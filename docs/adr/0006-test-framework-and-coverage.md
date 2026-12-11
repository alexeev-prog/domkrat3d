# ADR 0006: Minimal test framework and scoped coverage gate

- Status: accepted
- Date: 2026-06-01

## Context

The project needs fast unit tests, readable failures and a coverage gate that
runs in CI without pulling a large dependency tree. A full framework
(GoogleTest, Catch2, doctest) is convenient but adds a dependency and a
configuration surface for a project with a few dozen tests.

## Decision

Use a single-header framework in `tests/support/test_framework.hpp`:

- `DK_TEST_CASE` registers a function through a static registrar;
- `DK_REQUIRE*` macros report the file, line and expression;
- `test_main.cpp` runs every case, counts failures and returns non-zero on
  error.

Measure coverage with `gcovr` on compiled portable sources only, as described
in `docs/COVERAGE.md`. Gate lines at 99.5%, functions at 100%; report and gate
branches at 70%.

## Consequences

- Tests compile in seconds and have no external dependency.
- The framework has no fixtures, parameterised tests or mocking; tests are
  plain functions, which is enough here.
- Coverage is meaningful for deterministic code and honest about the renderer,
  which is covered by a headless smoke test instead.
- CI installs only `gcovr`; no test framework package is required.

## Alternatives considered

- GoogleTest: mature, but a large dependency for 73 tests.
- doctest: close, but the project wanted full control over output and macros.
- 100% branch coverage: would encourage artificial tests or broad exclusions.
