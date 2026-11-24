"""Seeds for ForceApart (0x800CE1EC), round 5 U10 (a NOCASES physics function; no recorded session calls it through the registry). The function pushes the two cars of a
collision pair apart: the push is the contact direction scaled to a constant length (a fixed vector along x when the squared length is below a constant), rotated into each car's
frame by the car's 3x3 basis (mat3_mul_vec3, a native function the original calls directly too) and added to the centre force of the `car` argument and subtracted from the other car's.
Entry only: the `car` argument equal to the pair's first car, to its second car, to neither, and all three equal; two cars of the six at other indices; the contact direction (an
address of three floats in a mapped block at two offsets) at zero, tiny, exactly at the squared-length limit and one ulp either side of it (the limit word is set to the exact squared
length of the direction), unit axes, large and mixed-magnitude components where the order of the additions of the squared length shows, negative components; the three constants
(limit, fixed x push, scale) at different values including a zero and a negative scale; the bases at the identity, a rotation, random values; the centre forces zero, large and random.
No NaN or infinity is seeded (the sign of a NaN is not defined by the C source). The reference records the result (seed_cases.py)."""
import math
import random
import struct
import r5_u10_lib as L

TEMPLATE = {'addr': 0x800CE1EC, 'sym': b'ForceApart', 'ret': 'v', 'sp': 0x8081A000}
CARS, CS = 0x8014A250, 0x808
K = 0x801240FC           # k_force_apart: min_len2, fixed_x_push, scale
OUTS = 0x8011B5BC        # arr_8011B5BC (s32 x 3180): a mapped block
FORCE, BASIS = 0x124, 0x7A0


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def build(ia, ib, car_sel, d, consts, bas_a, bas_b, force_a, force_b, off=0x40):
    """ia / ib: the indices of the pair's cars; car_sel: 'a', 'b', 'c' (a third car) or an index; d: the three floats of the direction"""
    w = {}
    for i in range(3):
        w[OUTS + off + 4 * i] = bits(d[i])
    for i in range(3):
        w[K + 4 * i] = bits(consts[i])
    for idx, bas, force in ((ia, bas_a, force_a), (ib, bas_b, force_b)):
        c = CARS + CS * idx
        for j in range(9):
            w[c + BASIS + 4 * j] = bits(bas[j])
        for j in range(3):
            w[c + FORCE + 4 * j] = bits(force[j])
    if car_sel == 'a':
        ci = ia
    elif car_sel == 'b':
        ci = ib
    else:
        ci = car_sel
    if ci not in (ia, ib):
        c = CARS + CS * ci
        for j in range(9):
            w[c + BASIS + 4 * j] = bits(bas_a[j] * 0.5 + 0.125)
        for j in range(3):
            w[c + FORCE + 4 * j] = bits(force_a[j] + 1.5)
    return {'args': [CARS + CS * ci, CARS + CS * ia, CARS + CS * ib, OUTS + off], 'words': w, 'kids': []}


def rot(ax, a):
    c, s = f32(math.cos(a)), f32(math.sin(a))
    if ax == 0:
        return [1, 0, 0, 0, c, -s, 0, s, c]
    if ax == 1:
        return [c, 0, s, 0, 1, 0, -s, 0, c]
    return [c, -s, 0, s, c, 0, 0, 0, 1]


def seeds(_):
    out = []
    rng = random.Random(7)
    ident = [1.0, 0, 0, 0, 1.0, 0, 0, 0, 1.0]
    zero9 = [0.0] * 9
    force0 = [0.0, 0.0, 0.0]
    consts0 = (1e-4, 3000.0, 2500.0)
    dirs = [(0.0, 0.0, 0.0), (-0.0, 0.0, -0.0), (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, -1.0), (1e-3, 1e-3, 1e-3), (0.5, -0.25, 2.0), (3.0, 4.0, 12.0), (-7.5, 2.0, 0.125),
            (1e10, 1.0, 1.0), (1.0, 1e10, 1.0), (1.0, 1.0, 1e10), (1e-20, 1e-20, 1e-20), (100.0, -200.0, 300.0), (1e18, 1e18, 1e18)]
    # the selection of the `car` argument against the pair
    for sel in ('a', 'b', 2, 5):
        for ia, ib in ((0, 1), (3, 4), (5, 0)):
            d = rng.choice(dirs[2:])
            out.append(build(ia, ib, sel, d, consts0, rot(0, 0.4), rot(2, -1.1), [1.0, 2.0, 3.0], [-4.0, 5.0, 6.0]))
    out.append(build(2, 2, 'a', (1.0, 2.0, 3.0), consts0, rot(1, 0.7), rot(1, 0.7), [1.0, 2.0, 3.0], [1.0, 2.0, 3.0]))   # a == b == car: the same car both ways
    # the limit: the squared length exactly at / one ulp around the constant, and below it
    for d in ((1.0, 0.0, 0.0), (3.0, 4.0, 12.0), (0.5, 0.5, 0.5), (1e-3, 2e-3, 2e-3), (0.0, 0.0, 0.0)):
        sq = f32(f32(f32(d[0] * d[0]) + f32(d[1] * d[1])) + f32(d[2] * d[2]))
        u = struct.unpack('>I', struct.pack('>f', sq))[0]
        for lim_bits in (u, u - 1, u + 1, 0, 0x7F7FFFFF):
            if lim_bits < 0:
                continue
            lim = struct.unpack('>f', struct.pack('>I', lim_bits))[0]
            for sel in ('a', 'b'):
                out.append(build(1, 4, sel, d, (lim, 3000.0, 2500.0), rot(0, 0.3), rot(1, 0.6), [0.0, 0.0, 0.0], [1.0, 1.0, 1.0]))
    # directions against the standard constants, with each basis
    for d in dirs:
        for bas_a, bas_b in ((ident, ident), (rot(0, 0.9), rot(2, 2.2)), (zero9, ident), ([rng.uniform(-2, 2) for _ in range(9)], [rng.uniform(-2, 2) for _ in range(9)])):
            for sel in ('a', 'b'):
                out.append(build(0, 3, sel, d, consts0, bas_a, bas_b, [rng.uniform(-1e4, 1e4) for _ in range(3)], [rng.uniform(-1e4, 1e4) for _ in range(3)], off=rng.choice([0x40, 0x7C])))
    # the constants: other limits, fixed pushes, scales (zero, negative, large)
    for consts in ((0.0, 3000.0, 2500.0), (1.0, -50.0, 1.0), (1e30, 7.0, -3.5), (5.0, 0.0, 0.0), (1e-4, 1.0e9, 1.0e-9), (-1.0, 100.0, 100.0), (2.0, -0.0, 4096.0)):
        for d in ((1.0, 0.0, 0.0), (0.1, 0.2, 0.3), (0.0, 0.0, 0.0), (10.0, -20.0, 5.0)):
            out.append(build(2, 5, 'b', d, consts, rot(2, 1.3), rot(0, -0.8), [rng.uniform(-10, 10) for _ in range(3)], [rng.uniform(-10, 10) for _ in range(3)]))
    # the order of the sums of squares: (a + b) + c against a + (b + c)
    for d in ((1e8, 1.0, 1.0), (1.0, 1.0, 1e8), (16777216.0, 1.0, 1.0), (1.0, 1.0, 16777216.0), (3e9, 4e9, 1e5), (1.0, 4096.0, 4096.0)):
        out.append(build(1, 2, 'a', d, (1.0, 3000.0, 2500.0), ident, ident, [1.0, 1.0, 1.0], [1.0, 1.0, 1.0]))
    for _ in range(60):
        ia, ib = rng.sample(range(6), 2)
        sel = rng.choice(['a', 'b', 'c', 'c'])
        if sel == 'c':
            sel = rng.choice([i for i in range(6) if i not in (ia, ib)])
        d = [rng.uniform(-50, 50) * 10 ** rng.uniform(-4, 3) for _ in range(3)]
        out.append(build(ia, ib, sel, d, (10 ** rng.uniform(-6, 2), rng.uniform(-5000, 5000), rng.uniform(-5000, 5000)), [rng.uniform(-1, 1) for _ in range(9)], [rng.uniform(-1, 1) for _ in range(9)],
                         [rng.uniform(-1e3, 1e3) for _ in range(3)], [rng.uniform(-1e3, 1e3) for _ in range(3)], off=rng.choice([0x40, 0x7C, 0x100])))
    return L.thin(out, 250)
