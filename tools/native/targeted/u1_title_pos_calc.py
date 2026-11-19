"""Seeds for title_pos_calc (0x800A6244): the projection of a UI point through screen record idx (0..3), with the camera position gfx
+0x24..+0x2C and the node all different and nonzero (the sessions' gfx positions are mostly zero, so a sign flip of the y or z
subtraction survived), a non-identity matrix, the depth clamp at 2.5 (below, at, above), the x and y limits (-32768.0 and 32767.0:
below, at and above), cam NULL and set. Entry only; the reference records the result (seed_cases.py). The callee mat3_mul_vec3
(0x800A61B0) is run for real by the reference (dc-inline)."""
import struct

REC = 0x8017A510
LIM_X, LIM_Y = 0x80123BD4, 0x80123BD8
NODE, GFX, XY, CAM = 0x80300000, 0x80300100, 0x80300200, 0x80300300
FRAME = 0x8081A560


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def bf(b):
    return struct.unpack('>f', struct.pack('>I', b))[0]


def seeds(D):
    out = []

    def one(idx, node, pos, m, rec, cam=True, lim=(32767.0, 32767.0)):
        w = {LIM_X: fb(lim[0]), LIM_Y: fb(lim[1]), XY: 0x4F4C4C45}
        for i in range(3):
            w[NODE + 4 * i] = fb(node[i])
            w[GFX + 0x24 + 4 * i] = fb(pos[i])
        for i in range(9):
            w[GFX + 4 * i] = fb(m[i])
        r = REC + idx * 0x48
        for off, v in zip((0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30), rec):
            w[r + off] = fb(v)
        if cam:
            for i in range(3):
                w[CAM + 4 * i] = 0x11111111
        kids = [D.kid(0x800A61B0, [FRAME + 0x3C, FRAME + 0x24, GFX])]
        out.append({'args': [idx, NODE, GFX, CAM if cam else 0, XY], 'words': w, 'kids': kids})

    ident = [1, 0, 0, 0, 1, 0, 0, 0, 1]
    rot = [0.0, 1.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0, 1.0]
    mix = [0.5, 0.25, -0.5, 1.5, -0.75, 0.125, 0.0625, 2.0, 1.25]
    base = (0.5, 0.727272629737854, 320.0, 220.0, 160.0, 110.0)
    for idx in range(4):
        one(idx, (10.0, 20.0, 30.0), (1.0, 2.0, 5.0), ident, base)
    one(0, (10.0, 20.0, 30.0), (1.0, 2.0, 5.0), mix, base)
    one(1, (3.0, -4.0, 7.0), (-2.0, 5.0, 1.0), rot, base, cam=False)
    one(2, (-3.0, 4.0, 7.0), (2.0, -5.0, 1.0), mix, base, cam=False)
    # depth: d.z = 2.5 exactly, one float step below and above, 1.0, large
    zs = [2.5, bf(fb(2.5) - 1), bf(fb(2.5) + 1), 1.0, 0.0, -3.0, 100.0]
    for z in zs:
        one(3, (4.0, 6.0, z + 5.0), (1.0, 2.0, 5.0), ident, base)
    # x limits: p0 = 0 gives x = nearz and y = farz exactly
    for nz in (-32768.0, -32768.5, -40000.0, -32767.0, 32766.0, 32767.0, 32767.5, 40000.0):
        one(0, (1.0, 2.0, 7.5), (1.0, 2.0, 5.0), ident, (0.5, 0.5, 1.0, 1.0, nz, 110.0))
    for fz in (-32768.0, -32768.5, -40000.0, 32767.0, 32767.5, 40000.0, 32766.0):
        one(1, (1.0, 2.0, 7.5), (1.0, 2.0, 5.0), ident, (0.5, 0.5, 1.0, 1.0, 160.0, fz))
    # limits other than 32767: x exactly at the limit
    one(2, (1.0, 2.0, 7.5), (1.0, 2.0, 5.0), ident, (0.5, 0.5, 1.0, 1.0, 100.0, 50.0), lim=(100.0, 50.0))
    one(2, (1.0, 2.0, 7.5), (1.0, 2.0, 5.0), ident, (0.5, 0.5, 1.0, 1.0, 100.5, 50.5), lim=(100.0, 50.0))
    one(2, (1.0, 2.0, 7.5), (1.0, 2.0, 5.0), ident, (0.5, 0.5, 1.0, 1.0, 99.5, 49.5), lim=(100.0, 50.0))
    return out
