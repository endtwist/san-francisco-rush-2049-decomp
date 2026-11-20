"""Seeds for object_box_car_collide (0x8010C02C): the sessions call it 9 times of 22 and almost always stop at the radius test, so the corner loop
(four corner points carried into the box frame, tested against the six limits, the first corner inside calls car_object_collide) is not reached.
A seed states the car (collidable byte +2026, radius +1620, position +1940, with the slot in the frame cell the second argument points at), the object
(the body index byte at +101), the body table behind 0x80150F38 (64-byte bodies: shape record +0, position +40) and the box record (limits +0 xmin,
+4 xmax, +8 zmax, +12 zmin, +16 ymax, +20 ymin, radius +24). The callee log is written from the C: for each corner vec3_mul_mat3 (the corner in the car
frame, answered with the vector the seed picks), then mat3_mul_vec3 (the corner in the box frame, answered with a point the seed picks relative to
the limits: inside, on each limit, just outside each limit), and car_object_collide for the first corner inside. The centre distance is built from
dyadic numbers, exactly at the radius sum, below and above it. Entry only; the reference records the result. A seed whose declared calls do not match
what the reference does is dropped by the harness."""
import struct

TEMPLATE = {'addr': 0x8010C02C, 'sym': b'object_box_car_collide', 'ret': 'i', 'sp': 0x8081A630}

SP = 0x8081A630
FRAME = (SP - 40) & ~7                 # the original's frame: offset +0, corner +12, box-frame point +24
CARS_BASE = 0x8014A250
TABLE_PTR = 0x80150F38
TABLE = 0x80276B00
OBJ0 = 0x8014D280
RECS = (0x80118C90, 0x80118C70)
CAR_COLLIDE, VEC_MUL_MAT, MAT_MUL_VEC = 0x800FD9F8, 0x8009E820, 0x800A61B0
M32 = 0xFFFFFFFF


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def put_byte(words, addr, val):
    w = addr & ~3
    sh = 24 - 8 * (addr & 3)
    words[w] = (words.get(w, 0) & ~(0xFF << sh)) | ((val & 0xFF) << sh)


# box limits of a record: xmin, xmax, zmax, zmin, ymax, ymin, radius
XMIN, XMAX, ZMAX, ZMIN, YMAX, YMIN, RAD = -4.0, 4.0, 6.0, -6.0, 3.0, -3.0, 8.0
# where a box-frame point lies relative to the limits (x, y, z)
KINDS = {
    'center': (0.0, 0.0, 0.0),
    'x_on_max': (XMAX, 0.5, 1.0), 'x_on_min': (XMIN, -0.5, -1.0),
    'y_on_max': (1.0, YMAX, 2.0), 'y_on_min': (-1.0, YMIN, -2.0),
    'z_on_max': (2.0, 1.0, ZMAX), 'z_on_min': (-2.0, -1.0, ZMIN),
    'corner_max': (XMAX, YMAX, ZMAX), 'corner_min': (XMIN, YMIN, ZMIN),
}
MISSES = {
    'x_above': (XMAX + 0.25, 0.0, 0.0), 'x_below': (XMIN - 0.25, 0.0, 0.0),
    'y_above': (0.0, YMAX + 0.25, 0.0), 'y_below': (0.0, YMIN - 0.25, 0.0),
    'z_above': (0.0, 0.0, ZMAX + 0.25), 'z_below': (0.0, 0.0, ZMIN - 0.25),
    'x_above_y_above': (XMAX + 1.0, YMAX + 1.0, 0.0), 'y_below_z_above': (0.0, YMIN - 1.0, ZMAX + 1.0),
    'all_out': (XMAX + 1.0, YMAX + 1.0, ZMAX + 1.0), 'x_ok_y_ok_z_below': (3.5, 2.5, ZMIN - 0.5),
}
HITS = list(KINDS)
MISS = list(MISSES)


def seeds(D):
    out = []
    n = 0

    def seed(slot, idx, rec, collidable, car_pos, body_pos, colrad, radius, corners):
        """corners: list of 4 (local vector (3 floats), box-frame point (3 floats)); the loop stops at the first corner inside"""
        nonlocal n
        w = {}
        w[SP] = (slot & 0xFFFF) << 16 | ((n + 1) & 0xFFFF)   # the low half is unused: it tells seeds apart that differ only in the callees' answers
        c = CARS_BASE + 2056 * slot
        put_byte(w, c + 2026, collidable)
        w[c + 1620] = fb(colrad)
        for k in range(3):
            w[c + 1940 + 4 * k] = fb(car_pos[k])
        w[TABLE_PTR] = TABLE
        obj = OBJ0 + 112 * (n % 5)
        put_byte(w, obj + 101, idx)
        b = TABLE + 64 * idx
        w[b] = rec
        for k in range(3):
            w[b + 40 + 4 * k] = fb(body_pos[k])
        for k, v in enumerate((XMIN, XMAX, ZMAX, ZMIN, YMAX, YMIN, radius)):
            w[rec + 4 * k] = fb(v)
        kids = []
        dx = f32(car_pos[0] - body_pos[0])
        dy = f32(car_pos[1] - body_pos[1])
        dz = f32(car_pos[2] - body_pos[2])
        dist = f32(f32(f32(0.0 + f32(dx * dx)) + f32(dy * dy)) + f32(dz * dz))
        rr = f32(radius + colrad)
        if collidable and not dist > f32(rr * rr):
            for i, (vec, pt) in enumerate(corners):
                ch = [(FRAME + 12 + 4 * k, fb(vec[k])) for k in range(3)]
                kids.append(D.kid(VEC_MUL_MAT, [c + 244 + 12 * i, FRAME + 12, c + 1952], 0, ch))
                ch = [(FRAME + 24 + 4 * k, fb(pt[k])) for k in range(3)]
                kid = D.kid(MAT_MUL_VEC, [FRAME + 12, FRAME + 24, b + 4], 0, ch)
                # what the callee reads: the corner in the world, relative to the body (the car's position added, the body's taken off)
                rel = [f32(f32(car_pos[k] + f32(vec[k])) - body_pos[k]) for k in range(3)]
                kid['in'] = [((FRAME + 12 + 4 * k) & 0x1FFFFFFF, fb(rel[k])) for k in range(3)]
                kids.append(kid)
                inside = (not (pt[0] > XMAX or pt[0] < XMIN)) and (not (pt[1] > YMAX or pt[1] < YMIN)) and (not (pt[2] > ZMAX or pt[2] < ZMIN))
                if inside:
                    kid = D.kid(CAR_COLLIDE, [c, c, b, FRAME, FRAME + 24], 0)
                    # it reads the centre offset (frame +0) and the box-frame point (frame +24)
                    kid['in'] = [((FRAME + 4 * k) & 0x1FFFFFFF, fb(d)) for k, d in enumerate((dx, dy, dz))] + [((FRAME + 24 + 4 * k) & 0x1FFFFFFF, fb(pt[k])) for k in range(3)]
                    kids.append(kid)
                    break
        out.append({'args': [obj, SP, 0, 0], 'words': w, 'kids': kids})
        n += 1

    def pt(kind):
        return KINDS[kind] if kind in KINDS else MISSES[kind]

    vec = (1.0, 2.0, 0.5)
    car_pos, body_pos = (10.0, 5.0, 14.0), (13.0, 1.0, 2.0)      # offset (-3, 4, 12): 169 = 13 * 13
    # the centre distance against the radius sum: 13 exactly (inside), a little under, a little over (stops), car not collidable
    for slot, idx, rec in ((0, 0, RECS[0]), (1, 3, RECS[1]), (5, 7, RECS[0])):
        for colrad, radius in ((5.0, 8.0), (5.0, 8.25), (5.0, 7.75), (6.0, 8.0), (4.0, 8.0)):
            for collidable in (1, 0, 0xFF):
                seed(slot, idx, rec, collidable, car_pos, body_pos, colrad, radius, [(vec, pt('center'))] * 4)
    # a car at the other side of the body, each axis
    for off in ((3.0, 4.0, 12.0), (-3.0, -4.0, 12.0), (3.0, 4.0, -12.0), (12.0, 0.0, 3.0), (0.0, 12.0, 4.0), (-12.0, -3.0, 4.0)):
        bp = (2.0, 2.0, 2.0)
        cp = tuple(f32(bp[k] + off[k]) for k in range(3))
        seed(2, 1, RECS[0], 1, cp, bp, 5.0, 8.0, [(vec, pt('center'))] * 4)
        seed(2, 1, RECS[0], 1, cp, bp, 5.0, 7.75, [(vec, pt('center'))] * 4)
    # the first corner inside is corner h; the earlier corners miss in the ways of MISS
    for h in range(4):
        for last in HITS:
            for off in range(len(MISS)):
                cs = []
                for i in range(4):
                    if i < h:
                        cs.append(((1.0 + i, 0.5, 2.0), pt(MISS[(off + i) % len(MISS)])))
                    elif i == h:
                        cs.append(((1.5 + i, -0.75, 2.5 - i), pt(last)))
                    else:
                        cs.append((vec, pt('center')))
                seed(h % 3, 2, RECS[h % 2], 1, car_pos, body_pos, 5.0, 8.0, cs)
    # no corner inside: every corner misses
    for a in MISS:
        for b in MISS:
            seed(0, 1, RECS[1], 1, car_pos, body_pos, 5.0, 8.0, [(vec, pt(a)), (vec, pt(b)), (vec, pt(a)), (vec, pt(b))])
    return out
