#!/usr/bin/env python3
"""Product-owned entry point for the shared FM-1 raster asset pipeline."""

from pathlib import Path
import sys

PRODUCT_ROOT = Path(__file__).resolve().parents[1]
MANIFEST = PRODUCT_ROOT / "docs/ui/raster-assets.json"


if __name__ == "__main__":
    if not MANIFEST.exists():
        print(f"no raster manifest at {MANIFEST}; skipping asset generation")
    else:
        from generate_raster_assets import main as generate_raster_assets

        generate_raster_assets(["--manifest", str(MANIFEST), *sys.argv[1:]])
