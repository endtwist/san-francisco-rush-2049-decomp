"""Seeds for guPerspective (0x80008E50): no session calls it. Arguments: the output Mtx (16 words), the address of the u16 perspNorm result (0: none), fovy
in degrees, aspect, near, far and scale (floats). The function scales fovy to radians with the double at 0x8002D7F0 (pi / 180, a ROM constant, `dc-const`),
calls cosf and sinf of half the angle (the registry calls the converted file keeps; the seeds declare them, answered with the single precision values),
builds the matrix, multiplies by the scale, converts to 16.16 fixed point (guMtxIdentF and guMtxF2L are called directly, `dc-direct`) and, when the pointer is
not 0, stores perspNorm: 65535 when near + far <= 2 (exactly 2, one step above and below), 2 * 65536 / (near + far) truncated otherwise, and 1 where that
truncates to 0 (near + far above 131072, at 131072 exactly and one step either side). The pointer is taken at the upper and the lower halfword of its word
(big endian, the neighbouring halfword must stay). The fields of view cover 0.1 to 179 degrees, aspects below and above 1, near below and above far
(a negative depth entry), several scales including 0 and negative. A fov or depth that makes an element leave the fixed point range (near == far, fov 0 or 180:
a floating point fault of the reference on the conversion) is outside the domain and not seeded. Entry only; the reference records the result (seed_cases.py)."""
import math
import struct

TEMPLATE = {'addr': 0x80008E50, 'sym': b'runtime/shims/gen/guPerspective.c', 'ret': 'v', 'sp': 0x8081A000}
BASE = 0x80300000
SINF, COSF = 0x80008730, 0x800088F0
SCALE_HI, SCALE_LO = 0x8002D7F0, 0x8002D7F4
PI_180 = math.pi / 180.0


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def step(x, n):
    return struct.unpack('>f', struct.pack('>I', (fb(x) + n) & 0xFFFFFFFF))[0]


def fkid(addr, a, r):
    return {'addr': addr, 'args': [(102, fb(a))], 'ret': (0, 0, fb(r), 0), 'chg': [], 'in': []}


def seeds(D):
    out = []
    cases = []
    for fov in (0.1, 1.0, 30.0, 45.0, 60.0, 90.0, 120.0, 150.0, 179.0):
        cases.append((fov, 1.0, 10.0, 1000.0, 1.0))
    for asp in (0.25, 0.75, 1.0, 1.3333334, 1.7777778, 4.0):
        cases.append((60.0, asp, 1.0, 100.0, 1.0))
    for near, far in ((0.5, 1.5), (0.5, step(1.5, 1)), (0.5, step(1.5, -1)), (1.0, 1.0001), (1.0, 2.0), (0.1, 0.2), (3.0, 1.0), (100.0, 10.0),
                      (65536.0, 65536.0 + 100.0), (131072.0 - 5.0, 5.0 + 1.0), (131072.0, 1.0), (60000.0, 71073.0), (100000.0, 100000.0), (500.0, 500000.0),
                      (2.0, 4.0), (0.001, 1.9), (1.0, 4096.0), (16.0, 4000.0), (5.0, 7.0)):
        cases.append((45.0, 1.0, near, far, 1.0))
    for sc in (0.0, 0.5, -1.0, 2.0, 0.001, 8192.0, -0.25):
        cases.append((70.0, 1.5, 4.0, 200.0, sc))
    for k, (fov, asp, near, far, sc) in enumerate(cases):
        fovf = f32(fov)
        half = f32(f32(fovf * PI_180) / 2.0)
        c, s = f32(math.cos(half)), f32(math.sin(half))
        kids = [fkid(COSF, half, c), fkid(SINF, half, s)]
        for pn in (0, BASE + 0x300, BASE + 0x302):
            if pn and (k % 3 == 1):
                continue
            a = BASE + (0x44 if k % 2 else 0)
            words = {a + 4 * i: (0xCAFE0000 + i + k) & 0xFFFFFFFF for i in range(16)}
            words[a - 4] = 0xA5A5A5A5
            words[a + 64] = 0x5A5A5A5A
            words[SCALE_HI] = 0x3F91DF46
            words[SCALE_LO] = 0xA2529D39
            if pn:
                words[BASE + 0x300] = 0x12345678
            out.append({'args': [a, pn, ('f', fb(fov)), ('f', fb(asp)), ('f', fb(near)), ('f', fb(far)), ('f', fb(sc))], 'words': words, 'kids': kids})
    return out
