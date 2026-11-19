"""Seeds for the float boundaries of the r2-B8 math kernels that the sessions and the perturbation never reach (seed_cases.py; entry only, the reference records the
result). One entry function per kernel (`--entry NAME`):

  seeds_rotate  mat3_rotate_x / _y / _z   skipped when |angle| <= 0.0001: the angle exactly at +-0.0001f, one float step either side, and well inside / outside
  seeds_tilt    mat3_tilt_x / mat3_turn_z the same with the bound 0.001f
  seeds_range   map_range_clamped         input exactly on either bound of the input range (both bound orders), a range of exactly 0.001f and one float step
                                          either side, equal bounds, and values chosen so that the straight line and the clamp differ in the last bit

The matrix is the nine floats at 0x8014A53C (a car's orientation record)."""
import math
import struct

MAT = 0x8014A53C
SINF, COSF = 0x80008730, 0x800088F0
MATRIX = [0.8, -0.6, 0.0125, 0.6, 0.8, -0.3, 0.1, 0.35, 0.9]


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def step(x, n):
    """x moved n float steps up (n > 0) or down"""
    b = fb(x)
    if x >= 0:
        return struct.unpack('<f', struct.pack('<I', b + n))[0]
    return struct.unpack('<f', struct.pack('<I', b - n))[0]


def _angles(t):
    out = []
    for a in (t, -t):
        out += [a, step(a, 1), step(a, -1), step(a, 1000)]
    out += [0.0, t * 0.5, -t * 0.5, t * 8, -t * 8, 0.7, -2.5]
    return out


def _mat_seeds(t):
    words = {MAT + 4 * i: fb(v) for i, v in enumerate(MATRIX)}
    out = []
    for a in _angles(t):
        kids = []
        if a < -t or a > t:       # the call the rotation makes: sinf then cosf (answered here with the true values rounded to float32)
            kids = [_fkid(SINF, a, math.sin(a)), _fkid(COSF, a, math.cos(a))]
        out.append({'args': [('f', fb(a)), MAT], 'words': dict(words), 'kids': kids})
    return out


def _fkid(addr, a, r):
    return {'addr': addr, 'args': [(102, fb(a))], 'ret': (0, 0, fb(r), 0), 'chg': [], 'in': []}


def seeds_rotate(D):
    return _mat_seeds(0.0001)


def seeds_tilt(D):
    return _mat_seeds(0.001)


def seeds_range(D):
    out = []

    def S(i1, i2, x, o1, o2):
        out.append({'args': [('f', fb(i1)), ('f', fb(i2)), ('f', fb(x)), ('f', fb(o1)), ('f', fb(o2))], 'words': {}, 'kids': []})

    vals = [(0.1, 0.7, 3.3, -1.7), (1.37, 2.91, 0.123, 77.7), (-4.2, 9.9, 100.0, 0.3), (0.003, 0.9, -5.5, 13.1), (12.5, 31.0, 0.7, 0.2)]
    for lo, hi, o1, o2 in vals:
        for a, b in ((lo, hi), (hi, lo)):
            for x in (a, b, step(a, 1), step(a, -1), step(b, 1), step(b, -1), (a + b) / 2):
                S(a, b, x, o1, o2)
                S(a, b, x, o2, o1)
    t = struct.unpack('<f', struct.pack('<I', 0x3A83126F))[0]       # 0.001f
    for d in (t, step(t, 1), step(t, -1), 0.0):
        S(0.0, d, d * 0.5, 2.0, 6.0)
        S(d, 0.0, d * 0.5, 2.0, 6.0)
        S(5.0, 5.0 + d, 5.0 + d * 0.5, 1.0, 3.0)
        S(5.0 + d, 5.0, 5.0 + d * 0.25, 1.0, 3.0)
    S(1.0, 1.0, 1.0, 4.0, 8.0)
    S(1.0, 1.0, 0.5, 4.0, 8.0)
    S(1.0, 1.0, 1.5, 4.0, 8.0)
    return out
