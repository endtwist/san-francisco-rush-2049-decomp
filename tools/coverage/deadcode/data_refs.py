#!/usr/bin/env python3
"""data_refs.py: every instruction of the cartridge's code images that forms a given data address, and what it does with it.

  data_refs.py ADDR [ADDR ...] [--rom ROM.z64] [--decomp DIR]

For each address (a data word, or a function: its jal / j sites are listed too): the static image, the game image and the two overlays (images.py) are scanned for `lui rX, hi` followed (within the
next 64 instructions, before rX is written again) by an instruction whose base register is rX and whose 16-bit immediate completes the
address: a load (lb/lbu/lh/lhu/lw/lwc1/ld/ldc1...), a store (sb/sh/sw/swc1/sd/sdc1...), or an addiu / ori that forms the address as a
pointer (which a later instruction may store through). Aligned data words equal to the address are listed too. A data word with no store
and no pointer formed is written by no code of the cartridge (DMA aside: the overlay image itself sets its initial value).
The ROM and the decomp checkout's image hashes default to the main checkout (ROOT of images.py), or --rom / --decomp.
"""
import argparse
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import images  # noqa: E402

LOADS = {0x20: 'lb', 0x24: 'lbu', 0x21: 'lh', 0x25: 'lhu', 0x23: 'lw', 0x27: 'lwu', 0x31: 'lwc1', 0x37: 'ld', 0x35: 'ldc1', 0x22: 'lwl', 0x26: 'lwr'}
STORES = {0x28: 'sb', 0x29: 'sh', 0x2B: 'sw', 0x39: 'swc1', 0x3F: 'sd', 0x3D: 'sdc1', 0x2A: 'swl', 0x2E: 'swr'}
PTRS = {0x09: 'addiu', 0x0D: 'ori'}


def writes_rt(op, w):
    """the GPR an instruction writes (rt for I-type ALU / loads / lui, rd for SPECIAL), or None"""
    if op == 0:
        return (w >> 11) & 31
    if op in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F) or op in LOADS and op not in (0x31, 0x35):
        return (w >> 16) & 31
    return None


def scan(img, base, addr):
    hi = (addr + 0x8000) >> 16 & 0xFFFF
    lo = addr & 0xFFFF
    hi_ori = addr >> 16 & 0xFFFF
    out = []
    n = len(img) // 4
    words = struct.unpack('>%dI' % n, img[:n * 4])
    for i, w in enumerate(words):
        if w >> 26 != 0x0F:
            continue
        rx, imm = (w >> 16) & 31, w & 0xFFFF
        if imm not in (hi, hi_ori):
            continue
        for j in range(i + 1, min(n, i + 65)):
            v = words[j]
            op, rs = v >> 26, (v >> 21) & 31
            if rs == rx and (v & 0xFFFF) == lo:
                if op in LOADS and imm == hi:
                    out.append((base + 4 * j, LOADS[op]))
                elif op in STORES and imm == hi:
                    out.append((base + 4 * j, STORES[op]))
                elif op == 0x09 and imm == hi or op == 0x0D and imm == hi_ori:
                    out.append((base + 4 * j, PTRS[op] + ' (pointer)'))
            if writes_rt(op, v) == rx:
                break
    jal, j = 0x0C000000 | ((addr >> 2) & 0x3FFFFFF), 0x08000000 | ((addr >> 2) & 0x3FFFFFF)
    out += [(base + 4 * i, 'jal' if w == jal else 'j') for i, w in enumerate(words) if w in (jal, j)]      # a code address: its call sites
    data = [base + 4 * i for i, w in enumerate(words) if w == addr]
    return out, data


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='+')
    ap.add_argument('--rom')
    ap.add_argument('--decomp')
    a = ap.parse_args()
    if a.rom:
        images.ROM_PATH = Path(a.rom)
    if a.decomp:
        d = Path(a.decomp)
        images.IMAGES = {k: (o, b, d / Path(s).relative_to(images.DECOMP)) for k, (o, b, s) in images.IMAGES.items()}
    ims = images.load_images()
    sets = [('static', ims['rom'][0x1000:], 0x80000400)] + [(k, ims[k], images.IMAGES[k][1]) for k in ('game', 'ovl1', 'ovl2')]
    for s in a.addr:
        addr = int(s, 16)
        print('0x%08X' % addr)
        for name, img, base in sets:
            refs, data = scan(img, base, addr)
            for at, kind in refs:
                print('  %-6s 0x%08X %s' % (name, at, kind))
            for at in data:
                print('  %-6s 0x%08X data word' % (name, at))


if __name__ == '__main__':
    main()
