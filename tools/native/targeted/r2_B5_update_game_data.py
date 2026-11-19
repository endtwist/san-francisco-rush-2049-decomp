"""Seeds for update_game_data (0x800E847C), which no recorded session calls (the thread stops make the recorder drop it): for each of the six
cars that is in the game with a record state below 2 the model's state is copied into the game record, the body roll and pitch are low-passed
through the body's curve, the tire positions rotated, and for slot kinds 0 and 6 the appearance bits and the in-tunnel flag derived from the
sound flags. The seeds fill the car models (0x8014A250, 2056 bytes each), the game records (0x80152818, 952 bytes each), the slot table, the car
spec records the models point at, the three body curves and the body class table with random but plausible values, choosing per car: in the
game or not, record state 0..3, slot kind (0, 6, other), body class, force vectors that fall on both sides of every curve limit, sound-flag
and sviscode patterns (all equal, all different, a pair), the crash / thump / collide bytes and the appearance word. The callee log is stated
per seed (stop thread, game_reckon_all, per car two mat3_copy, mat3_rotate_x, mat3_rotate_z, four vec3_mul_mat3, wheel_surface_flags_update for
kinds 0 and 6, start thread); the float arguments are computed here with 32-bit rounding after every operation. A seed whose callee calls
differ from the reference's is dropped by seed_cases.py. Entry only; the reference records the result."""
import random
import struct

TEMPLATE = {'addr': 0x800E847C, 'sym': b'', 'ret': 'v'}

MODEL = 0x8014A250
MSTRIDE = 2056
GAME = 0x80152818
GSTRIDE = 952
SLOTS = 0x80153E88
SPECS = 0x801108D0
CURVES = 0x801114F4
CURVE_PTRS = 0x80111560
BODY_CLASS = 0x8011156C
CLOCK = 0x801543CC
KIND_F = 102


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


# the three curves (thresholds, gains, limits of both signs for the roll, then for the pitch): values of the seeds' own, not the game's
CURVE_VALUES = [[f32(x) for x in (1400.0 + 100 * c, 2200.0 + 100 * c, 0.09 - 0.02 * c, -1800.0 - 100 * c, 7500.0 + 300 * c, -0.05 + 0.01 * c,
                                  1900.0 + 100 * c, 4800.0 + 100 * c, 0.08 - 0.02 * c)] for c in range(3)]


def bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


class Mem:
    """big-endian byte image of the words a seed sets"""

    def __init__(self):
        self.b = {}

    def put(self, addr, n, v):
        for k in range(n):
            self.b[addr + k] = (v >> (8 * (n - 1 - k))) & 0xFF

    def f(self, addr, v):
        self.put(addr, 4, bits(v))

    def words(self):
        out = {}
        for a in sorted(self.b):
            w = a & ~3
            if w not in out:
                out[w] = 0
            out[w] |= self.b[a] << (8 * (3 - (a & 3)))
        return out


def kid_f(D, addr, fargs_first, iargs, ret=0):
    """a kid with a float first argument (mat3_rotate_x / _z, game_reckon_all)"""
    args = [(KIND_F, bits(fargs_first))] + [(D.KIND_I, a & 0xFFFFFFFF) for a in iargs]
    return {'addr': addr, 'args': args, 'ret': (ret, 0, 0, 0), 'chg': [], 'in': []}


def seed(D, rnd, cars, fixed=None):
    fixed = fixed or {}
    m = Mem()
    kids = []
    clock = f32(rnd.choice((0.0, 12.5, 100.25, 1234.5)))
    m.f(CLOCK, clock)
    # the three curves (v[0..8]) as the game has them: thresholds, gains, limits of both signs and of the pitch
    for c in range(3):
        base = CURVES + 36 * c
        for k, v in enumerate(CURVE_VALUES[c]):
            m.f(base + 4 * k, v)
        m.put(CURVE_PTRS + 4 * c, 4, base)
    classes = [rnd.randrange(3) for _ in range(16)]
    for k in range(16):
        m.put(BODY_CLASS + k, 1, classes[k])
    # six car spec records (tire positions x, y at +112 + 12j, z at +120 + 12j)
    for s in range(6):
        for j in range(4):
            for k in range(3):
                m.f(SPECS + 180 * s + 112 + 12 * j + 4 * k, f32(rnd.uniform(-60.0, 60.0)))
    kids.append({'addr': 0x8000BD90, 'args': [(D.KIND_I, 0x80034840)], 'ret': (0, 0, 0, 0), 'chg': [], 'in': []})
    kids.append(kid_f(D, 0x800D4EF4, clock, []))
    for i in range(6):
        mb = MODEL + MSTRIDE * i
        gb = GAME + GSTRIDE * i
        cfg = cars[i]
        in_game, state, kind = cfg['in_game'], cfg['state'], cfg['kind']
        m.put(mb + 1992, 2, in_game)
        m.put(gb + 857, 1, state)
        m.put(SLOTS + 8 * i + 7, 1, kind)
        if not in_game or state >= 2:
            continue
        spec = SPECS + 180 * (i % 6)
        m.put(mb, 4, spec)
        ctype = rnd.randrange(16)
        m.put(mb + 8, 1, ctype)
        m.put(mb + 1808, 4, rnd.getrandbits(32))
        m.f(mb + 1812, f32(rnd.uniform(0, 500)))
        for k in range(3):
            m.f(mb + 1940 + 4 * k, f32(rnd.uniform(-500, 500)))
            m.f(mb + 736 + 4 * k, f32(rnd.uniform(-5, 5)))
            m.f(mb + 1928 + 4 * k, f32(rnd.uniform(-30, 30)))
            m.f(mb + 1916 + 4 * k, f32(rnd.uniform(-60, 60)))
            m.f(mb + 64 + 4 * k, f32(rnd.uniform(-60, 60)))
        force = [f32(rnd.choice((rnd.uniform(-9000, 9000), 0.0, 1400.0, 2200.0, -1800.0, 7500.0, 1900.0, 4800.0, 1500.0, 2300.0, -1900.0, 7800.0, 2000.0, 4900.0, rnd.uniform(-300, 300))))
                 for _ in range(12)]
        for k, v in enumerate(force):
            m.f(mb + 100 + 4 * k, v)
        roll0 = f32(rnd.uniform(-0.1, 0.1))
        pitch0 = f32(rnd.uniform(-0.1, 0.1))
        m.f(gb + 224, roll0)
        m.f(gb + 228, pitch0)
        for k in range(12):
            m.f(gb + 116 + 4 * k, f32(rnd.uniform(-100, 100)))
        m.put(mb + 2013, 1, rnd.choice((0, 1)))
        pick = lambda key, choices: fixed[key] if key in fixed else rnd.choice(choices)
        m.put(mb + 2026, 1, rnd.choice((0, 1)))
        m.put(mb + 2027, 1, pick('done_b', (0, 1, 2)))
        m.put(gb + 777, 1, pick('coll', (0, 1, 2)))
        m.f(gb + 780, rnd.choice((0.0, 0.0, 3.5)))
        m.put(mb + 2004, 4, pick('flags', (rnd.getrandbits(32) & 0x00FFFFFF | rnd.choice((0, 0x100000)),)))
        # the curve picked by the body class of the car type, and the sums of the tire force vectors
        cls = classes[ctype]
        fv = CURVE_VALUES[cls]
        s0 = f32(f32(f32(force[0] + force[3]) + force[6]) + force[9])
        s2 = f32(f32(f32(force[2] + force[5]) + force[8]) + force[11])
        # the low-pass of roll and pitch (the same operations, 32-bit rounding after each)
        value = f32(s2 - fv[0])
        if value > 0.0:
            bound = fv[2]
            value = f32(value * f32(bound / fv[1]))
            if bound < value:
                value = bound
        else:
            value = f32(s2 - fv[3])
            if value < 0.0:
                bound = fv[5]
                value = f32(value * f32(f32(-bound) / fv[4]))
                if value < bound:
                    value = bound
            else:
                value = 0.0
        roll = f32(f32(roll0 * f32(0.6)) + f32(f32(0.4) * value))
        bound = fv[6]
        value = f32(s0 - bound)
        if value > 0.0:
            bound = fv[8]
            value = f32(value * f32(f32(-bound) / fv[7]))
            if bound < value:
                value = bound
        else:
            value = f32(s0 + bound)
            if value < 0.0:
                bound = f32(-fv[8])
                value = f32(value * f32(bound / fv[7]))
                if value < bound:
                    value = bound
            else:
                value = 0.0
        pitch = f32(f32(pitch0 * f32(0.7)) + f32(f32(0.3) * value))
        # the sound flags, sviscodes and the appearance inputs of the kinds 0 and 6
        pat = cfg['pat']
        sf = [0x100, 0x100, 0x100, 0x100] if pat == 0 else ([1, 2, 3, 4] if pat == 1 else [0x100, 5, 0x100, 5])
        for k in range(4):
            m.put(mb + 1580 + 2 * k, 2, sf[k])
            m.put(mb + 1564 + 2 * k, 2, rnd.choice((8, 8, 3)))
        m.f(mb + 980, pick('crash', (0.0, 1.0)))
        m.f(mb + 1008, pick('magvel', (5.0, 20.0, 20.5, 50.0)))
        for off in (196, 208, 220, 232):
            m.f(mb + off, pick('bodyforce', (0.0, 0.5)))
        m.put(mb + 1602, 1, pick('thump', (0, 1, 2, 3, 4, 0xFF)))
        m.f(mb + 1880, 0.0)
        m.put(mb + 1880, 2, rnd.getrandbits(16))
        tm = mb + 1952
        gm = gb + 44
        tilt = gb + 80
        kids.append({'addr': 0x8008D6B0, 'args': [(D.KIND_I, tm), (D.KIND_I, gm)], 'ret': (0, 0, 0, 0), 'chg': [], 'in': []})
        kids.append({'addr': 0x8008D6B0, 'args': [(D.KIND_I, tm), (D.KIND_I, tilt)], 'ret': (0, 0, 0, 0), 'chg': [], 'in': []})
        kids.append(kid_f(D, 0x80090F44, roll, [tilt]))
        kids.append(kid_f(D, 0x8009EA68, pitch, [tilt]))
        for j in range(4):
            kids.append({'addr': 0x8009E820, 'args': [(D.KIND_I, spec + 112 + 12 * j), (D.KIND_I, gb + 116 + 12 * j), (D.KIND_I, gm)],
                         'ret': (0, 0, 0, 0), 'chg': [], 'in': []})
        if kind in (0, 6):
            kids.append({'addr': 0x800E7FA0, 'args': [(D.KIND_I, i)], 'ret': (0, 0, 0, 0), 'chg': [], 'in': []})
    kids.append({'addr': 0x80007080, 'args': [(D.KIND_I, 0x80034840)], 'ret': (0, 0, 0, 0), 'chg': [], 'in': []})
    return {'args': [], 'words': m.words(), 'kids': kids}


def seeds(D):
    rnd = random.Random(20261119)
    out = []
    for n in range(90):
        cars = []
        for i in range(6):
            cars.append({'in_game': rnd.choice((0, 1, 1, 1)), 'state': rnd.choice((0, 1, 2, 3, -1)), 'kind': rnd.choice((0, 6, 6, 3, 1)),
                         'pat': rnd.randrange(3)})
        out.append(seed(D, rnd, cars))
    # the comparison boundaries: the speed exactly at 20, every body force set, the appearance word clear or full, thump at 0 / 2 / 3, the
    # collidable bytes in each combination, the crash byte set or clear
    for n in range(48):
        cars = [{'in_game': 1, 'state': (0, 1)[n % 2], 'kind': (0, 6)[(n // 2) % 2], 'pat': n % 3} for _ in range(6)]
        fixed = {'magvel': (20.0, 20.5)[(n // 4) % 2], 'bodyforce': (0.5, 0.0)[(n // 8) % 2], 'flags': (0x00000000, 0x00FFFFFF)[(n // 16) % 2],
                 'thump': (0, 2, 3, 1)[(n // 3) % 4], 'coll': (n // 5) % 2, 'done_b': (n // 7) % 2, 'crash': float((n // 6) % 2)}
        out.append(seed(D, rnd, cars, fixed))
    return out
