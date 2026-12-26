#!/usr/bin/env python3
"""Verify the portable wallpaper collection without third-party dependencies."""
import hashlib
import json
from pathlib import Path
import struct


def main():
    root = Path(__file__).resolve().parent
    manifest = json.loads((root / "manifest.json").read_text())
    entries = manifest["wallpapers"]
    names = {entry["file"] for entry in entries}
    if len(names) != len(entries) or names != {p.name for p in root.glob("*.bmp")}:
        raise ValueError("Wallpaper files do not match the manifest")
    for entry in entries:
        path = root / entry["file"]
        data = path.read_bytes()
        if len(data) != entry["bytes"]:
            raise ValueError(f"{path.name}: unexpected file length")
        if hashlib.sha256(data).hexdigest() != entry["sha256"]:
            raise ValueError(f"{path.name}: checksum mismatch")
        if data[:2] != b"BM" or len(data) < 62:
            raise ValueError(f"{path.name}: invalid BMP header")
        width, height, planes, depth, compression = struct.unpack_from("<iiHHI", data, 18)
        if (width, height, planes, depth, compression) != (680, 920, 1, 1, 0):
            raise ValueError(f"{path.name}: expected 680x920, 1-bit, uncompressed BMP")
        offset = struct.unpack_from("<I", data, 10)[0]
        expected_pixels = ((width + 31) // 32) * 4 * height
        if offset + expected_pixels != len(data):
            raise ValueError(f"{path.name}: unexpected pixel storage size")
    print(f"Verified {len(entries)} wallpapers: dimensions, BMP format, sizes and SHA-256.")


if __name__ == "__main__":
    main()
