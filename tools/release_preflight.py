#!/usr/bin/env python3
"""Verify an FM-1 native release or handoff candidate."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path


IDENTITY_OFFSET = 0x2F
IDENTITY_STRIDE = 0x30
IDENTITY_LENGTH = 20
VERSION_RE = re.compile(r"^(\d+)\.(\d+)\.(\d+)(?:-.+)?$")
IDENTITY_RE = re.compile(r"^FM-1_[0-9A-Fa-f]+$")


def expected_identity(prefix: str, version: str) -> str:
    if not IDENTITY_RE.fullmatch(prefix):
        raise ValueError(f"invalid identity prefix: {prefix}")
    if version == "DEV":
        return prefix + "00"
    match = VERSION_RE.fullmatch(version)
    if not match:
        raise ValueError(f"version must be DEV or MAJOR.MINOR.PATCH: {version}")
    major, minor, patch = (int(value) for value in match.groups())
    if major > 9 or minor > 9 or patch > 99:
        raise ValueError(
            f"version must fit compact FM-1 identity encoding: {version}"
        )
    return prefix + f"{major}{minor}{patch:02d}"


def package_identity(package: bytes) -> str:
    required = (IDENTITY_LENGTH - 1) * IDENTITY_STRIDE + IDENTITY_OFFSET + 1
    if len(package) < required:
        raise ValueError("package is too small to contain an FM-1 identity")
    return "".join(
        chr((package[index * IDENTITY_STRIDE + IDENTITY_OFFSET] - index - 1) & 0xFF)
        for index in range(IDENTITY_LENGTH)
        if package[index * IDENTITY_STRIDE + IDENTITY_OFFSET] != 0x7D
    )


def checksum_entry(checksums: Path, package_name: str) -> str:
    lines = [line.strip() for line in checksums.read_text().splitlines() if line.strip()]
    if len(lines) != 1:
        raise ValueError("SHA256SUMS must contain exactly one checksum entry")
    fields = lines[0].split()
    if len(fields) != 2 or fields[1] != package_name:
        raise ValueError("SHA256SUMS must name the candidate package exactly")
    if not re.fullmatch(r"[0-9a-fA-F]{64}", fields[0]):
        raise ValueError("SHA256SUMS contains an invalid SHA-256 digest")
    return fields[0].lower()


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--package-name", required=True)
    parser.add_argument("--manifest-id", required=True)
    parser.add_argument("--manifest-name", required=True)
    parser.add_argument("--license", required=True, dest="license_name")
    parser.add_argument("--source-url", required=True)
    parser.add_argument("--identity-prefix", required=True)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()

    candidate = args.candidate
    manifest_path = args.manifest
    if not candidate.is_dir():
        raise SystemExit(f"candidate directory not found: {candidate}")
    expected_entries = {"README.md", "SHA256SUMS", args.package_name}
    entries = {path.name for path in candidate.iterdir()}
    if entries != expected_entries or any(path.is_dir() for path in candidate.iterdir()):
        raise SystemExit(f"candidate root must contain exactly {sorted(expected_entries)}")

    package = candidate / args.package_name
    if not package.is_file() or package.stat().st_size == 0:
        raise SystemExit(f"candidate package is missing or empty: {package}")
    checksums = candidate / "SHA256SUMS"
    expected_hash = checksum_entry(checksums, args.package_name)
    actual_hash = hashlib.sha256(package.read_bytes()).hexdigest()
    if actual_hash != expected_hash:
        raise SystemExit(
            f"SHA-256 mismatch for {args.package_name}: "
            f"{actual_hash} != {expected_hash}"
        )

    try:
        manifest = json.loads(manifest_path.read_text())
    except (OSError, json.JSONDecodeError) as error:
        raise SystemExit(f"cannot read package manifest {manifest_path}: {error}")
    if not isinstance(manifest, dict):
        raise SystemExit("package manifest must contain an object")
    expected_fields = {
        "id": args.manifest_id,
        "name": args.manifest_name,
        "license": args.license_name,
        "source": args.source_url,
    }
    for field, expected in expected_fields.items():
        actual = manifest.get(field)
        if actual != expected:
            raise SystemExit(f"manifest {field} mismatch: {actual!r} != {expected!r}")

    expected_package_identity = expected_identity(args.identity_prefix, args.version)
    actual_package_identity = package_identity(package.read_bytes())
    if actual_package_identity != expected_package_identity:
        raise SystemExit(
            f"package identity mismatch: {actual_package_identity!r} != "
            f"{expected_package_identity!r}"
        )

    print(f"release preflight: {args.package_name}")
    print(f"  manifest: {args.manifest_id} / {args.manifest_name}")
    print(f"  license: {args.license_name}")
    print(f"  source: {args.source_url}")
    print(f"  identity: {actual_package_identity}")
    print(f"  sha256: {actual_hash}")
    print("  candidate root: README.md, SHA256SUMS, package")
    print("release preflight: PASS")


if __name__ == "__main__":
    main()
