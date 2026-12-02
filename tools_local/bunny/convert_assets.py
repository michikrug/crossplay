#!/usr/bin/env python3
"""Convert Sticky Bunny's generated art into per-asset .bin files for the SD card.

Source: src/ui/assets/desktop_pet_assets.cpp from reTerminal_Sticky_Bunny (MIT, Copyright (c) 2026
limengdu; licence in src/apps_local/bunny/third_party/LICENSE-STICKY-BUNNY.txt).
Output: <out>/<name>.bin, one per PixelAsset, named in snake_case
(kSleepSceneA -> sleep_scene_a.bin).

File format (little endian): u16 width, u16 height, then the source bitmap
untouched: MSB-first, each row padded to a whole byte, a set bit is ink. For a
*_mask asset a set bit means "opaque", so the app paints it white before the art.

Run with -I: the input is third-party data, not code we trust to sit beside us.
    python3 -I tools_local/bunny/convert_assets.py <assets.cpp> <out-dir>
"""
import re
import struct
import sys
from pathlib import Path


def snake(camel: str) -> str:
    # "SleepSceneA" -> "sleep_scene_a"; a trailing capital stays attached to its word.
    return re.sub(r"(?<!^)(?=[A-Z])", "_", camel).lower()


def main(src: Path, out: Path) -> None:
    text = src.read_text()
    data = {
        m.group(1): bytes(int(h, 16) for h in re.findall(r"0x([0-9a-fA-F]{2})", m.group(2)))
        for m in re.finditer(r"const uint8_t k(\w+)Data\[\]\s*=\s*\{(.*?)\};", text, re.S)
    }
    dims = {
        m.group(1): (int(m.group(2)), int(m.group(3)), m.group(4))
        for m in re.finditer(r"const PixelAsset k(\w+)\s*=\s*\{(\d+),\s*(\d+),\s*k(\w+)Data\}", text)
    }
    if not data or not dims:
        sys.exit("no assets found: is this desktop_pet_assets.cpp?")

    out.mkdir(parents=True, exist_ok=True)
    total = 0
    for name, (w, h, array) in dims.items():
        raw = data[array]
        want = ((w + 7) // 8) * h
        # A size mismatch means the source format changed; refuse rather than ship garbage.
        assert len(raw) == want, f"{name}: {len(raw)} bytes, expected {want} for {w}x{h}"
        (out / f"{snake(name)}.bin").write_bytes(struct.pack("<HH", w, h) + raw)
        total += len(raw) + 4
    print(f"wrote {len(dims)} assets, {total} bytes, to {out}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(Path(sys.argv[1]), Path(sys.argv[2]))
