#!/usr/bin/env python3
"""Create stable HTML aliases for Doxygen markdown pages.

Doxygen encodes the source path into generated page names (for example
``md_docs_2PLAN.html``), and the encoding differs between versions. The
documentation links use short names such as ``plan.html``; this script resolves
the generated page and writes a small redirect.
"""

from __future__ import annotations

import argparse
import html
from pathlib import Path

ALIASES = {
    "plan": "PLAN",
    "architecture": "ARCHITECTURE",
    "ps2_style": "PS2__STYLE",
    "coverage": "COVERAGE",
    "adr_0001": "0001-vulkan",
    "adr_0002": "0002-portable",
    "adr_0003": "0003-procedural",
    "adr_0004": "0004-scene",
    "adr_0005": "0005-two-frames",
    "adr_0006": "0006-test-framework",
    "adr_0007": "0007-headless",
}


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--html", required=True, help="Doxygen HTML output directory")
    return parser.parse_args()


def find_page(html_dir: Path, token: str) -> Path | None:
    candidates = [path for path in html_dir.glob(f"md_docs_*{token}*.html") if path.is_file()]
    if not candidates:
        return None
    return max(candidates, key=lambda path: path.stat().st_size)


def write_redirect(html_dir: Path, alias: str, target: Path) -> Path:
    destination = html_dir / f"{alias}.html"
    url = html.escape(target.name)
    destination.write_text(
        "<!doctype html>\n"
        '<html lang="en">\n'
        "<head>\n"
        '  <meta charset="utf-8">\n'
        f'  <meta http-equiv="refresh" content="0; url={url}">\n'
        f'  <link rel="canonical" href="{url}">\n'
        "  <title>Redirecting</title>\n"
        "</head>\n"
        "<body>\n"
        f'  <p><a href="{url}">Open the page</a></p>\n'
        "</body>\n"
        "</html>\n",
        encoding="utf-8",
    )
    return destination


def main() -> int:
    args = parse_args()
    html_dir = Path(args.html)
    if not html_dir.is_dir():
        raise SystemExit(f"HTML output directory does not exist: {html_dir}")

    missing: list[str] = []
    for alias, token in ALIASES.items():
        target = find_page(html_dir, token)
        if target is None:
            missing.append(f"{alias} ({token})")
            continue
        destination = write_redirect(html_dir, alias, target)
        print(f"alias {destination.name} -> {target.name}")

    if missing:
        print("missing Doxygen pages: " + ", ".join(missing))
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
