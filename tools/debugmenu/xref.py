#!/usr/bin/env python3
"""lui/addiu|load|store xref scanner over main (dump) + ovl1 (ROM-inflated).
usage: xref.py ADDR [ADDR...]   -> every instruction whose lui-pair resolves to ADDR..ADDR+span
env SPAN (default 0x10)."""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dmdis import load_image
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN

def scan(img, ranges, targets, span):
    out = []
    for lo, hi in ranges:
        code = img[lo-0x80000000:hi-0x80000000]
        hiregs = {}
        for k in range(0, len(code), 4):
            ins = struct.unpack('>I', code[k:k+4])[0]
            op = ins >> 26; rs = (ins >> 21) & 31; rt = (ins >> 16) & 31
            imm = ins & 0xffff; simm = imm - 0x10000 if imm & 0x8000 else imm
            pc = lo + k
            if op == 0x0f: hiregs[rt] = (imm << 16, pc); continue
            if op in (0x09, 0x20, 0x21, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2b, 0x31, 0x39, 0x22, 0x26, 0x0d) and rs in hiregs:
                base, lpc = hiregs[rs]
                if pc - lpc > 0x80: continue
                a = (base + (imm if op == 0x0d else simm)) & 0xffffffff
                for t in targets:
                    if t <= a < t + span:
                        out.append((pc, a, op))
    return out

if __name__ == '__main__':
    img = load_image()
    span = int(os.environ.get('SPAN', '0x10'), 16)
    targets = [int(x, 16) for x in sys.argv[1:]]
    ranges = [(0x80000400, 0x80125000), (0x8038A400, 0x8038A400 + 194128)]
    md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_BIG_ENDIAN)
    for pc, a, op in scan(img, ranges, targets, span):
        i = next(md.disasm(bytes(img[pc-0x80000000:pc-0x7ffffffc]), pc))
        print(f"0x{pc:08X} -> 0x{a:08X}  {i.mnemonic} {i.op_str}")
