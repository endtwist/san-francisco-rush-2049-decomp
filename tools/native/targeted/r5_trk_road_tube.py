"""Exact-boundary seeds for trk_road_tube (0x800AD128), added to the family of r4_u5/trk_road_tube.py (whose seeds this spec includes, the tool keeps one targeted file per function) for the survivors of its mutation run: the comparisons whose two
sides the random geometry never makes equal. Every segment has its origin at zero and an identity basis (or a basis with a zero y axis), so the position handed in is the
local point itself and every compared float is built exactly:
  * z of the point exactly 0 with a negative segment length (`loc[2] < 0` against `<=`: the clamp takes the length instead of 0),
  * the frame's y axis exactly 0 (`mat[1][1] < 0` against `<=`),
  * the distance to the rim exactly 0.01f (x = 0.01f, y = 0, width 0),
  * the height difference of the two segments exactly 1 and -1, the width difference 1 and -1, each with the other away from 1 and both at 1.
Entry only: the reference (the unconverted port) records the result (seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --dc-tree game --fn 0x800AD128 --spec r5_trk_road_tube.py
"""
import os
import struct
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'r4_u5'))
import lib

TEMPLATE = {'addr': 0x800AD128, 'sym': b'trk_road_tube', 'ret': 'v'}
HDR_WORD = 0x801526F0
SEG_WORD = 0x80152034
HDR = 0x80468000
SEGS = 0x80469000
CAR = lib.CARS
POS, OUTP, OUTM = CAR + 0x40, CAR + 0x4C, CAR + 0x64
IDENT = [1, 0, 0, 0, 1, 0, 0, 0, 1]
F01 = struct.unpack('>f', struct.pack('>f', 0.01))[0]


def one(segs, idx, p, thr, outp=(1.0, 2.0, 3.0)):
    """segs: list of dicts (half, len0, skew0, skew1, basis); p: the position handed in"""
    w = {}
    n = len(segs)
    lib.put(w, HDR_WORD, HDR)
    lib.put(w, HDR, n << 16)
    lib.put(w, SEG_WORD, SEGS)
    for k, s in enumerate(segs):
        a = SEGS + 132 * k
        for j in range(3):
            lib.putf(w, a + 4 * j, s.get('origin', (0.0, 0.0, 0.0))[j])
        for j, v in enumerate(s.get('basis', IDENT)):
            lib.putf(w, a + 12 + 4 * j, v)
        lib.putf(w, a + 84, s['half'])
        lib.putf(w, a + 88, s['len0'])
        lib.putf(w, a + 92, s.get('skew0', 0.0))
        lib.putf(w, a + 96, s['skew1'])
    for j in range(3):
        lib.putf(w, POS + 4 * j, p[j])
        lib.putf(w, OUTP + 4 * j, outp[j])
    for j in range(9):
        lib.putf(w, OUTM + 4 * j, 0.25 * (j + 1) - 1.0)
    return {'args': [0, idx, POS, OUTP, OUTM, ('f', lib.bits(thr))], 'words': w, 'kids': []}


def seeds(D):
    import importlib.util
    sp = importlib.util.spec_from_file_location('r4_trk_road_tube', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'r4_u5', 'trk_road_tube.py'))
    r4 = importlib.util.module_from_spec(sp)
    sp.loader.exec_module(r4)
    out = list(r4.seeds(D))        # the round 4 family first (seed_cases keeps one file per function)
    # z exactly 0 with a negative segment length: the clamp keeps the (negative) length when the compare is `<`
    for skew1 in (-6.0, -1.0, -20.0):
        for yy in (25.0, 28.0):
            for x in (0.0, 2.0, 40.0):
                s = [dict(half=30.0, len0=4.0, skew0=0.5, skew1=skew1), dict(half=30.0, len0=4.0, skew0=0.5, skew1=skew1)]
                out.append(one(s, 0, (x, yy, 0.0), 250.0))
    # z exactly 0, exactly the length, and minus zero, with a positive length
    for z in (0.0, 6.0, -0.0):
        s = [dict(half=30.0, len0=4.0, skew0=0.0, skew1=6.0), dict(half=33.0, len0=5.0, skew0=0.0, skew1=6.0)]
        out.append(one(s, 0, (1.0, 25.0, z), 250.0))
    # the frame's y axis exactly 0
    for basis in ([1, 0, 0, 0, 0, 1, 0, -1, 0], [1, 0, 0, 0, 0, -1, 0, 1, 0], [0, 0, 1, 0, 0, 1, 1, 0, 0]):
        for p in ((0.0, 3.0, 2.0), (30.0, 5.0, 2.0), (0.0, -3.0, 2.0)):
            for thr in (250.0, -1000.0):
                s = [dict(half=30.0, len0=4.0, skew0=0.5, skew1=9.0, basis=basis), dict(half=31.0, len0=5.0, skew0=0.5, skew1=9.0, basis=basis)]
                out.append(one(s, 0, p, thr))
    # the distance to the rim exactly 0.01f: width 0 (both lengths 0), x = +-0.01f, y = height (12.5 - 0 - 2.5 = 10), and the other way round
    for sx in (1.0, -1.0):
        for thr in (250.0, -1000.0):
            s = [dict(half=12.5, len0=0.0, skew0=0.0, skew1=9.0), dict(half=12.5, len0=0.0, skew0=0.0, skew1=9.0)]
            out.append(one(s, 0, (sx * F01, 10.0, 3.0), thr))
    for sy in (1.0, -1.0):
        s = [dict(half=12.5, len0=0.0, skew0=0.0, skew1=9.0), dict(half=12.5, len0=0.0, skew0=0.0, skew1=9.0)]
        out.append(one(s, 0, (0.0, 10.0 + sy * F01, 3.0), 250.0))
    # height difference and width difference exactly +-1 (segment 0: half 20, len 3; segment 1: h1, l1)
    # height2 = ((h1 - l1) - h0) + l0, width2 = l1 - l0
    for (h1, l1) in ((22.0, 4.0), (21.0, 3.0), (24.0, 6.0), (16.0, 3.0), (18.0, 3.0), (19.0, 2.0), (20.0, 3.0), (23.0, 3.0), (22.0, 5.0), (23.0, 6.0),
                     (24.0, 3.0), (20.0, 2.0), (22.0, 1.0), (21.0, 2.0), (23.0, 4.0), (17.0, 3.0)):
        for p in ((8.0, 25.0, 4.0), (-8.0, 15.0, 4.0), (30.0, 20.0, 7.0), (-30.0, 20.0, 7.0), (12.0, 10.0, 1.0)):
            s = [dict(half=20.0, len0=3.0, skew0=0.0, skew1=12.0), dict(half=h1, len0=l1, skew0=0.0, skew1=12.0)]
            out.append(one(s, 0, p, 250.0))
    return out
