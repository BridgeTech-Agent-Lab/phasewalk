#!/usr/bin/env python3
"""Fail early when an FM-1 product has an incomplete touch bootstrap."""

from __future__ import annotations

import argparse
import re
from pathlib import Path


def fail(message: str) -> None:
    raise SystemExit(f"touch bootstrap contract: {message}")


def function_region(source: str, name: str) -> str:
    match = re.search(rf"\bvoid\s+{re.escape(name)}\s*\([^)]*\)\s*\{{", source)
    if not match:
        fail(f"missing void {name}(void) lifecycle hook")
    next_function = re.search(r"\nvoid\s+\w+\s*\([^)]*\)\s*\{", source[match.end():])
    end = match.end() + next_function.start() if next_function else len(source)
    return source[match.start():end]


def check(header_path: Path, source_path: Path) -> None:
    header = header_path.read_text()
    source = source_path.read_text()

    uses_touch = any(
        token in source
        for token in ("framework/touch.h", "touch.h", "fm_touch_", "touch_keys(", "touch_on(", "touch_poll(")
    )
    if not uses_touch:
        print("touch bootstrap contract: no touch service requested")
        return

    if not re.search(r"(?m)^\s*#define\s+APP_TOUCH\b", header):
        fail(f"{header_path} uses touch input but does not declare APP_TOUCH")
    if '#include "framework/touch.h"' not in source:
        fail(f"{source_path} must include framework/touch.h")
    if re.search(r'(?m)^\s*#include\s+"touch\.h"', source):
        fail(f"{source_path} includes upstream touch.h directly; use framework/touch.h")

    ui_init = function_region(source, "app_ui_init")
    frame = function_region(source, "app_frame")
    if "fm_touch_enable();" not in ui_init:
        fail("app_ui_init must call fm_touch_enable()")
    if "fm_touch_poll();" not in frame:
        fail("app_frame must call fm_touch_poll() once per foreground frame")
    if "fm_touch_keys()" not in source:
        fail("touch-enabled products must use the fm_touch_keys() accessor")
    print("touch bootstrap contract: OK")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--header", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    args = parser.parse_args()
    check(args.header, args.source)


if __name__ == "__main__":
    main()
