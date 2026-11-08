#!/usr/bin/env python3
"""Extract runtime image B (ovl2: race HUD / stunts / battle weapons) from the ROM.

Image B is a raw-DEFLATE stream at ROM 0xB6FEC4 (pointer D_8002B024), inflating
to 43,888 bytes loaded at 0x8038A400 (text 0x8038A400-0x80393B34, data to
0x80394F70, BSS 0x80394F70-0x8039B440). Facts from
SFRush2049-decomp/cloud/work/r16_runtime_images (re-verified here by sha256).

usage: ovl2_extract.py [out.bin]
"""
import hashlib, struct, sys, zlib

ROM = "/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
ROM_OFF = 0xB6FEC4
PTR_ROM = 0x2BC24          # D_8002B024 lives at ROM 0x2BC24
SIZE = 43888
SHA = "b55fc2d1b22eb1ebdf01286a69a181b496da7b45ff7aec888ff74b7db748e7cd"

def extract():
    rom = open(ROM, "rb").read()
    ptr = struct.unpack(">I", rom[PTR_ROM:PTR_ROM + 4])[0]
    d = zlib.decompressobj(-15)
    img = d.decompress(rom[ROM_OFF:ROM_OFF + 0x20000])
    return ptr, img

if __name__ == "__main__":
    ptr, img = extract()
    h = hashlib.sha256(img).hexdigest()
    print("pointer word @ROM 0x2BC24 = 0x%08X" % ptr)
    print("inflated %d bytes sha256 %s" % (len(img), h))
    ok = len(img) == SIZE and h == SHA
    print("MATCH" if ok else "MISMATCH")
    if len(sys.argv) > 1:
        open(sys.argv[1], "wb").write(img)
    sys.exit(0 if ok else 1)
