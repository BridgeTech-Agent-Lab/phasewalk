# Firmware Hub project note

The `verify` value is a development placeholder. Before the first release,
reserve a free FM-1 identity, obtain the Hub-issued `verify` token, and add a
square card image. The project release contract is documented at
`docs/firmware-hub-product-release-contract.md` and enforced by
`tools/check_fmhub_metadata.py`.

Do not add a `license` property to `fmhub.json`. The root `LICENSE` file is the
license source used by the Hub.
