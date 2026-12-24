# Phasewalk Foundation conformance

Phasewalk was generated from the Foundation native-product starter.

## Foundation snapshot

- Source: `https://github.com/BridgeTech-Agent-Lab/foundation`
- Commit: `a091f8d324484ffd53564441da5cb29a981aa3b2`

## Adopted Foundation services

The current product adopts the shared touch lifecycle, encoder/input
contracts, display and render helpers, LED composition, Credits conventions,
page controller, mirror contract, target arithmetic checker, resource-budget
checker, and MAIN output trim. The shared framework tests run in native CI
before the product is overlaid into the pinned `fm1-base` build.

Phasewalk applies MAIN attenuation after its two oscillator lanes and before
writing the stereo `lr` buffer. Its product default is 0 dB; users should
start with the FM-1 physical volume low.

Development and candidate builds inherit Foundation's screen-mirror contract:
the generated `fm1.toml` must contain `mirror = true`, and the product must
remain compatible with exact PNG capture through `tools/fm1_mirror.py`.

## Intentionally omitted Foundation services

Phasewalk does not yet use MIDI, note tracking, LFO, FX, or persistence.
These services remain in the copied framework snapshot; their omission is
product scope, not permission to delete them.

## Product-owned extensions

The product-owned extensions are the fixed-point binaural oscillator, preset
definitions, DEV calibration controls, the XY visualizer, and the raster
splash artwork. The oscillator, DEV controls, presets, XY feature screen,
stereo output path, hardware evidence path, and splash are present. Remaining
product work is limited to listening-based preset refinement, optional XY
visual polish, and the next patch release after the current splash correction.
