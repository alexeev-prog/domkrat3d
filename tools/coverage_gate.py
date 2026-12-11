#!/usr/bin/env python3
"""Run the portable test suite and enforce coverage thresholds.

The gate covers compiled portable sources: ``src/`` and the Shard Run logic in
``examples/shard_run/``. Header-only inline code and the Vulkan runtime are
outside the line-coverage scope; see docs/COVERAGE.md for the rationale.
"""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

FILTERS = ("src/", "examples/shard_run/")
EXCLUDES = ("tests/", "build/")


def find_gcovr(requested: str) -> str:
    candidate = shutil.which(requested)
    if candidate:
        return candidate
    local = Path.home() / ".local" / "bin" / "gcovr"
    if local.is_file():
        return str(local)
    raise SystemExit(
        "gcovr was not found. Install it with 'python3 -m pip install --user gcovr'."
    )


def clear_profile_data(build_dir: Path) -> None:
    for data_file in build_dir.rglob("*.gcda"):
        data_file.unlink()


def run(command: list[str], cwd: Path | None = None) -> None:
    printable = " ".join(str(part) for part in command)
    print(f"$ {printable}", flush=True)
    subprocess.run(command, cwd=cwd, check=True)


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", default="build/cov", help="coverage build directory")
    parser.add_argument("--tests", default=None, help="path to the test executable")
    parser.add_argument("--gcovr", default="gcovr", help="gcovr executable or name")
    parser.add_argument("--line-threshold", type=float, default=100.0)
    parser.add_argument("--function-threshold", type=float, default=100.0)
    parser.add_argument("--branch-threshold", type=float, default=70.0)
    parser.add_argument("--xml", default=None, help="write a Cobertura XML report")
    parser.add_argument("--html", default=None, help="write an HTML report directory")
    parser.add_argument("--skip-run", action="store_true", help="use existing .gcda files")
    return parser.parse_args(argv)


def main(argv: list[str]) -> int:
    args = parse_args(argv)
    root = Path(__file__).resolve().parents[1]
    build_dir = (root / args.build_dir).resolve()
    if not build_dir.is_dir():
        raise SystemExit(f"build directory does not exist: {build_dir}")

    tests = Path(args.tests).resolve() if args.tests else build_dir / "tests" / "domkrat3d_tests"
    if not tests.is_file():
        raise SystemExit(f"test executable does not exist: {tests}")

    if not args.skip_run:
        clear_profile_data(build_dir)
        run([str(tests)], cwd=root)

    gcovr = find_gcovr(args.gcovr)
    summary_path = build_dir / "coverage-summary.json"
    summary_command = [
        gcovr,
        "--root",
        str(root),
        "--gcov-ignore-errors",
        "source_not_found",
        "--exclude-lines-by-pattern",
        r"^\s*}\s*$",
        "--json-summary",
        str(summary_path),
    ]
    for pattern in FILTERS:
        summary_command.extend(["--filter", pattern])
    for pattern in EXCLUDES:
        summary_command.extend(["--exclude", pattern])
    run(summary_command, cwd=root)

    data = json.loads(summary_path.read_text(encoding="utf-8"))
    line_percent = float(data["line_percent"])
    function_percent = float(data["function_percent"])
    branch_percent = float(data["branch_percent"])

    print()
    print(f"lines:     {line_percent:5.1f}%  "
          f"({data['line_covered']}/{data['line_total']})")
    print(f"functions: {function_percent:5.1f}%  "
          f"({data['function_covered']}/{data['function_total']})")
    print(f"branches:  {branch_percent:5.1f}%  "
          f"({data['branch_covered']}/{data['branch_total']})")

    if args.xml:
        xml_path = (root / args.xml).resolve()
        xml_command = [
            gcovr,
            "--root",
            str(root),
            "--gcov-ignore-errors",
            "source_not_found",
            "--exclude-lines-by-pattern",
            r"^\s*}\s*$",
            "--xml",
            str(xml_path),
        ]
        for pattern in FILTERS:
            xml_command.extend(["--filter", pattern])
        for pattern in EXCLUDES:
            xml_command.extend(["--exclude", pattern])
        run(xml_command, cwd=root)

    if args.html:
        html_dir = (root / args.html).resolve()
        html_command = [
            gcovr,
            "--root",
            str(root),
            "--gcov-ignore-errors",
            "source_not_found",
            "--exclude-lines-by-pattern",
            r"^\s*}\s*$",
            "--html-details",
            str(html_dir / "index.html"),
        ]
        for pattern in FILTERS:
            html_command.extend(["--filter", pattern])
        for pattern in EXCLUDES:
            html_command.extend(["--exclude", pattern])
        html_dir.mkdir(parents=True, exist_ok=True)
        run(html_command, cwd=root)

    failures: list[str] = []
    if line_percent + 1e-9 < args.line_threshold:
        failures.append(f"line coverage {line_percent:.1f}% < {args.line_threshold:.1f}%")
    if function_percent + 1e-9 < args.function_threshold:
        failures.append(
            f"function coverage {function_percent:.1f}% < {args.function_threshold:.1f}%"
        )
    if branch_percent + 1e-9 < args.branch_threshold:
        failures.append(f"branch coverage {branch_percent:.1f}% < {args.branch_threshold:.1f}%")

    if failures:
        print("\ncoverage gate failed:", file=sys.stderr)
        for failure in failures:
            print(f"  - {failure}", file=sys.stderr)
        return 1

    print("\ncoverage gate passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
