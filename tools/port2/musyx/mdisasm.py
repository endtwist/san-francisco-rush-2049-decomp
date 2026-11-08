#!/usr/bin/env python3
"""mdisasm.py ADDR|NAME [SIZE] [--dump PATH] — capstone MIPS32 BE disassembly of ROM code
resident in a real RDRAM dump (default gamecore/battle/fixtures/race_t1.bin.gz).
NAME/SIZE are looked up in tools/port2/batches/musyx.txt and tools/port2/musyx/batch_engine.txt."""
import gzip, os, sys, capstone
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
a = sys.argv[1:]
dump = a[a.index('--dump') + 1] if '--dump' in a else os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')
a = [x for i, x in enumerate(a) if x != '--dump' and (i == 0 or a[i - 1] != '--dump')]
size = None
try:
    addr = int(a[0], 16)
except ValueError:
    for l in list(open(os.path.join(ROOT, 'tools/port2/batches/musyx.txt'))) + list(open(os.path.join(HERE, 'batch_engine.txt'))):
        t = l.split()
        if len(t) > 2 and t[1] == a[0]:
            addr, size = int(t[0], 16), int(t[2])
if len(a) > 1:
    size = int(a[1], 0)
d = gzip.open(dump).read() if dump.endswith('.gz') else open(dump, 'rb').read()
if not (d[0x400] == 0x3C and d[0x401] == 0x08):
    b = bytearray(d); b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]; d = bytes(b)
p = addr & 0x1FFFFFFF
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
for ins in md.disasm(d[p:p + (size or 64)], addr):
    print('%08X: %s %s' % (ins.address, ins.mnemonic, ins.op_str))
