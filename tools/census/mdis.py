#!/usr/bin/env python3
"""dis.py ADDR [N] [ovl] : capstone MIPS disassembly of the ROM-derived image."""
import sys, capstone
sys.path.insert(0, __import__('os').path.dirname(__file__))
import romimg
a = int(sys.argv[1], 16); n = int(sys.argv[2]) if len(sys.argv) > 2 else 64
img = romimg.Image(overlay=sys.argv[3] if len(sys.argv) > 3 else None)
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
code = img.read(a, n * 4)
for i in md.disasm(code, a):
    print('%08X: %08X  %s %s' % (i.address, romimg.be32(code, i.address - a), i.mnemonic, i.op_str))
