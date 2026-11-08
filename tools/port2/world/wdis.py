#!/usr/bin/env python3
"""wdis.py NAME|ADDR [NBYTES] — capstone MIPS32 BE disassembly of a game function
from the race_t1 fixture (code is the cartridge image; jal targets annotated
with tools/port/data/functable.json names, lui/addiu pairs left raw)."""
import capstone, gzip, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
t = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
by = {v['addr']: k for k, v in t.items()}
a = sys.argv[1]
if a in t:
    addr, size = t[a]['addr'], t[a]['size']
else:
    addr = int(a, 16); size = t[by[addr]]['size'] if addr in by else 256
if len(sys.argv) > 2:
    size = int(sys.argv[2], 0)
d = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
code = d[addr & 0x1FFFFFFF:(addr & 0x1FFFFFFF) + size]
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 | capstone.CS_MODE_BIG_ENDIAN)
for i in md.disasm(code, addr):
    ann = ''
    if i.mnemonic in ('jal', 'j'):
        tg = int(i.op_str, 16)
        ann = '   ; ' + by.get(tg, '')
    print('%08X: %-8s %s%s' % (i.address, i.mnemonic, i.op_str, ann))
