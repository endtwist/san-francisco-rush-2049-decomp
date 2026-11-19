import struct
def fb(x): return struct.unpack('<I', struct.pack('<f', x))[0]
TEMPLATE = {'addr': 0x800FD8DC, 'sym': b'car_push_apply', 'ret': 'v'}
CAR = 0x8014A250
K = 0x801247FC
DIR = 0x80819F00
def one(flag, d, basis, mag=(300.0, 900.0, 1e-4), force=(1.0, 2.0, 3.0)):
    w = {K: fb(mag[0]), K + 4: fb(mag[1]), K + 8: fb(mag[2]), CAR + 0x640: flag << 24}
    for i, v in enumerate(basis): w[CAR + 0x7A0 + 4 * i] = fb(v)
    for i, v in enumerate(force): w[CAR + 0x124 + 4 * i] = fb(v)
    for i, v in enumerate(d): w[DIR + 4 * i] = fb(v)
    return {'args': [CAR, DIR], 'words': w, 'kids': []}
I = (1, 0, 0, 0, 1, 0, 0, 0, 1)
R = (0.0, 1.0, 0.0, -1.0, 0.0, 0.0, 0.0, 0.0, 1.0)
def seeds(D):
    out = []
    for flag in (0, 1, 5):
        for d in ((1.0, 2.0, 2.0), (0.0, 0.0, 0.0), (1e-3, 0.0, 0.0), (3.0, -4.0, 12.0), (-5.0, 0.0, 0.0)):
            for b in (I, R):
                out.append(one(flag, d, b))
    out.append(one(0, (1e-2, 0, 0), I, mag=(300.0, 900.0, 1e-4)))
    out.append(one(0, (1.0, 0, 0), I, mag=(300.0, 900.0, 1.0)))
    return out
