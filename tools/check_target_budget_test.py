#!/usr/bin/env python3
"""Small host test for check_target_budget.py's static contract."""

from __future__ import annotations

import importlib.util
import json
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "check_target_budget", ROOT / "tools" / "check_target_budget.py")
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader
SPEC.loader.exec_module(MODULE)


def main() -> None:
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        source = root / "app.c"
        source.write_text(
            "void app_render(int *lr, unsigned n) {\n"
            "    for (unsigned i = 0; i < n; ++i) lr[i] = 0;\n"
            "}\n")
        budget = {
            "version": 1,
            "flash": {"minimum_free_bytes": 16},
            "ram": {"capacity_bytes": 64, "minimum_free_bytes": 8},
            "pool": {"capacity_bytes": 64, "minimum_free_bytes": 8},
            "ramtext": {"capacity_bytes": 64, "minimum_free_bytes": 8},
            "callback": {
                "source": "app.c",
                "symbol": "app_render",
                "max_loop_count": 1,
                "forbidden_tokens": ["malloc", "plat_store_"],
                "sample_rate_hz": 48000,
                "max_frames": 256,
                "budget_percent": 75,
            },
        }
        budget_path = root / "budget.json"
        sizes_path = root / "sizes.json"
        budget_path.write_text(json.dumps(budget))
        sizes_path.write_text(json.dumps({
            "flash": 80, "app_slot": 128, "ram": 32,
            "pool": 32, "ramtext": 32,
        }))
        MODULE.check_callback(budget, root)
        MODULE.check_sizes(sizes_path, budget)
    print("target budget test: OK")


if __name__ == "__main__":
    main()
