"""Seeds for mat3_rows_rotate_y (0x8009EB10): rotates the three rows of a 3x3 matrix about the y axis unless the angle lies within 0.001 of
zero (the tests are `angle < -0.001f` and `angle > 0.001f`). The sessions never hit the two limits or a value just outside them. The seeds
use the angles -0.001f, +0.001f (nothing happens), the next floats beyond them (rotation, with sinf and cosf declared as the two callee calls
with their true values), 0, +-0.5 and +-3.1, and three rows of mixed floats (the first matrix is the one a session recorded). Entry only; the
reference records the result (seed_cases.py)."""
import math
import struct

TEMPLATE = {'addr': 0x8009EB10, 'sym': b'', 'ret': 'v'}
ROWS = 0x803BAC30
SINF, COSF = 0x80008730, 0x800088F0
KIND_F = 102


def f32(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def bits_f(b):
    return struct.unpack('>f', struct.pack('>I', b))[0]


def next_f(b, up):
    return b + 1 if up else b - 1


def seeds(D):
    out = []
    lim = f32(0.001)
    angles = [f32(-0.001) | 0, lim, next_f(lim, True), next_f(f32(-0.001), True), 0, f32(0.5), f32(-0.5), f32(3.1), f32(-3.1), 0x80000000]
    mats = [
        [0x3F7EB852, 0, 0, 0, 0x3F800000, 0, 0, 0, 0x3F800000],
        [0x3F800000, 0x40000000, 0xC0400000, 0x40800000, 0x3F000000, 0xBF800000, 0x41200000, 0x3E800000, 0x40400000],
        [0, 0x3F800000, 0, 0xBF800000, 0, 0, 0, 0, 0x3F800000],
    ]
    for a in angles:
        for m in mats:
            words = {ROWS + 4 * k: m[k] for k in range(9)}
            kids = []
            ang = bits_f(a)
            if ang < bits_f(f32(-0.001)) or ang > bits_f(lim):
                s, c = math.sin(ang), math.cos(ang)
                kids = [{'addr': SINF, 'args': [(KIND_F, a)], 'ret': (0, 0, f32(s), 0), 'chg': [], 'in': []},
                        {'addr': COSF, 'args': [(KIND_F, a)], 'ret': (0, 0, f32(c), 0), 'chg': [], 'in': []}]
            out.append({'args': [('f', a), ROWS], 'words': words, 'kids': kids})
    return out
