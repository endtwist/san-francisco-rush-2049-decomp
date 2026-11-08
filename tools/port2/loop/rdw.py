#!/usr/bin/env python3
"""tools/port2/loop/rdw.py ADDR [N] [fmt] — read N words (or floats with fmt=f)
at a KSEG0 address from the race_t1 fixture RDRAM (ROM data is loaded there)."""
import gzip, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
dump = os.environ.get('W2_DUMP', os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz'))
m = gzip.open(dump).read() if dump.endswith('.gz') else open(dump, 'rb').read()
a = int(sys.argv[1], 16) & 0x7FFFFF
n = int(sys.argv[2]) if len(sys.argv) > 2 else 1
fmt = sys.argv[3] if len(sys.argv) > 3 else 'x'
for i in range(n):
    w = m[a + 4 * i:a + 4 * i + 4]
    v = struct.unpack('>I', w)[0]
    print('%08X: %08X %s' % (0x80000000 | (a + 4 * i), v, ('%g' % struct.unpack('>f', w)[0]) if fmt == 'f' else ''))
