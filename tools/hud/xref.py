#!/usr/bin/env python3
"""Find absolute-address references (lui+imm pairs) in gamecode.bin / ovl blobs.
Usage: xref.py ADDR [ADDR...]   (matches exact address or within +0x40 if --range)
Reads /tmp/m64ctl/gamecode.bin (base 0x80086A4C). Read-only.
"""
import sys, struct
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN
SRC = {"gamecode": ("/tmp/m64ctl/gamecode.bin", 0x80086A4C),
       "ovl1": ("/tmp/m64ctl/ovl1.bin", 0x8038A400),
       "ovl2": ("/tmp/m64ctl/ovl2.bin", 0x8038A400)}
def scan(which, targets, rng):
    path, base = SRC[which]
    data = open(path, "rb").read()
    n = len(data)//4
    words = struct.unpack(">%dI" % n, data[:n*4])
    lui = {}
    out = []
    for i, w in enumerate(words):
        op = w >> 26
        rs = (w >> 21) & 31; rt = (w >> 16) & 31
        imm = w & 0xFFFF; simm = imm - 0x10000 if imm & 0x8000 else imm
        pc = base + i*4
        if op == 0x0F:  # lui
            lui[rt] = (imm << 16, i)
            continue
        if op in (0x09, 0x20,0x21,0x23,0x24,0x25,0x27,0x28,0x29,0x2B,0x31,0x39,0x35,0x3D,0x37,0x3F) and rs in lui and i - lui[rs][1] < 24:
            a = (lui[rs][0] + simm) & 0xFFFFFFFF
            for t in targets:
                if a == t or (rng and t <= a < t + rng):
                    out.append((pc, a, op))
            if op == 0x09 and rt == rs:
                pass
        # clobber
        if op in (0x09, 0x20,0x21,0x23,0x24,0x25,0x0D,0x0C) and rt in lui and not (op==0x09 and rt==rs):
            del lui[rt]
    return out
if __name__ == "__main__":
    args = sys.argv[1:]
    which = "gamecode"; rng = 0
    if args and args[0] in SRC: which = args.pop(0)
    if args and args[0].startswith("--range="): rng = int(args.pop(0)[8:], 0)
    tg = [int(a, 16) for a in args]
    names = {0x23:"lw",0x2B:"sw",0x21:"lh",0x25:"lhu",0x29:"sh",0x20:"lb",0x24:"lbu",0x28:"sb",0x31:"lwc1",0x39:"swc1",0x09:"addiu",0x35:"ldc1",0x3D:"sdc1",0x37:"ld",0x3F:"sd",0x27:"lwu"}
    for pc, a, op in scan(which, tg, rng):
        print(f"0x{pc:08X}  {names.get(op,op):6s} 0x{a:08X}")
