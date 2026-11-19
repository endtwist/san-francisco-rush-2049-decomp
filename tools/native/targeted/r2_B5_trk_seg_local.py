"""Seeds for trk_seg_local (0x800ACB74), which no recorded session calls on its own (fPathInterp holds a private copy): out = (position -
origin) as a row against the three rows of the basis. Arguments: origin, basis, position, out. All four are f32 words of the car records at
0x8014A250 (mapped members, so a write shows): origin = F (+0x10), basis = the nine TIREFORCE words (+0x64), position = V (+0x40), out = W
(+0x4C). The operands that share an address with out (out == position, out == origin, out == basis) are the cases the original forms the
difference for first. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800ACB74, 'sym': b'', 'ret': 'v'}

CAR = 0x8014A250
ORIGIN = CAR + 0x10
BASIS = CAR + 0x64
POS = CAR + 0x40
OUT = CAR + 0x4C


def bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def words(base, vals):
    return {base + 4 * i: bits(v) for i, v in enumerate(vals)}


def seeds(D):
    out = []
    rows = (
        ([0.0, 0.0, 0.0], [1, 0, 0, 0, 1, 0, 0, 0, 1], [1.0, 2.0, 3.0]),
        ([10.0, -20.0, 30.0], [0.0, 1, 0, 1, 0, 0, 0, 0, 1], [11.5, -19.25, 33.0]),
        ([1.5, 2.5, -3.5], [0.6, 0.0, -0.8, 0.0, 1.0, 0.0, 0.8, 0.0, 0.6], [100.0, 50.0, -75.0]),
        ([-1000.0, 2000.0, 0.125], [0.25, 0.5, 0.75, -0.25, -0.5, -0.75, 1.5, -2.5, 3.5], [-999.0, 1990.0, 7.75]),
        ([1e20, -1e20, 0.0], [1e10, 1e10, 1e10, 1e-10, 1e-10, 1e-10, 3.0, 2.0, 1.0], [-1e20, 1e20, 5.0]),
        ([0.1, 0.2, 0.3], [0.7, 0.1, 0.2, 0.3, 0.3, 0.4, 0.05, 0.9, 0.05], [0.4, 0.5, 0.6]),
    )
    for o, b, p in rows:
        w = {}
        w.update(words(ORIGIN, o))
        w.update(words(BASIS, b))
        w.update(words(POS, p))
        w.update(words(OUT, [7.0, 8.0, 9.0]))
        out.append({'args': [ORIGIN, BASIS, POS, OUT], 'words': dict(w), 'kids': []})
        # out is the position, the origin or (the first three words of) the basis
        for alias in (POS, ORIGIN, BASIS):
            out.append({'args': [ORIGIN, BASIS, POS, alias], 'words': dict(w), 'kids': []})
        # position equal to the origin: the difference is zero
        w2 = dict(w)
        w2.update(words(POS, o))
        out.append({'args': [ORIGIN, BASIS, POS, OUT], 'words': w2, 'kids': []})
    return out
