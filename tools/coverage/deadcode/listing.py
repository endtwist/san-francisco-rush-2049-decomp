#!/usr/bin/env python3
"""listing.py IMAGE:ADDR [FROM TO] - capstone listing of one function (or a pc window) from the
cartridge images, with jal targets and lui-pair constants named (references/hidden-and-cut-content.md helper)."""
import sys
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import capstone  # noqa: E402
import graph as G  # noqa: E402
import classify as C  # noqa: E402


def main():
    img, a = sys.argv[1].split(":")
    a = int(a, 16)
    fns = {(f["image"], f["addr"]): f for f in G.load_functions()}
    f = fns.get((img, a))
    lo, hi = (a, f["end"]) if f else (a, a + 0x100)
    if len(sys.argv) > 3:
        lo, hi = int(sys.argv[2], 16), int(sys.argv[3], 16)
    names = C.load_names()
    for (i2, ad), ff in fns.items():
        names.setdefault(("fn", ad), ff["name"])
    imgs = G.B.load_images()
    b = G.image_bytes(imgs, img, lo, hi)
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 | capstone.CS_MODE_BIG_ENDIAN)
    for ins in md.disasm(b, lo):
        extra = ""
        if ins.mnemonic in ("jal", "j"):
            t = int(ins.op_str, 16)
            extra = names.get(("fn", t), "")
        print("%08X: %-8s %-30s %s" % (ins.address, ins.mnemonic, ins.op_str, extra))


if __name__ == "__main__":
    main()
