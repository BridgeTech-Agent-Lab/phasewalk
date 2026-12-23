#!/usr/bin/env python3
"""Reject target-wide arithmetic that needs unavailable runtime helpers."""

from __future__ import annotations

import argparse
import re
from pathlib import Path


WIDE_TYPES = r"(?:u?int64_t|unsigned\s+long\s+long|long\s+long)"
WIDE_DECLARATION = re.compile(rf"\b{WIDE_TYPES}\s+([A-Za-z_]\w*)")
WIDE_CAST = re.compile(rf"\(\s*{WIDE_TYPES}\s*\)")
WIDE_EXTENSION = re.compile(r"\b__(?:u?int128(?:_t)?|divdi3|moddi3)\b")
DIVISION = re.compile(r"(?<!/)/(?!/)|%")
STRING_LITERAL = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')


def uncomment(source: str) -> str:
    """Remove C comments while retaining line boundaries for diagnostics."""
    source = re.sub(r"//[^\n]*", "", source)
    source = re.sub(r"/\*.*?\*/",
                    lambda match: "\n" * match.group(0).count("\n"),
                    source, flags=re.DOTALL)
    return STRING_LITERAL.sub("", source)


def check_source(path: Path) -> None:
    text = uncomment(path.read_text())
    wide_names = set(WIDE_DECLARATION.findall(text))
    statement = ""
    statement_line = 1

    for line_number, line in enumerate(text.splitlines(), 1):
        if not statement:
            statement_line = line_number
        statement += line + "\n"
        for candidate in (line, statement):
            extension = WIDE_EXTENSION.search(candidate)
            if extension:
                raise SystemExit(
                    f"target arithmetic: {path}:{line_number}: "
                    f"unsupported wide arithmetic token {extension.group(0)}")
            if not DIVISION.search(candidate):
                continue
            if (WIDE_CAST.search(candidate)
                    or re.search(rf"\b{WIDE_TYPES}\b", candidate)
                    or any(re.search(rf"\b{re.escape(name)}\b", candidate)
                           for name in wide_names)):
                raise SystemExit(
                    f"target arithmetic: {path}:{statement_line}: "
                    "64-bit division or remainder requires an unavailable "
                    "target runtime helper; use bounded 32-bit/fixed-point "
                    "arithmetic instead")
        if ";" in line:
            statement = ""


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("sources", nargs="+", type=Path)
    args = parser.parse_args()
    for source in args.sources:
        check_source(source)
    print("target arithmetic contract: OK")


if __name__ == "__main__":
    main()
