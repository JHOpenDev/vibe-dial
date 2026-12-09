#!/usr/bin/env python3
"""Check or apply the three local ESP32-BLE-Keyboard compatibility patches."""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import sys

PATCHES = (
    (
        "BLEDevice::init(deviceName);",
        "BLEDevice::init(String(deviceName.c_str()));",
    ),
    (
        "hid->manufacturer()->setValue(deviceManufacturer);",
        "hid->manufacturer()->setValue((uint8_t *)deviceManufacturer.c_str(), deviceManufacturer.length());",
    ),
    (
        "pSecurity->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_MITM_BOND);",
        "pSecurity->setAuthenticationMode(ESP_LE_AUTH_BOND);",
    ),
)


def patched_source(source: str) -> tuple[str, int, int]:
    """Return updated source, patch count, and already-patched count; never write."""
    updated = source
    applied = 0
    already = 0
    for old, new in PATCHES:
        old_count = updated.count(old)
        new_count = updated.count(new)
        if old_count == 0 and new_count == 1:
            already += 1
            continue
        if old_count != 1 or new_count != 0:
            raise ValueError(
                "expected exactly one upstream occurrence and no patched occurrence: " + old
            )
        updated = updated.replace(old, new, 1)
        applied += 1
    return updated, applied, already


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Patch a caller-supplied T-vK/ESP32-BLE-Keyboard v0.3.2 copy."
    )
    parser.add_argument("library_dir", type=Path, help="directory containing BleKeyboard.cpp")
    parser.add_argument("--write", action="store_true", help="apply changes; default is check only")
    args = parser.parse_args()

    source_path = args.library_dir / "BleKeyboard.cpp"
    if not source_path.is_file():
        parser.error(f"file not found: {source_path}")
    source = source_path.read_text(encoding="utf-8")
    try:
        updated, applied, already = patched_source(source)
    except ValueError as error:
        print(f"PATCH_REFUSED: {error}", file=sys.stderr)
        return 1

    if applied == 0:
        print(f"ALREADY_PATCHED: {already} fixes present; no write needed")
        return 0
    if not args.write:
        print(f"PATCH_REQUIRED: {applied} fixes ready, {already} already present; no file changed")
        print("Rerun with --write to apply them.")
        return 0

    temporary = source_path.with_name(source_path.name + ".ec11-tmp")
    if temporary.exists():
        print(f"PATCH_REFUSED: temporary path already exists: {temporary}", file=sys.stderr)
        return 1
    try:
        temporary.write_text(updated, encoding="utf-8")
        os.replace(temporary, source_path)
    finally:
        if temporary.exists():
            temporary.unlink()
    print(f"PATCH_APPLIED: {applied} fixes written, {already} already present")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
