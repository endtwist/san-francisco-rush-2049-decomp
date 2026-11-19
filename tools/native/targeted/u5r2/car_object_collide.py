import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x800FD9F8, 'sym': b'car_object_collide', 'ret': 'v'}
CAR = 0x8014A250
GCAR = 0x80152818
K = 0x801247FC          # k_car_push (read by car_push_apply)
BODY = 0x80400040
SHAPE = 0x80401000
DIR = 0x80819F00
POS = 0x80819F20
I3 = (1, 0, 0, 0, 1, 0, 0, 0, 1)
RZ = (0, 0, 1, 0, 1, 0, -1, 0, 0)


def seeds(D):
    out = []
    n = 0
    for rwr in ((0.0, 0.0, 0.0), (5.0, 1.0, 0.5), (0.5, -1.0, 5.0), (6.0, 2.0, -7.0), (2.0, 0.0, 0.0), (-2.0, 0.0, 0.0), (0.0, 0.0, 3.0), (0.0, 0.0, -3.0), (2.0, 0.0, 3.0), (-2.0, 0.0, -3.0)):
        for px in (-5.0, -0.5, 0.0, 0.5, 5.0):
            for pz in (-5.0, -0.5, 0.0, 0.5, 5.0):
                for vel in ((0.0, 0.0, 0.0), (1.0, 2.0, 3.0), (-4.0, 5.0, -6.0), (100.0, -100.0, 100.0)):
                    n += 1
                    enabled = (n // 3) % 2
                    flag17a = (0, 1, 2)[n % 3]
                    mode = (5, 6)[(n // 5) % 2]
                    kind = (2, 0)[(n // 7) % 2]
                    excl = (2, 0)[(n // 11) % 2]
                    slot = n % 3
                    basis = (I3, RZ)[(n // 13) % 2]
                    w = {K: fb(300.0), K + 4: fb(900.0), K + 8: fb(1e-4)}
                    for i in range(3):
                        w[CAR + 0x794 + 4 * i] = fb(rwr[i])
                        w[CAR + 0x788 + 4 * i] = fb(vel[i])
                    w[CAR + 0x5C4] = fb(1500.0)
                    w[CAR + 0x63C] = fb(1000.0 if n % 4 else 1.0)
                    w[CAR + 0x640] = enabled << 24
                    w[CAR + 0x7CC] = kind << 24
                    w[CAR + 0x7C4] = slot & 0xFFFF
                    for i in range(9):
                        w[CAR + 0x7A0 + 4 * i] = fb((1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)[i])
                    w[GCAR + 952 * slot + 0x358] = excl << 16
                    w[0x8017A634] = flag17a << 24
                    w[0x8014A110] = mode
                    w[BODY] = SHAPE
                    for i in range(9):
                        w[BODY + 4 + 4 * i] = fb(float(basis[i]))
                    for i in range(3):
                        w[BODY + 40 + 4 * i] = fb(0.0)
                        w[BODY + 52 + 4 * i] = fb(0.0)
                    for i, v in enumerate((-2.0, 2.0, 3.0, -3.0)):
                        w[SHAPE + 4 * i] = fb(v)
                    w[SHAPE + 28] = fb(2000.0)
                    for i in range(3):
                        w[DIR + 4 * i] = fb((1.0, 0.0, 2.0)[i])
                    w[POS] = fb(px)
                    w[POS + 4] = fb(0.25)
                    w[POS + 8] = fb(pz)
                    out.append({'args': [0, CAR, BODY, DIR, POS], 'words': w, 'kids': []})
    return out
