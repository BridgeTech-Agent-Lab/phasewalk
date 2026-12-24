# Phasewalk

Phasewalk is a headphone-first binaural tone instrument for the M-VAVE FM-1.
Its public interface will be preset-driven, with listening scenes such as
Relax, Energize, Meditate, and Deep Journey. Detailed carrier, beat, phase,
and level controls will remain available in DEV mode for calibration and
sound-design work.

Phasewalk now has its first audio slice: two independent fixed-point sine
oscillators derived from a shared carrier and beat setting. The public preset
names are Relax, Meditate, Energize, and Deep Journey. Detailed controls remain
available through DEV mode for small variations around each preset.

## Important listening boundary

Binaural separation requires independent Left/Right listening. The FM-1's
built-in speaker is mono, so it cannot demonstrate the binaural effect. Use
standard TRS headphones or record the stereo output over USB. Start with the
FM-1 physical volume low; Phasewalk's MAIN output trim defaults to `0 dB` so
the instrument remains useful at normal listening levels without requiring
extreme amplification of recordings.

Phasewalk is an independent audio experiment and does not make medical,
therapeutic, or guaranteed brainwave-entrainment claims.

## Required Foundation inheritance

Every new FM-1 product must begin from the reusable FM-1 Foundation starter.
The exact inherited commit and the adopted, omitted, and product-owned
services are recorded in [`foundation.snapshot`](foundation.snapshot) and
[`docs/foundation-conformance.md`](docs/foundation-conformance.md).

The native workflow validates this contract before building. It also enables
the FM-1 screen mirror for exact PNG capture and uses the pinned `fm1-base`
platform revision recorded in `THIRD_PARTY_NOTICES.md`.

## Project status

The first public release and initial hardware/audio validation are complete.
The current `main` branch contains a post-release splash-art correction, so
the next patch release should be prepared only after its native build, flash,
and hardware check pass.

Phasewalk's release package and browser installer were validated successfully.
It has not been submitted to the Firmware Hub; distribution is currently
through GitHub and the project web installer.

The remaining product milestones are:

1. Audition and refine the four initial preset definitions.
2. Decide whether the XY visualizer needs further visual polish after more
   listening sessions.
3. Prepare the next patch release from the corrected splash artwork.

## Licensing and attribution

Phasewalk is released under the Mozilla Public License 2.0. It is built on
the open-source [`fm1-base`](https://github.com/charlesvestal/fm1-base) project
and the reusable FM-1 Foundation services. See [`LICENSE`](LICENSE) and
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for licensing boundaries.
