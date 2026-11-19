"""Seeds for trk_poly_segment_test (0x800AD734): boundary cases the 22 sessions do not take. The two rotation callees (mat3_mul_vec3 into
a and b, in the original's frame) are declared with the words they write, so the polygon-frame points a and b are chosen exactly:
b.y == 0 and a.y == 0, a.y == b.y, the crossing exactly on each edge line (c == 0 for the last edge, the second edge and a loop edge),
just inside / outside each of them, flag 0, 1 and -1, and the edge tolerance on both sides. The polygon is a 10 x 10 square of four
vertices (indices 0..3 in a stream of plain 16-bit values), the vertices are in a table whose base word is g_verts. Entry only; the
reference records the result (seed_cases.py); the callee log is declared and checked against what the reference calls."""
import struct
TEMPLATE = {'addr': 0x800AD734, 'sym': b'trk_poly_segment_test', 'ret': 'i', 'sp': 0x8081A000}
MAT3_MUL_VEC3, VEC3_MUL_MAT3 = 0x800A61B0, 0x8009E820
FP = 0x8081A000 - 120               # the original's frame
A, B, REL = FP + 32, FP + 44, FP + 56
P1, P2, OUT, VC, MAT, IDXOUT = 0x8081A100, 0x8081A110, 0x8081A120, 0x8081A130, 0x8081A140, 0x8081A170
POLY, VIDX, VERTS = 0x80300000, 0x80310000, 0x80320000


def f(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


V = [(0.0, 0.0), (10.0, 0.0), (10.0, 10.0), (0.0, 10.0)]     # (x, z) of the four vertices


def edge_near(e, p, rad2):
    """trk_edge_near on (x, z) pairs: 1 when the nearest point of the edge is within the tolerance"""
    ex, ez = e
    px, pz = p
    t = (ez * pz + px * ex) / (ez * ez + ex * ex)
    if t < 0.0:
        ox, oz = 0.0 - px, 0.0 - pz
    elif 1.0 < t:
        ox, oz = ex - px, ez - pz
    else:
        ox, oz = ex * t - px, ez * t - pz
    return 0 if rad2 <= oz * oz + ox * ox else 1


def reaches_end(a, b, flag, rad2, V=V):
    """the tests of the function on the polygon frame points: (number of rotation calls, whether the last one is made)"""
    if a[1] < 0:
        return 1, False
    if b[1] > 0:
        return 2, False
    rel = [b[i] - a[i] for i in range(3)]
    if rel[1] > 0:
        return 2, False
    a = list(a)
    if rel[1] < 0:
        t = a[1] / rel[1]
        a = [a[i] - rel[i] * t for i in range(3)]
    ax, az = a[0], a[2]
    last, v1 = V[-1], V[1]
    for vert, c in ((last, (last[1] - az) * last[0] - (last[0] - ax) * last[1]), (v1, az * v1[0] - ax * v1[1])):
        if c < 0:
            if flag > 0:
                return 2, False
            return 2, bool(edge_near(vert, (ax, az), rad2))
    prev, vert = v1, v1
    for k in range(2, len(V)):
        prev, vert = vert, V[k]
        rel2 = (vert[0] - prev[0], vert[1] - prev[1])
        d = (ax - prev[0], az - prev[1])
        c = d[1] * rel2[0] - d[0] * rel2[1]
        if c < 0:
            if flag > 0:
                return 2, False
            return 2, bool(edge_near(rel2, d, rad2))
    return 2, True


def seed(D, a, b, flag=0, rad2=1.0, org=(0, 0, 0), V=V):
    w = {POLY: 0x00010004, POLY + 4: 0x40000000, POLY + 8: 0, POLY + 12: 0x40000000, POLY + 16: 0, POLY + 20: 0x40000000,
         0x80152568: VIDX, 0x8015201C: VERTS,
         VIDX: 0x00000001, VIDX + 4: 0x00020003,
         VERTS: ((org[0] & 0xFFFF) << 16) | (org[1] & 0xFFFF), VERTS + 4: (org[2] & 0xFFFF) << 16, VERTS + 8: 0x000A0000, VERTS + 12: 0, VERTS + 16: 0x000A0000, VERTS + 20: 0x000A0000,
         VERTS + 24: 0, VERTS + 28: 0x000A0000}
    for i in range(3):                       # the body is the identity (16384 = 1.0) and the origin vertex is (0, 0, 0): a = p1, b = p2
        w[P1 + 4 * i] = f(a[i] + org[i])
        w[P2 + 4 * i] = f(b[i] + org[i])
    if V is not globals()['V']:                # another polygon: its vertices (whole units, vertex 0 the origin) and its index stream
        n = len(V)
        w[POLY] = 0x00010000 | n
        for i in range(n + 1):
            w[VIDX + 4 * (i // 2)] = w.get(VIDX + 4 * (i // 2), 0)
        for i in range(n):
            w[VIDX + 4 * (i // 2)] = (w.get(VIDX + 4 * (i // 2), 0) & ~(0xFFFF << (16 * (1 - i % 2)))) | (i << (16 * (1 - i % 2)))
        for i, (vx, vz) in enumerate(V):
            w[VERTS + 8 * i] = ((vx + org[0]) & 0xFFFF) << 16
            w[VERTS + 8 * i + 4] = ((vz + org[2]) & 0xFFFF) << 16
    ncalls, end = reaches_end(a, b, flag, rad2, V)
    kids = [D.kid(MAT3_MUL_VEC3, [REL, A, MAT], 0, [])]
    if ncalls == 2:
        kids.append(D.kid(MAT3_MUL_VEC3, [REL, B, MAT], 0, []))
    if end:
        kids.append(D.kid(VEC3_MUL_MAT3, [A, OUT, MAT], 0, []))
    return {'args': [P1, P2, OUT, POLY, IDXOUT, flag, VC, MAT, ('f', f(rad2))], 'words': w, 'kids': kids}


def seeds(D):
    out = []
    pts = (-1.0, 0.0, 5.0, 10.0, 11.0)
    for ax in pts:
        for az in pts:
            for ay, by in ((3.0, 0.0), (0.0, 0.0), (0.0, -1.0), (2.0, -2.0)):
                for flag, rad2 in ((0, 1.0), (1, 1.0), (-1, 4.0)):
                    if flag != 0 and (ax, az) not in ((-1.0, 5.0), (0.0, 0.0), (5.0, 5.0), (11.0, 11.0)):
                        continue
                    a = (ax, ay, az)
                    b = (ax, by, az)
                    out.append(seed(D, a, b, flag, rad2))
    # a polygon whose first vertex is not the origin: p1 - origin goes to the rotation, origin is added to the result
    for a, b in (((5.0, 3.0, 5.0), (5.0, 0.0, 5.0)), ((2.0, 2.0, 6.0), (4.0, -2.0, 3.0)), ((5.0, 0.0, 5.0), (5.0, -1.0, 5.0)),
                 ((11.0, 2.0, 5.0), (11.0, -2.0, 5.0)), ((5.0, 1.0, 5.0), (5.0, 0.5, 5.0)), ((5.0, -1.0, 5.0), (5.0, -2.0, 5.0))):
        for org in ((3, 4, 7), (-2, 5, -9)):
            for flag, rad2 in ((0, 1.0), (-1, 4.0)):
                out.append(seed(D, a, b, flag, rad2, org))
    # a skewed convex pentagon and points off the grid: the edge products differ from each other (the square's coincide)
    pent = [(0, 0), (10, 2), (12, 9), (5, 13), (-2, 7)]
    for ax in (-1.5, 0.25, 3.5, 6.75, 9.5, 11.75):
        for az in (0.5, 2.25, 5.5, 8.75, 12.5):
            for ay, by in ((3.0, 0.0), (1.5, -0.5)):
                for flag, rad2 in ((0, 1.0), (-1, 2.25)):
                    out.append(seed(D, (ax, ay, az), (ax + 0.5, by, az - 0.25), flag, rad2, V=pent))
    # a fine grid over and around the pentagon (step 1, off the lattice of its vertices): points just outside an edge are inside the
    # tolerance, so the edge tests end in -1 where the next test would end in 0
    for gx in range(-6, 28):
        for gz in range(-3, 30):
            out.append(seed(D, (gx * 0.5 - 0.25, 3.0, gz * 0.5 - 0.25), (gx * 0.5 - 0.25, -1.0, gz * 0.5 - 0.25), 0, 2.25, V=pent))
    # b above the plane / a below it / the segment pointing up: early exits
    out.append(seed(D, (5.0, 1.0, 5.0), (5.0, 0.5, 5.0)))
    out.append(seed(D, (5.0, -1.0, 5.0), (5.0, -2.0, 5.0)))
    out.append(seed(D, (5.0, 1.0, 5.0), (5.0, 1.0, 5.0)))
    return out
