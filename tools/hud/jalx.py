#!/usr/bin/env python3
"""List jal call sites to given targets in gamecode/ovl blobs. Read-only."""
import sys, struct
SRC = {"gamecode": ("/tmp/m64ctl/gamecode.bin", 0x80086A4C),
       "ovl1": ("/tmp/m64ctl/ovl1.bin", 0x8038A400), "ovl2": ("/tmp/m64ctl/ovl2.bin", 0x8038A400)}
tg = set(int(a,16) for a in sys.argv[1:])
for which,(p,base) in SRC.items():
    d = open(p,"rb").read(); n=len(d)//4
    for i,w in enumerate(struct.unpack(">%dI"%n, d[:n*4])):
        if w>>26 == 3:
            t = 0x80000000 | ((w & 0x3FFFFFF)<<2)
            if t in tg: print(f"{which} 0x{base+i*4:08X} jal 0x{t:08X}")
        # also look for the target as a data word (function pointer)
        if w in tg: print(f"{which} 0x{base+i*4:08X} .word 0x{w:08X}")
