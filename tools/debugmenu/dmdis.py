#!/usr/bin/env python3
"""Annotated MIPS disassembler for the debug-menu investigation (doc 055).

Image = de-swapped RDRAM dump (main segment) with ovl1 overlaid at 0x8038A400,
ovl1 inflated straight from the ROM (raw deflate @ ROM 0xB5C534), so every
ovl1 byte shown is ROM-derived.

usage: dmdis.py START END [--dump PATH]   (addresses hex, END exclusive or 'ret')
"""
import sys, struct, zlib, os, argparse
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN

HERE = os.path.dirname(os.path.abspath(__file__))
ROM = os.environ.get('GC_ROM', os.path.join(HERE, '..', '..', 'San Francisco Rush 2049 (USA).z64'))
DUMP = '/tmp/m64ctl/rdram_carselect_ds.bin'
OVL1_ROM, OVL1_VA, OVL1_LEN = 0xB5C534, 0x8038A400, 194128

def load_image(dump=DUMP):
    img = bytearray(open(dump, 'rb').read())
    if img[0x400:0x404] != bytes.fromhex('3c088003'):
        for i in range(0, len(img), 4): img[i:i+4] = img[i:i+4][::-1]
    rom = open(ROM, 'rb').read()
    ov = zlib.decompressobj(-15).decompress(rom[OVL1_ROM:OVL1_ROM + 0x40000])
    assert len(ov) == OVL1_LEN, len(ov)
    o = OVL1_VA - 0x80000000
    img[o:o + len(ov)] = ov
    return img

def strtab(img):
    def w(a): return struct.unpack('>I', img[a-0x80000000:a-0x7ffffffc])[0]
    def s(a):
        o = a - 0x80000000; e = img.find(b'\0', o); return img[o:e].decode('latin1')
    return w, s

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('start'); ap.add_argument('end'); ap.add_argument('--dump', default=DUMP)
    a = ap.parse_args()
    img = load_image(a.dump)
    s = int(a.start, 16)
    e = s + 0x4000 if a.end == 'ret' else int(a.end, 16)
    md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_BIG_ENDIAN)
    stop = None
    for i in md.disasm(bytes(img[s-0x80000000:e-0x80000000]), s):
        print(f"0x{i.address:08X}: {i.mnemonic:8s} {i.op_str}")
        if a.end == 'ret':
            if stop is not None and i.address >= stop: break
            if i.mnemonic == 'jr' and i.op_str == '$ra': stop = i.address + 4

if __name__ == '__main__':
    main()
