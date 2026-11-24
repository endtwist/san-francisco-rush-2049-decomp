"""Seeds for ForceApart (0x800CE1EC): no session calls it. Arguments: the car, the pair (a, b) and the contact direction (three floats in the caller's frame
at 0x8081A100). The other car of the pair is b when car == a, else a. The push is the direction scaled by scale / |dir| (constants at 0x801240FC: the
squared-length threshold, the fixed push along x, the scale), or the fixed vector (x push, 0, 0) when the squared length is below the threshold (equal is not
below); it is rotated by each car's basis (n64 +0x7A0, 9 floats) with mat3_mul_vec3 (0x800A61B0, run for real in both builds) and added to the centre force of
`car` (n64 +0x124, 3 floats) and subtracted from that of the other. Seeds: car == a, car == b, car in neither (the other is a), a == b, car == a == b;
directions zero, the axes, (3, 4, 0) at and around a threshold of 25, tiny, large, negative and mixed; three constant sets (threshold 1e-6 / 25 / 4); cars
with different bases (identity, a quarter turn, a reflection, a scaled matrix) and forces. Entry only; the reference records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x800CE1EC, 'sym': b'ForceApart', 'ret': 'v', 'sp': 0x8081A000}
CARS, CAR_STRIDE = 0x8014A250, 2056
K, DIR = 0x801240FC, 0x8081A100
UV, FORCE = 0x7A0, 0x124

BASES = [
    (1, 0, 0, 0, 1, 0, 0, 0, 1),
    (0, 1, 0, -1, 0, 0, 0, 0, 1),
    (1, 0, 0, 0, 1, 0, 0, 0, -1),
    (2.5, 0, 0, 0, 0.5, 0, 0, 0, 3),
    (0.36, 0.48, -0.8, -0.8, 0.6, 0, 0.48, 0.64, 0.6),
    (0.5, -0.25, 0.125, 0.75, 1.5, -0.5, 0.0, 2.0, -1.0),
]


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def car_words(k, tag):
    c = CARS + CAR_STRIDE * k
    w = {}
    for i, v in enumerate(BASES[(k + tag) % len(BASES)]):
        w[c + UV + 4 * i] = fb(float(v))
    for i in range(3):
        w[c + FORCE + 4 * i] = fb(10.0 * (k + 1) + i * 0.5 + tag)
    return w


def seed(car, a, b, d, consts=(1.0e-6, 5.0, 1000.0), tag=0):
    w = {K: fb(consts[0]), K + 4: fb(consts[1]), K + 8: fb(consts[2])}
    for k in {car, a, b}:
        w.update(car_words(k, tag))
    for i in range(3):
        w[DIR + 4 * i] = fb(float(d[i]))
    addr = lambda k: CARS + CAR_STRIDE * k
    return {'args': [addr(car), addr(a), addr(b), DIR], 'words': w}


def seeds(_):
    out = []
    dirs = [(0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0), (3, 4, 0), (0, -3, 4), (0.001, 0, 0), (0.0009, 0, 0), (2, -3, 5), (-1.0e5, 2.0e5, -3.0e5),
            (1.0e-20, 0, 0), (5, 0, 0), (4.9999995, 0, 0), (5.0000005, 0, 0), (0.3, -0.4, 0.5)]
    for d in dirs:
        out.append(seed(0, 0, 1, d))
        out.append(seed(1, 0, 1, d, tag=1))
    # the constant sets: the threshold against the squared length
    for consts in ((25.0, 7.0, 40.0), (4.0, -3.0, 2.5), (1.0e-6, 5.0, 1000.0)):
        for d in ((3, 4, 0), (3, 4.0000005, 0), (3, 3.9999995, 0), (0, 0, 0), (1, 1, 1), (2, 0, 0), (0, 2.0000002, 0), (1.9999999, 0, 0)):
            out.append(seed(2, 2, 3, d, consts=consts, tag=2))
            out.append(seed(3, 2, 3, d, consts=consts, tag=3))
    # which car is the other, and aliases
    for (car, a, b) in ((0, 0, 1), (1, 0, 1), (2, 0, 1), (4, 4, 5), (5, 4, 5), (3, 4, 5), (1, 1, 1), (0, 1, 1), (2, 2, 2), (5, 0, 0)):
        for d in ((1, 2, 3), (0, 0, 0), (-4, 0.5, 2)):
            out.append(seed(car, a, b, d, tag=car + a))
    # every base pair
    for t in range(6):
        out.append(seed(0, 0, 1, (0.5, -1.5, 2.0), tag=t))
        out.append(seed(1, 0, 1, (-2.0, 1.0, 0.25), tag=t))
    return out
