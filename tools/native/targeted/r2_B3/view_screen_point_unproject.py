"""Seeds for view_screen_point_unproject (0x800A6094): a screen point (two s16 in a word of the caller's frame) of view descriptor `view`
(72 bytes at 0x8017A510: x scale +0x1C, y scale +0x20, projection factors +0x24 / +0x28, centre +0x2C / +0x30) becomes the point
((sx - centre_x) * depth / (xscale * w), (centre_y - sy) * depth / (yscale * h), depth), mirrored in x by the byte at 0x80140A04 and in x and
y by the byte at 0x80151AD8, rotated by vec3_mul_mat3 (declared as the one callee call, answering a fixed vector through the frame words) and
offset by the camera position (+0x18 of the camera record) into `out`. The sessions' screen points sit at the centre or the depth is 0, so
the products and differences of the numerators are never told apart. The seeds use non-zero numerators and depths, both mirrors, and
different answers of the rotation. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800A6094, 'sym': b'', 'ret': 'v', 'sp': 0x8081A540}
DESC = 0x8017A510
CAM = 0x80150B70
OUT = 0x80395C28
SCREEN = 0x8081A53C
MIRROR_B = 0x80140A04
MIRROR_A = 0x80151AD8
VEC3_MUL_MAT3 = 0x8009E820
POINT, WORLD = 0x8081A534, 0x8081A528


def f32(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def r32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def seeds(D):
    out = []
    descs = [(0.5, 0.4, 1.2, 1.1, 160.0, 120.0), (0.25, 0.75, 0.9, 1.5, 80.0, 60.0)]
    shots = [(300, 50), (10, 230), (160, 120), (161, 119), (-5, 7)]
    worlds = [(1.5, -2.0, 3.25), (-0.5, 0.125, 8.0)]
    cam_pos = [(10.0, -20.0, 30.0), (0.0, 0.5, -4.0)]
    n = 0
    for view in (0, 1):
        for di, d in enumerate(descs):
            for (sx, sy) in shots:
                for depth in (2.0, 5.5, 0.0):
                    for mb in (0, 1):
                        for ma in (0, 1):
                            n += 1
                            wv = worlds[n % 2]
                            cp = cam_pos[(n // 2) % 2]
                            base = DESC + 72 * view
                            words = {base + 0x1C: f32(d[0]), base + 0x20: f32(d[1]), base + 0x24: f32(d[2]), base + 0x28: f32(d[3]),
                                     base + 0x2C: f32(d[4]), base + 0x30: f32(d[5]),
                                     SCREEN: ((sx & 0xFFFF) << 16) | (sy & 0xFFFF),
                                     MIRROR_B: mb << 24, MIRROR_A: ma << 24,
                                     CAM + 0x18: f32(cp[0]), CAM + 0x1C: f32(cp[1]), CAM + 0x20: f32(cp[2])}
                            # the point the function hands to the rotation (the callee reads these three frame words)
                            q = [r32(v) for v in d]
                            dp = r32(depth)
                            px = r32(r32(r32(sx - q[4]) * dp) / r32(q[0] * q[2]))
                            py = r32(r32(r32(q[5] - sy) * dp) / r32(q[1] * q[3]))
                            if mb:
                                px = -px
                            if ma:
                                px, py = -px, -py
                            kid = D.kid(VEC3_MUL_MAT3, [POINT, WORLD, CAM], 0,
                                        [(WORLD, f32(wv[0])), (WORLD + 4, f32(wv[1])), (WORLD + 8, f32(wv[2]))])
                            kid['in'] = [(POINT & 0x1FFFFFFF, f32(px)), ((POINT + 4) & 0x1FFFFFFF, f32(py)),
                                         ((POINT + 8) & 0x1FFFFFFF, f32(depth))]
                            kids = [kid]
                            out.append({'args': [view, SCREEN, CAM, ('f', f32(depth)), OUT], 'words': words, 'kids': kids})
    return out
