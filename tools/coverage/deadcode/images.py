#!/usr/bin/env python3
"""images.py: the code images of the cartridge, for the dead-code tools (graph.py, classify.py, label.py, listing.py).

The static code image is the ROM itself (vaddr - STATIC_DELTA = ROM offset). The game image and the two overlays are
raw-deflate streams inside the ROM; each is inflated and checked against the sha256 recorded with the decomp checkout
(SFRush2049-decomp/asm/us/<image>/symbols.json) before any word is read."""
import hashlib
import json
import sys
import zlib
from pathlib import Path

sys.dont_write_bytecode = True

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
DECOMP = ROOT / "SFRush2049-decomp"
ROM_PATH = ROOT / "San Francisco Rush 2049 (USA).z64"
ROM_SHA1 = "3f99351d7bb61656614bdb2aa1a90cfe55d1922c"

GAME_BASE = 0x80086A50
OVL_BASE = 0x8038A400
IMAGES = {  # name: (rom offset, vram base, symbols file that records the inflated image's sha256)
    "game": (0xB0CB10, GAME_BASE, DECOMP / "asm/us/blob/symbols.json"),
    "ovl1": (0xB5C534, OVL_BASE, DECOMP / "asm/us/ovl_a/symbols.json"),
    "ovl2": (0xB6FEC4, OVL_BASE, DECOMP / "asm/us/ovl_b/symbols.json"),
}
STATIC_DELTA = 0x7FFFF400                   # vaddr - delta = ROM offset


def load_images():
    rom = ROM_PATH.read_bytes()
    if hashlib.sha1(rom).hexdigest() != ROM_SHA1:
        sys.exit(f"ROM sha1 mismatch: {ROM_PATH}")
    out = {"rom": rom}
    for name, (off, base, symfile) in IMAGES.items():
        data = zlib.decompressobj(-15).decompress(rom[off:off + 0x100000])
        want = json.loads(symfile.read_text())["image_sha256"]
        got = hashlib.sha256(data).hexdigest()
        if got != want:
            sys.exit(f"{name}: inflated sha256 {got} != recorded {want}")
        out[name] = data
    return out
