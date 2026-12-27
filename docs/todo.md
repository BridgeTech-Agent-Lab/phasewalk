# Phasewalk TODO

## Migrate the DEV page to the Foundation contract

- [ ] Replace the product-local DEV identity/current-input renderer with
  `framework/dev.h` and `fm_standard_render_dev()`.
- [ ] Declare Phasewalk's no-MIDI/no-keybed DEV capabilities and preserve only
  its product-specific diagnostics as extensions of the shared model.
- [ ] Add native host coverage for DEV page navigation, unavailable input
  fields, redraw invalidation, and full diagnostic behavior before hardware
  validation.

Phasewalk currently has no FX or calibration pages; this DEV migration is
independent of the future FX/Calibration work.
