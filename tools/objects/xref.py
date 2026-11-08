#!/usr/bin/env python3
"""Find code that forms an address in [lo,hi) via lui + (addiu|load|store)
in a RDRAM image's main segment. Usage: xref.py <dump> lo hi [codelo codehi]"""
import sys, struct, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdram import Ram
r = Ram(sys.argv[1]); lo = int(sys.argv[2], 16); hi = int(sys.argv[3], 16)
clo = int(sys.argv[4], 16) if len(sys.argv) > 4 else 0x80086A50
chi = int(sys.argv[5], 16) if len(sys.argv) > 5 else 0x80110000
def s16(x): return x - 0x10000 if x & 0x8000 else x
for a in range(clo, chi, 4):
    w = r.u32(a)
    if w >> 26 != 0x0F: continue          # lui
    rt = (w >> 16) & 31; hi16 = w & 0xFFFF
    for k in range(1, 12):
        w2 = r.u32(a + 4 * k); op = w2 >> 26; rs = (w2 >> 21) & 31
        if rs == rt and op in (0x09, 0x23, 0x2B, 0x21, 0x25, 0x20, 0x24, 0x29, 0x28, 0x31, 0x39, 0x0D):
            t = ((hi16 << 16) + s16(w2 & 0xFFFF)) & 0xFFFFFFFF
            if op == 0x0D: t = (hi16 << 16) | (w2 & 0xFFFF)
            if lo <= t < hi: print('%08X lui/%02x -> %08X (at %08X)' % (a, op, t, a + 4 * k))
        if ((w2 >> 16) & 31) == rt and op in (0x0F,): break
