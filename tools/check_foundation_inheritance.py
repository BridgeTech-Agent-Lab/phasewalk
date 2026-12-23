#!/usr/bin/env python3
"""Validate the Foundation inheritance contract for a generated product."""

from __future__ import annotations

import argparse
import re
from pathlib import Path


FOUNDATION_REPOSITORY = "https://github.com/BridgeTech-Agent-Lab/foundation"
SHA_RE = re.compile(r"[0-9a-f]{40}")
COMPLETE_FRAMEWORK = (
    "arp.h", "cc.h", "control.h", "credits.h", "display.h", "encoder.h",
    "fx.h", "gesture.h", "input.h", "instrument.c", "instrument.h", "led.h",
    "lfo.h", "lfo_control.h", "midi.h", "note.h", "page.h", "persistence.h",
    "render.h", "touch.h",
)


def fail(message: str) -> None:
    raise SystemExit(f"Foundation inheritance: {message}")


def parse_snapshot(path: Path) -> dict[str, str]:
    if not path.is_file():
        fail(f"missing {path}")
    values: dict[str, str] = {}
    for line in path.read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            fail(f"malformed snapshot line: {line!r}")
        key, value = line.split("=", 1)
        values[key.strip()] = value.strip()
    if values.get("schema") != "1":
        fail("snapshot schema must be 1")
    if values.get("source") != FOUNDATION_REPOSITORY:
        fail("snapshot source must identify the Foundation repository")
    commit = values.get("commit", "")
    if not SHA_RE.fullmatch(commit):
        fail("snapshot commit must be a full 40-character SHA")
    return values


def check(root: Path, product_dir: Path, workflow: Path,
          expected_commit: str | None, require_complete: bool) -> None:
    snapshot = parse_snapshot(root / "foundation.snapshot")
    commit = snapshot["commit"]
    if expected_commit and commit != expected_commit:
        fail(f"snapshot commit {commit} does not match {expected_commit}")
    framework_names = tuple(
        name.strip() for name in snapshot.get("framework", "").split(",")
        if name.strip())
    if not framework_names:
        fail("snapshot must list copied framework files")
    if len(set(framework_names)) != len(framework_names):
        fail("snapshot framework inventory contains duplicates")
    if require_complete and set(framework_names) != set(COMPLETE_FRAMEWORK):
        fail("starter framework inventory does not match the current baseline")

    conformance = root / "docs" / "foundation-conformance.md"
    if not conformance.is_file():
        fail(f"missing {conformance}")
    conformance_text = conformance.read_text()
    for marker in (
        "Foundation conformance",
        "Adopted Foundation services",
        "Intentionally omitted Foundation services",
        "Product-owned extensions",
        commit,
    ):
        if marker not in conformance_text:
            fail(f"conformance record is missing {marker!r}")

    readme = root / "README.md"
    if not readme.is_file() or "Required Foundation inheritance" not in readme.read_text():
        fail("starter README does not include the Foundation inheritance rule")

    product = root / product_dir
    test_path = product / "tests" / "basic.txt"
    if not test_path.is_file():
        test_path = product / "basic.txt"
    for name in ("app.c", "app.h"):
        if not (product / name).is_file():
            fail(f"product starter file is missing: {product_dir / name}")
    if not test_path.is_file():
        fail(f"product test file is missing: {test_path}")

    framework = root / "framework"
    for name in framework_names:
        if not (framework / name).is_file():
            fail(f"required framework file is missing: framework/{name}")

    for name in ("LICENSE", "THIRD_PARTY_NOTICES.md"):
        if not (root / name).is_file():
            fail(f"required provenance file is missing: {name}")
    if require_complete and not (root / "resource-budget.json").is_file():
        fail("starter provenance file is missing: resource-budget.json")

    workflow_path = root / workflow
    if not workflow_path.is_file():
        fail(f"missing native workflow: {workflow}")
    workflow_text = workflow_path.read_text()
    for marker in (
        "check_foundation_inheritance.py",
        "foundation.snapshot",
        "docs/foundation-conformance.md",
        "framework/**",
    ):
        if marker not in workflow_text:
            fail(f"native workflow is missing {marker!r}")

    print("Foundation inheritance: OK")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=Path("."))
    parser.add_argument("--product-dir", type=Path, required=True)
    parser.add_argument("--workflow", type=Path, required=True)
    parser.add_argument("--expected-commit")
    parser.add_argument("--require-complete", action="store_true")
    args = parser.parse_args()
    check(args.root.resolve(), args.product_dir, args.workflow,
          args.expected_commit, args.require_complete)


if __name__ == "__main__":
    main()
