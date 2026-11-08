#!/usr/bin/env python3
"""offs.py OFF [ops]  -> list load/store instructions with immediate OFF in main code."""
import sys, struct
from mdis import ram
from xref import fn_of, LO, HI
NAMES = {0x20:'lb',0x21:'lh',0x23:'lw',0x24:'lbu',0x25:'lhu',0x28:'sb',0x29:'sh',0x2B:'sw',0x31:'lwc1',0x39:'swc1'}
off = int(sys.argv[1], 16)
want = set(sys.argv[2].split(',')) if len(sys.argv) > 2 else None
c = ram()[LO & 0x1FFFFFF: HI & 0x1FFFFFF]
for i in range(0, len(c), 4):
    w = struct.unpack_from('>I', c, i)[0]; op = w >> 26
    if op in NAMES and (w & 0xFFFF) == off and (want is None or NAMES[op] in want):
        a = LO + i; f = fn_of(a)
        print('0x%08X %-5s r%d,0x%X(r%d)  in %s' % (a, NAMES[op], (w>>16)&31, off, (w>>21)&31, f and '0x%X(%d)' % (f[0], f[1])))
