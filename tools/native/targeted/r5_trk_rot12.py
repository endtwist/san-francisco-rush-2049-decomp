"""Seeds for trk_rot12 (0x800ACFF8), round 5 U10. No session calls it through the registry (trk_road_tube calls the native function directly). The function rotates rows 1 and 2 of a 3x3 float matrix (row1 = row1 * cos - row2 * sin, row2 = row2 * cos + row1 * sin, column by column).
Entry only: a sine and a cosine (zero, one, minus one, a rotation pair, unrelated values of both signs and magnitudes from 1e-3 to 1e6, and negative zero), the nine floats of
the matrix in a mapped block (arr_8011B5BC) (random distinct values, the identity, zeros, a matrix with equal rows, large and tiny entries) at two frame offsets. No NaN or infinity is
seeded (the sign of a NaN is not defined by the C source). The reference records the result (seed_cases.py)."""
import math
import random
import r5_u10_lib as L
import struct

TEMPLATE = {'addr': 0x800ACFF8, 'sym': b'trk_rot12', 'ret': 'v', 'sp': 0x8081A000}
OUTS = 0x8011B5BC      # arr_8011B5BC (s32 x 3180): a mapped block (a word of the caller's frame is not compared by the harness)


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seeds(D):
    out = []
    rng = random.Random(2)
    pairs = [(0.0, 1.0), (1.0, 0.0), (-1.0, 0.0), (0.0, -1.0), (-0.0, 1.0), (0.0, -0.0), (0.0, 0.0), (1.0, 1.0), (0.5, 0.5), (2.0, -3.0)]
    for a in (0.1, 0.7, 1.9, 3.0, -0.4, -2.5):
        pairs.append((math.sin(a), math.cos(a)))
    for _ in range(30):
        pairs.append((rng.uniform(-3, 3) * 10 ** rng.uniform(-3, 6) / 100, rng.uniform(-3, 3) * 10 ** rng.uniform(-3, 6) / 100))
    mats = [[1, 0, 0, 0, 1, 0, 0, 0, 1], [0.0] * 9, [3, 3, 3, 3, 3, 3, 3, 3, 3], [1e6, -1e6, 1e-3, 5.0, -5.0, 1e-6, 123.5, -77.25, 0.015625]]
    for _ in range(6):
        mats.append([rng.uniform(-10, 10) for _ in range(9)])
    for off in (0x40, 0x7C):
        for s, c in pairs:
            for m in mats:
                w = {OUTS + off + 4 * i: bits(m[i]) for i in range(9)}
                out.append({'args': [('f', bits(s)), ('f', bits(c)), OUTS + off], 'words': w, 'kids': []})
    return L.thin(out, 200)
