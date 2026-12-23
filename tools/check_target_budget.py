#!/usr/bin/env python3
"""Check FM-1 image budgets and the audio-callback safety contract."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


def fail(message: str) -> None:
    raise SystemExit(f"target budget contract: {message}")


def strip_c_source(source: str) -> str:
    source = re.sub(r"//[^\n]*", "", source)
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.DOTALL)
    return re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', "", source)


def function_body(source: str, symbol: str) -> str:
    clean = strip_c_source(source)
    match = re.search(
        rf"\b{re.escape(symbol)}\s*\([^;{{}}]*\)\s*\{{", clean)
    if not match:
        fail(f"callback {symbol} not found")
    depth = 1
    index = match.end()
    start = index
    while index < len(clean) and depth:
        if clean[index] == "{":
            depth += 1
        elif clean[index] == "}":
            depth -= 1
        index += 1
    if depth:
        fail(f"callback {symbol} has unbalanced braces")
    return clean[start:index - 1]


def check_callback(budget: dict, source_root: Path) -> None:
    callback = budget.get("callback")
    if not isinstance(callback, dict):
        fail("budget must declare a callback object")
    source_name = callback.get("source")
    symbol = callback.get("symbol")
    if not isinstance(source_name, str) or not isinstance(symbol, str):
        fail("callback.source and callback.symbol are required strings")
    source_path = source_root / source_name
    if not source_path.is_file():
        fail(f"callback source does not exist: {source_path}")
    body = function_body(source_path.read_text(), symbol)
    forbidden = callback.get("forbidden_tokens", [])
    if not isinstance(forbidden, list) or not all(
            isinstance(token, str) and token for token in forbidden):
        fail("callback.forbidden_tokens must be a list of non-empty strings")
    for token in forbidden:
        if token in body:
            fail(f"callback {symbol} contains forbidden operation {token!r}")

    max_loops = callback.get("max_loop_count", 1)
    if not isinstance(max_loops, int) or max_loops < 0:
        fail("callback.max_loop_count must be a non-negative integer")
    loop_count = len(re.findall(r"\b(?:for|while|do)\b", body))
    if loop_count > max_loops:
        fail(f"callback {symbol} has {loop_count} loops; budget allows {max_loops}")

    sample_rate = callback.get("sample_rate_hz")
    max_frames = callback.get("max_frames")
    budget_percent = callback.get("budget_percent")
    if (not isinstance(sample_rate, int) or sample_rate <= 0
            or not isinstance(max_frames, int) or max_frames <= 0
            or not isinstance(budget_percent, int)
            or not 1 <= budget_percent <= 100):
        fail("callback sample_rate_hz, max_frames, and budget_percent are invalid")
    deadline_ms = max_frames * 1000.0 / sample_rate
    budget_ms = deadline_ms * budget_percent / 100.0
    print(
        f"callback contract: {symbol}, {max_frames} frames at {sample_rate} Hz; "
        f"deadline {deadline_ms:.3f} ms, budget {budget_ms:.3f} ms; "
        f"{loop_count} bounded loop(s), static-only")


def check_sizes(sizes_path: Path, budget: dict) -> None:
    try:
        sizes = json.loads(sizes_path.read_text())
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read sizes report {sizes_path}: {error}")
    if not isinstance(sizes, dict):
        fail("sizes report must be a JSON object")

    flash = sizes.get("flash")
    app_slot = sizes.get("app_slot")
    if not isinstance(flash, int) or not isinstance(app_slot, int):
        fail("sizes report must contain integer flash and app_slot values")
    if flash < 0 or app_slot <= 0 or flash > app_slot:
        fail(f"flash image {flash!r} does not fit app slot {app_slot!r}")

    flash_budget = budget.get("flash")
    if not isinstance(flash_budget, dict):
        fail("budget must declare a flash object")
    minimum_free = flash_budget.get("minimum_free_bytes")
    if not isinstance(minimum_free, int) or minimum_free < 0:
        fail("flash.minimum_free_bytes must be a non-negative integer")
    flash_free = app_slot - flash
    if flash_free < minimum_free:
        fail(f"flash has {flash_free} B free; requires {minimum_free} B")
    print(f"flash: {flash:,} / {app_slot:,} B, {flash_free:,} B free")

    for name in ("ram", "pool", "ramtext"):
        values = budget.get(name)
        used = sizes.get(name)
        if not isinstance(values, dict):
            fail(f"budget must declare a {name} object")
        capacity = values.get("capacity_bytes")
        minimum_free = values.get("minimum_free_bytes")
        if (not isinstance(used, int) or used < 0
                or not isinstance(capacity, int) or capacity <= 0
                or not isinstance(minimum_free, int) or minimum_free < 0):
            fail(f"invalid {name} size or budget")
        free = capacity - used
        if free < 0:
            fail(f"{name} uses {used} B; capacity is {capacity} B")
        if free < minimum_free:
            fail(f"{name} has {free} B free; requires {minimum_free} B")
        print(f"{name}: {used:,} / {capacity:,} B, {free:,} B free")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--budget", type=Path, required=True)
    parser.add_argument("--sizes", type=Path)
    parser.add_argument("--source-root", type=Path, default=Path("."))
    args = parser.parse_args()
    try:
        budget = json.loads(args.budget.read_text())
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read budget {args.budget}: {error}")
    if not isinstance(budget, dict) or budget.get("version") != 1:
        fail("budget version must be 1")
    check_callback(budget, args.source_root)
    if args.sizes:
        check_sizes(args.sizes, budget)
    else:
        print("resource report: deferred until native sizes.json is available")
    print("target budget contract: OK")


if __name__ == "__main__":
    main()
