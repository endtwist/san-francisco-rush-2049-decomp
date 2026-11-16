#!/usr/bin/env python3
"""materialize.py OUTDIR — build the perturbed dumps described by
coverage/1/patches/*.txt into OUTDIR/<name>.bin (de-swapped big-endian 8 MB).
Spec lines:  base <dump path with ${ROOT}>   |  poke32 ADDR VALUE  |  poke8 ADDR VALUE
             |  # comment (the reason for every poke goes here)
The perturbed dump is the same real state with only the listed words changed;
REF (ROM in mipsi) and CAND (port) both start from it."""
import gzip, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
C1 = os.path.abspath(os.path.join(HERE, '..'))
ROOT = os.path.abspath(os.path.join(C1, '../../../../..'))
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
def load(p):
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if not (d[0x400] == 0x3C and d[0x401] == 0x08):
        b = bytearray(d); b[0::4], b[1::4], b[2::4], b[3::4] = d[3::4], d[2::4], d[1::4], d[0::4]; d = bytes(b)
    return bytearray(d)
for f in sorted(os.listdir(os.path.join(C1, 'patches'))):
    if not f.endswith('.txt'): continue
    d = None
    for l in open(os.path.join(C1, 'patches', f)):
        w = l.split('#')[0].split()
        if not w: continue
        if w[0] == 'base': d = load(w[1].replace('${ROOT}', ROOT))
        elif w[0] == 'poke32': struct.pack_into('>I', d, int(w[1], 16) & 0x7FFFFF, int(w[2], 16))
        elif w[0] == 'poke16': struct.pack_into('>H', d, int(w[1], 16) & 0x7FFFFF, int(w[2], 16) & 0xFFFF)
        elif w[0] == 'poke8': d[int(w[1], 16) & 0x7FFFFF] = int(w[2], 16) & 0xFF
    p = os.path.join(out, f[:-4] + '.bin')
    if not (os.path.exists(p) and open(p, 'rb').read() == bytes(d)):
        open(p, 'wb').write(bytes(d))
    print('materialized', p)
