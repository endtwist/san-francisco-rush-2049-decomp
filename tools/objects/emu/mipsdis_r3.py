#!/usr/bin/env python3
"""Disassemble MIPS (N64, big-endian, R4300) from RAM images.

Usage:
  dis.py gamecode 0x800A1F18 0x800A2400   # from gamecode.bin (base 0x80086A4C)
  dis.py race 0x8034A000 0x8034A200        # from rdram_true_race.bin (8MB at 0x80000000)
"""
import sys
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN

GAMECODE = "/tmp/m64ctl/gamecode.bin"
RACE = "/tmp/m64-objects/full_r3_a_ds.bin"
GAMECODE_BASE = 0x80086A4C
RAM_BASE = 0x80000000

def load(which):
    if which == "gamecode":
        data = open(GAMECODE, "rb").read()
        base = GAMECODE_BASE
    else:
        data = open(RACE, "rb").read()
        base = RAM_BASE
    return data, base

def disasm(which, start, end):
    data, base = load(which)
    off = start - base
    if off < 0 or off >= len(data):
        print(f"start 0x{start:X} out of range for {which} (base 0x{base:X}, size 0x{len(data):X})")
        return
    off_end = min(end - base, len(data))
    code = data[off:off_end]
    md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_BIG_ENDIAN)
    for insn in md.disasm(code, start):
        # Annotate common patterns
        note = ""
        target = ""
        if insn.mnemonic in ("jal", "j") and insn.op_str.startswith("0x"):
            note = f"  # -> 0x{int(insn.op_str, 16):X}"
        print(f"0x{insn.address:08X}:  {insn.bytes.hex()}  {insn.mnemonic:10s} {insn.op_str}{note}")

if __name__ == "__main__":
    which = sys.argv[1]
    start = int(sys.argv[2], 0)
    end = int(sys.argv[3], 0)
    disasm(which, start, end)
