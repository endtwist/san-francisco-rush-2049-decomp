"""Seeds for trk_road_tube (0x800AD128): no session reaches a tube segment. The road header (0x801526F0 -> u16 segment count), the segment table
(word 0x80152034 -> 132-byte segments: origin +0, basis +12, half width +84, length coefficient +88, skews +92 / +96) and the car-record
words the three vectors live in (position at +0x40, the output position at +0x4C, the output frame at +0x64: mapped members, so a write
shows). Families: the frame flipped or not (basis row 1 y negative), a point inside the tube width (above and below the axis), outside it on
either side, almost on the rim (distance below 0.01), the threshold above and below the height (the frame turns or not), segment
differences above and below 1 (the extra turns), the last segment (wraps to the first), the limit exactly at the height. Entry only: the
reference records the result (seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --dc-tree game --fn 0x800AD128 --spec trk_road_tube.py
"""
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib

TEMPLATE = {'addr': 0x800AD128, 'sym': b'trk_road_tube', 'ret': 'v'}
HDR_WORD = 0x801526F0
SEG_WORD = 0x80152034
HDR = 0x80468000
SEGS = 0x80469000
CAR = lib.CARS
POS, OUTP, OUTM = CAR + 0x40, CAR + 0x4C, CAR + 0x64


def seg(w, k, rng, len0, half, skew0, skew1, flip, rot):
    a = SEGS + 132 * k
    for j in range(3):
        lib.putf(w, a + 4 * j, rng.uniform(-50, 50))
    basis = [1, 0, 0, 0, 1, 0, 0, 0, 1] if not rot else [0, 0, 1, 0, 1, 0, -1, 0, 0]
    if flip:
        basis[4] = -1.0
    for j, v in enumerate(basis):
        lib.putf(w, a + 12 + 4 * j, v)
    lib.putf(w, a + 84, half)
    lib.putf(w, a + 88, len0)
    lib.putf(w, a + 92, skew0)
    lib.putf(w, a + 96, skew1)
    return a


def seeds(D):
    out = []
    n = 0
    for nseg in (2, 3):
        for idx in (0, nseg - 1):
            for flip in (0, 1):
                for rot in (0, 1):
                    for fam in ('in_above', 'in_below', 'left', 'right', 'rim', 'rim_exact', 'far', 'zneg', 'zbeyond'):
                        for dlen, dhalf in ((0.0, 0.0), (2.5, 0.0), (0.0, 4.0), (-3.0, 2.0)):
                            for thr in (250.0, -1000.0):
                                n += 1
                                rng = random.Random(n)
                                w = {}
                                len0 = rng.uniform(1, 9)
                                half = rng.uniform(10, 30)
                                skew0 = rng.uniform(-2, 2)
                                skew1 = rng.uniform(5, 40)
                                lib.put(w, HDR_WORD, HDR)
                                lib.put(w, HDR, nseg << 16)
                                lib.put(w, SEG_WORD, SEGS)
                                s0 = seg(w, 0, rng, len0, half, skew0, skew1, flip, rot)
                                for k in range(1, nseg):
                                    seg(w, k, rng, len0 + dlen if k == 1 else len0, half + dhalf, skew0, skew1, flip, rot)
                                a = SEGS + 132 * idx
                                # local point in the segment frame: identity-ish basis, so the local point is about position - origin
                                width = len0
                                height = half - len0 - 2.5
                                if fam == 'in_above':
                                    lx, ly = -skew0 + 0.0, height + 1.5
                                elif fam == 'in_below':
                                    lx, ly = -skew0 + 0.5, height - 1.5
                                elif fam == 'left':
                                    lx, ly = -skew0 - width - 3.0, height + 2.0
                                elif fam == 'right':
                                    lx, ly = -skew0 + width + 3.0, height - 2.0
                                elif fam == 'rim':
                                    lx, ly = -skew0 + width + 0.004, height
                                elif fam == 'rim_exact':
                                    lx, ly = -skew0 + width, height
                                elif fam == 'far':
                                    lx, ly = -skew0 + width + 60.0, height + 60.0
                                else:
                                    lx, ly = rng.uniform(-8, 8), rng.uniform(-8, 8)
                                lz = {'zneg': -4.0, 'zbeyond': skew1 + 5.0}.get(fam, rng.uniform(0, skew1))
                                # position = origin + basis^T-ish: the original multiplies the difference by the basis rows; with identity (or the
                                # rotation) the local point comes back from a position chosen by the same product
                                ox = [None] * 3
                                import struct
                                ov = [struct.unpack('>f', struct.pack('>I', w[a + 4 * j]))[0] for j in range(3)]
                                if rot:       # loc = (d2, d1, -d0)
                                    d = [-lz, ly, lx]
                                else:
                                    d = [lx, ly, lz]
                                if flip:
                                    d[1] = -d[1]
                                p = [ov[j] + d[j] for j in range(3)]
                                for j in range(3):
                                    lib.putf(w, POS + 4 * j, p[j])
                                    lib.putf(w, OUTP + 4 * j, rng.uniform(-5, 5))
                                for j in range(9):
                                    lib.putf(w, OUTM + 4 * j, rng.uniform(-1, 1))
                                out.append({'args': [0, idx, POS, OUTP, OUTM, ('f', lib.bits(thr))], 'words': w, 'kids': []})
    return out
