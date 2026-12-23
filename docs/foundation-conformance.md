# Phasewalk Foundation conformance

Phasewalk was generated from the Foundation native-product starter.

## Foundation snapshot

- Source: `https://github.com/BridgeTech-Agent-Lab/foundation`
- Commit: `a091f8d324484ffd53564441da5cb29a981aa3b2`

## Adopted Foundation services

The silent stub adopts the shared touch lifecycle, encoder/input contracts,
display and render helpers, LED composition, Credits conventions, page
controller, mirror contract, target arithmetic checker, and resource-budget
checker. The shared framework tests run in native CI before the product is
overlaid into the pinned `fm1-base` build.

For audio-producing products, explicitly record whether `framework/output.h`
is adopted. If adopted, apply MAIN attenuation after voice/FX processing and
before writing the stereo `lr` buffer; preserve the −24 dB safe boot default.

Development and candidate builds inherit Foundation's screen-mirror contract:
the generated `fm1.toml` must contain `mirror = true`, and the product must
remain compatible with exact PNG capture through `tools/fm1_mirror.py`.

## Intentionally omitted Foundation services

The stub does not yet use audio, MIDI, note tracking, LFO, FX, persistence, or
the MAIN output trim. These services remain in the copied framework snapshot;
their omission is temporary product scope, not permission to delete them.

## Product-owned extensions

The planned product-owned extensions are the fixed-point binaural oscillator,
preset definitions, DEV calibration controls, and the final visualizer. None
are present in the silent bootstrap milestone.
