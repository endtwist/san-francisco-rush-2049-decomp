#!/usr/bin/env python3
"""hit_scan.py <dir> — per-frame battle fields of a capture_hit.sh trace:
health / last hit / weapon / ammo of P1, P2, the score matrix 0x80149428 and
the active projectile list head; marks frames where a field changes."""
import sys, os, struct, glob
class Mem:
    """big-endian view of a dump; mupen dumps are word-swapped (byte a at a^3)"""
    def __init__(self, p):
        self.d = open(p, 'rb').read()
        self.sw = self.d[0x38A400:0x38A404] != bytes.fromhex('03e00008')
    def __getitem__(self, s):
        if not self.sw: return self.d[s]
        return bytes(self.d[i ^ 3] for i in range(s.start, s.stop))
def load(p): return Mem(p)
def fields(d):
    out = []
    for p in range(2):
        pl = 0x152818 + p * 0x3B8
        out += [struct.unpack('>h', d[pl+0x386:pl+0x388])[0], struct.unpack('>h', d[pl+0x388:pl+0x38A])[0],
                struct.unpack('>b', d[pl+0x384:pl+0x385])[0], struct.unpack('>b', d[pl+0x385:pl+0x386])[0]]
    out.append(d[0x149428:0x149438].hex())
    out.append(struct.unpack('>I', d[0x39A530:0x39A534])[0])
    out.append(struct.unpack('>I', d[0x2EB90:0x2EB94])[0])
    return out
prev = None
for f in sorted(glob.glob(os.path.join(sys.argv[1], 'h_*.bin'))):
    v = fields(load(f))
    mark = '' if prev is None else ' '.join(str(i) for i in range(len(v)) if v[i] != prev[i] and i != len(v)-1)
    print(os.path.basename(f), 'P1 hp %4d hit %4d w %2d a %2d | P2 hp %4d hit %4d w %2d a %2d | score %s | wrec %08x | t %08x' % tuple(v), ('  <- ' + mark) if mark else '')
    prev = v
