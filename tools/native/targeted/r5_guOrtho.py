"""Seeds for guOrtho (0x80008BB4): no session calls it. Arguments: the output Mtx (16 words), left, right, bottom, top, near, far and the scale
(floats). The function builds the orthographic projection in floats (the frame of the original is a local matrix; guMtxIdentF and guMtxF2L are called
directly by the converted file, `dc-direct`), multiplies every element by the scale and converts to 16.16 fixed point. No branch. The seeds take
symmetric and asymmetric volumes, every argument distinct (a swapped pair of arguments shows), negative and unit scales, zero scale, volumes with
near > far and right < left (negative diagonal entries), and values whose scaled elements sit near the fixed point limits (+-32767.99). A volume
with right == left (or top == bottom, far == near) gives an infinite element and the reference stops on the float to integer conversion: outside the
domain, not seeded. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x80008BB4, 'sym': b'runtime/shims/gen/guOrtho.c', 'ret': 'v', 'sp': 0x8081A000}
BASE = 0x80300000


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seeds(D):
    out = []
    vols = [
        (-1.0, 1.0, -1.0, 1.0, -1.0, 1.0, 1.0),
        (0.0, 320.0, 0.0, 240.0, -1.0, 1.0, 1.0),
        (0.0, 320.0, 240.0, 0.0, -1.0, 1.0, 1.0),
        (-160.0, 160.0, -120.0, 120.0, 10.0, 1000.0, 1.0),
        (-160.0, 160.0, -120.0, 120.0, 10.0, 1000.0, 0.5),
        (-160.0, 160.0, -120.0, 120.0, 10.0, 1000.0, -2.0),
        (-160.0, 160.0, -120.0, 120.0, 10.0, 1000.0, 0.0),
        (-160.0, 160.0, -120.0, 120.0, 10.0, 1000.0, 65536.0),
        (1.0, 7.0, 2.0, 11.0, 3.0, 13.0, 1.0),
        (7.0, 1.0, 11.0, 2.0, 13.0, 3.0, 1.0),
        (-3.5, 2.25, -7.75, 0.5, 0.125, 99.0, 1.5),
        (100.0, 200.0, 300.0, 400.0, 500.0, 600.0, 0.001),
        (-1e4, 1e4, -1e4, 1e4, -1e4, 1e4, 1.0),
        (-0.001, 0.001, -0.002, 0.002, 0.5, 2.5, 100.0),
        (-30000.0, 30000.0, -20000.0, 20000.0, 1.0, 60000.0, 0.5),
        (5.0, 5.0 + 1e-3, 6.0, 6.0 + 1e-3, 1.0, 1.0 + 1e-3, 1.0),
        (-1.0, 1.0, -1.0, 1.0, -1.0, 1.0, 32767.0),
        (-1.0, 1.0, -1.0, 1.0, 1.0, -1.0, 1.0),
        (0.0, 640.0, 0.0, 480.0, 0.0, 1.0, 0.25),
        (-640.0, 0.0, -480.0, 0.0, 0.5, 2.0, 1.0),
    ]
    for k, v in enumerate(vols):
        for off in (0x0, 0x44 if k % 2 else 0x84):
            a = BASE + off
            words = {a + 4 * i: (0xCAFE0000 + i + k) & 0xFFFFFFFF for i in range(16)}
            words[a - 4] = 0xA5A5A5A5
            words[a + 64] = 0x5A5A5A5A
            out.append({'args': [a] + [('f', fb(x)) for x in v], 'words': words})
    return out
