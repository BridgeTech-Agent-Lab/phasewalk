#!/usr/bin/env python3
"""Validate the Firmware Hub metadata contract for this repository."""

import json
import re
import struct
from pathlib import Path
from urllib.parse import urlparse


ALLOWED_FIELDS = {
    "what", "displayname", "author", "kinds", "video", "devices",
    "play", "editor", "cheat", "image", "color", "sounds", "verify",
    "smk37",
}
# Foundation deliberately starts with the two metadata values we have
# exercised successfully. Expand this only after a separate Hub validation.
KINDS = {"synth", "other"}
DEVICES = {
    "m-vave-fm-1", "m-vave-smk-37-pro", "m-vave-smk-37-elite",
    "m-vave-mke-p37",
}
HTTPS = re.compile(r"^https://")
VERIFY = re.compile(r"^hub-[0-9a-f]{8}$")
SOUNDS = re.compile(r"^(none|own|CC0: .+|public domain: .+|licensed: .+, .+)$")


def fail(message):
    raise SystemExit(f"Firmware Hub metadata: {message}")


def image_dimensions(path, data):
    if data.startswith(b"\x89PNG\r\n\x1a\n"):
        if len(data) < 24:
            fail(f"image is truncated: {path}")
        return struct.unpack(">II", data[16:24])
    if data.startswith(b"RIFF") and data[8:12] == b"WEBP":
        if data[12:16] == b"VP8X" and len(data) >= 30:
            return (1 + int.from_bytes(data[24:27], "little"),
                    1 + int.from_bytes(data[27:30], "little"))
        fail(f"WebP image needs a VP8X header: {path}")
    if data.startswith(b"\xff\xd8"):
        pos = 2
        while pos + 9 < len(data):
            while pos < len(data) and data[pos] != 0xFF:
                pos += 1
            while pos < len(data) and data[pos] == 0xFF:
                pos += 1
            if pos >= len(data):
                break
            marker = data[pos]
            pos += 1
            if marker in {0xD8, 0xD9}:
                continue
            if pos + 2 > len(data):
                break
            length = int.from_bytes(data[pos:pos + 2], "big")
            if marker in set(range(0xC0, 0xC4)) | set(range(0xC5, 0xC8)) \
                    | set(range(0xC9, 0xCC)) | set(range(0xCD, 0xD0)):
                if length >= 7 and pos + 7 <= len(data):
                    return (int.from_bytes(data[pos + 5:pos + 7], "big"),
                            int.from_bytes(data[pos + 3:pos + 5], "big"))
                break
            pos += length
    fail(f"image is not a supported PNG, WebP, or JPEG: {path}")


def check_url(name, value):
    if not isinstance(value, str) or not HTTPS.match(value):
        fail(f"{name} must be an https:// URL")
    if not urlparse(value).netloc:
        fail(f"{name} has no host")


def main():
    metadata_path = Path("fmhub.json")
    if not metadata_path.is_file():
        fail("fmhub.json is missing")
    try:
        metadata = json.loads(metadata_path.read_text())
    except json.JSONDecodeError as exc:
        fail(f"fmhub.json is invalid JSON: {exc}")
    if not isinstance(metadata, dict):
        fail("top level must be an object")

    unknown = set(metadata) - ALLOWED_FIELDS
    if unknown:
        fail(f"unsupported field(s): {', '.join(sorted(unknown))}")
    for required in ("what", "kinds", "verify"):
        if required not in metadata:
            fail(f"required field is missing: {required}")

    what = metadata["what"]
    if not isinstance(what, str) or not 1 <= len(what) <= 300:
        fail("what must be 1-300 characters")
    if re.search(r"https?://|<[^>]+>|[{}]", what):
        fail("what must be plain text without links, HTML, or code")

    for field, minimum, maximum in (("displayname", 2, 40), ("author", 2, 60)):
        if field in metadata and (not isinstance(metadata[field], str)
                                  or not minimum <= len(metadata[field]) <= maximum):
            fail(f"{field} must be {minimum}-{maximum} characters")

    kinds = metadata["kinds"]
    if (not isinstance(kinds, list) or not kinds
            or any(kind not in KINDS for kind in kinds)):
        fail(f"kinds must be a non-empty list from {sorted(KINDS)}")

    if "devices" in metadata:
        devices = metadata["devices"]
        if (not isinstance(devices, list)
                or any(device not in DEVICES for device in devices)):
            fail(f"devices must be a list from {sorted(DEVICES)}")

    for field in ("video", "play", "editor", "cheat"):
        if field in metadata:
            check_url(field, metadata[field])

    if "image" in metadata:
        image = Path(metadata["image"])
        if image.is_absolute() or ".." in image.parts or not image.is_file():
            fail(f"image path is not a repository file: {image}")
        data = image.read_bytes()
        if len(data) > 300_000:
            fail(f"image exceeds 300 KB: {image}")
        width, height = image_dimensions(image, data)
        if not (240 <= width <= 1024 and width == height):
            fail(f"image must be square and 240-1024 px: {image} is {width}x{height}")

    if "color" in metadata and (not isinstance(metadata["color"], str)
                                 or not re.fullmatch(r"#[0-9A-Fa-f]{6}", metadata["color"])):
        fail("color must be #RRGGBB")
    if "sounds" in metadata and (not isinstance(metadata["sounds"], str)
                                  or not SOUNDS.fullmatch(metadata["sounds"])):
        fail("sounds has an unsupported value")
    if not VERIFY.fullmatch(metadata["verify"]):
        fail("verify must look like hub-1234abcd")

    if "smk37" in metadata:
        smk37 = metadata["smk37"]
        if not isinstance(smk37, dict) or set(smk37) - {"what", "image", "install", "guide"}:
            fail("smk37 must contain only what, image, install, and guide")
        for field in ("install", "guide"):
            if field in smk37:
                check_url(f"smk37.{field}", smk37[field])

    print(f"Firmware Hub metadata: OK ({metadata_path})")


if __name__ == "__main__":
    main()
