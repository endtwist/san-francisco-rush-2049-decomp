#!/usr/bin/env python3
"""rdis.py START END|+LEN [RAM]  — disassemble resident ROM code from an 8 MB
big-endian RDRAM dump (default: dumps/m64ctl/rdram_race.bin; env DIS_RAM).
Annotates lui/addiu|load|store pairs with the absolute address. Read-only
development aid for the race hand ports (docs/066)."""
import os, sys
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN

HERE = os.path.dirname(os.path.abspath(__file__))
DEF = os.path.join(HERE, "..", "..", "..", "dumps", "m64ctl", "rdram_race.bin")


def main():
    a = int(sys.argv[1], 16)
    e = sys.argv[2]
    b = a + int(e[1:], 16) if e.startswith("+") else int(e, 16)
    ram = sys.argv[3] if len(sys.argv) > 3 else os.environ.get("DIS_RAM", DEF)
    d = open(ram, "rb").read()
    # mupen dumps are word-swapped (little-endian words): detect via the
    # sim step prologue at 0x800E6AF8 (addiu sp,sp,-N = 0x27BDxxxx)
    if d[0xE6AF8:0xE6AFA] != b"\x27\xbd":
        import array
        w = array.array("I", d); w.byteswap(); d = w.tobytes()
    o = a & 0x1FFFFFFF
    md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 + CS_MODE_BIG_ENDIAN)
    hi = {}
    for ins in md.disasm(d[o:o + (b - a)], a):
        ops = ins.op_str
        note = ""
        parts = [x.strip() for x in ops.split(",")]
        if ins.mnemonic == "lui":
            hi[parts[0]] = int(parts[1], 16) << 16
        elif parts and len(parts) >= 2:
            src = None
            if ins.mnemonic in ("addiu", "ori") and len(parts) == 3 and parts[1] in hi:
                imm = int(parts[2], 16) if "0x" in parts[2] else int(parts[2])
                v = (hi[parts[1]] | imm) if ins.mnemonic == "ori" else (hi[parts[1]] + imm)
                note = "  ; =0x%08X" % (v & 0xFFFFFFFF)
            elif "(" in parts[-1]:
                off, reg = parts[-1].rstrip(")").split("(")
                if reg in hi:
                    imm = int(off, 16) if "0x" in off else int(off or "0")
                    note = "  ; =0x%08X" % ((hi[reg] + imm) & 0xFFFFFFFF)
        w = int.from_bytes(d[(ins.address & 0x1FFFFFFF):(ins.address & 0x1FFFFFFF) + 4], "big")
        print("0x%08X: %08x  %-8s %s%s" % (ins.address, w, ins.mnemonic, ops, note))


if __name__ == "__main__":
    main()
