# Third-party notices and licensing

This repository and its firmware artifacts combine the
`Phasewalk` application with the pinned `fm1-base` platform and
its recursive board-support code. Review the complete upstream licensing files
at the pinned revision before redistributing a source tree or firmware
package.

This document is a project guide, not legal advice.

## Project-owned application

The files under `phasewalk/` identify themselves as **MPL-2.0**.
Preserve their SPDX headers and make corresponding modified source files
available under the MPL-2.0 when distributing a modified version.

## `fm1-base`

The current foundation is built from:

- Project: [`charlesvestal/fm1-base`](https://github.com/charlesvestal/fm1-base)
- Revision: `4860f8cd8ae671a8f69cccf279fbc1c2dc475680`
- License: MPL-2.0, applied file-by-file
- Licensing details: [`LICENSING.md`](https://github.com/charlesvestal/fm1-base/blob/main/LICENSING.md)
- Notices: [`NOTICE`](https://github.com/charlesvestal/fm1-base/blob/main/NOTICE)

`fm1-base` states that an application built on its MPL-2.0 platform may use a
different license. That does not remove the obligations attached to platform
files that are copied or modified.

## Browser installer modules

The files under `web/vendor/fm1-base/` are copied without modification from
the same pinned `fm1-base` revision under the MPL-2.0. Their local
`web/vendor/fm1-base/NOTICE.md` records the source and applies to the browser
installer payload.

## Recursive board support

The build checks out the `felucca-bsp` submodule recursively. Keep its source,
copyright, and license notices with any source distribution. Do not replace
the pinned submodule with an unreviewed revision while claiming reproducible
builds.

## Optional components

The starter workflow builds with `--no-ble` and does not enable Ableton Link,
Wi-Fi, or optional Bluetooth stacks. Future configurations may bring in
additional obligations:

| Component or feature | Licensing concern |
| --- | --- |
| Ableton Link | GPL-3.0-only when enabled; review the resulting firmware licensing before distribution. |
| JieLi SDK artifacts | Separate vendor/Apache-2.0 notices apply to selected SDK files. |
| Bluetooth/Wi-Fi stacks | Each selected stack and dependency retains its own notices and conditions. |
| Barlow and other fonts | SIL Open Font License notices apply to included font assets. |
| FatFs / SD support | FatFs carries its own BSD-style license when enabled. |
| m-bootloader materials | Retain the applicable MIT notice if redistributed. |

Do not enable an optional feature merely because it builds; review its
licensing and update these notices first.

## Redistribution checklist

For a source or firmware release:

1. State the exact `fm1-base` and `felucca-bsp` revisions.
2. Preserve upstream SPDX headers, `LICENSE`, `NOTICE`, and component notices.
3. Identify which optional features were enabled.
4. Provide corresponding modified project source and reproducible build
   instructions as required by the applicable licenses.
5. Include the firmware SHA-256 and do not imply endorsement by upstream
   contributors, M-VAVE, JieLi, or any referenced instrument manufacturer.
