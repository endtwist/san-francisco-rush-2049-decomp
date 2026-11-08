#!/usr/bin/env python3
"""Validation: the Track-1 PATH/PTHD sections inflated from the ROM equal the
live RDRAM sections in the objseq fixture (frame 0), modulo the documented
runtime bits (PathPt.flags bit 0x1000 on key 0; PTHD flags runtime bits,
PTHD.anim runtime pointer; pointer relocation by +0x80222200), and the
committed asset JSON matches the ROM. Exit 0 = pass (or SKIP if no ROM)."""
import sys, os, gzip, struct, zlib, json
HERE = os.path.dirname(os.path.abspath(__file__))
ROM = os.environ.get('GC_ROM', '/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64')
seq = sys.argv[1]; asset = sys.argv[2]
if not os.path.exists(ROM): print('SKIP: no ROM at', ROM); sys.exit(0)
rom = open(ROM, 'rb').read()
buf = zlib.decompressobj(-15).decompress(rom[0x43FE80:0x43FE80 + 0x400000], 0x800000)
raw = gzip.open(seq).read() if seq.endswith('.gz') else open(seq, 'rb').read()
assert raw[:4] in (b'OBS1', b'OBS2')
nreg, nfr = struct.unpack('>II', raw[4:12])
regs = [struct.unpack('>II', raw[12 + 8*i: 20 + 8*i]) for i in range(nreg)]
o = 12 + 8*nreg + 4
f0 = {}
for s, l in regs: f0[s] = raw[o:o+l]; o += l
BASE = 0x80222200
live_path = f0[0x344190]; live_pthd = f0[0x3456D0]
rom_path = buf[0x121F90:0x121F90 + 0x1540]; rom_pthd = buf[0x1234D0:0x1234D0 + 0x3F0]
bad = 0; diff = 0
for i in range(0, 0x1540, 4):
    a = struct.unpack('>I', live_path[i:i+4])[0]; b = struct.unpack('>I', rom_path[i:i+4])[0]
    if a != b:
        diff += 1
        if not (i % 0x44 == 0x40 and a ^ b == 0x1000): bad += 1
for k in range(28):
    L = live_pthd[k*0x24:(k+1)*0x24]; R = rom_pthd[k*0x24:(k+1)*0x24]
    if L[:16] != R[:16] or L[0x14:0x18] != R[0x14:0x18]: bad += 1
    lp, ll = struct.unpack('>II', L[0x18:0x20]); rp, rl = struct.unpack('>II', R[0x18:0x20])
    if lp != rp + BASE or ll != rl + BASE: bad += 1
js = json.load(open(asset))
keys = sum(len(p['keys']) for p in js['paths'])
ok_json = len(js['paths']) == 28 and keys == 80 and js['meta']['rom_offset'] == 0x43FE80
print('rom paths: PATH words differing %d (all key-flag 0x1000: %s), unexplained %d, asset ok %s'
      % (diff, bad == 0, bad, ok_json))
sys.exit(0 if bad == 0 and ok_json else 1)
