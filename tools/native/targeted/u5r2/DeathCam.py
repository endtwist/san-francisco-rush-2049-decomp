import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x800EA108, 'sym': b'DeathCam', 'ret': 'v'}
OBJ = 0x80152818
CARS = 0x8014A250
POS = 0x80819F00
UVS = 0x80819F20
MODELS = 0x8012E700
POOL = 0x8015F740
VIEWS = 0x80150B70
I3 = (1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)
R3 = (0.0, 0.0, 1.0, 0.0, 1.0, 0.0, -1.0, 0.0, 0.0)


def seeds(D):
    out = []
    n = 0
    # speeds around the two thresholds 1 and 100 (exactly on them, and either side), in every camera mode the code tells apart
    for mode in (0, 4, 8):
        for vel in ((0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (0.5, 0.0, 0.5), (1.0001, 0.0, 0.0), (0.0, 3.0, 1.0), (60.0, 2.0, 80.0), (100.0, 0.0, 0.0),
                    (100.001, 0.0, 0.0), (99.99, 1.0, 0.0), (-150.0, 5.0, 20.0), (0.0, 0.0, -30.0)):
            for basis in (I3, R3):
                for slot in (0, 2):
                    n += 1
                    w = {}
                    w[OBJ + 0x358] = 0
                    w[OBJ + 0x35C] = (slot << 24) | (mode << 16)
                    w[OBJ + 0xF4] = 0                                  # scene node 0 ...
                    w[MODELS + 8] = POOL                               # ... whose transform is the first of the pool
                    for i in range(12):
                        w[POOL + 4 * i] = fb(0.25 * i)
                    for i in range(3):
                        w[OBJ + 0x14 + 4 * i] = fb(vel[i])
                        w[OBJ + 0xA4 + 4 * i] = fb((2.0, -7.0, 11.0)[i])
                        w[VIEWS + 152 * slot + 0x84 + 4 * i] = fb(1.0 + i)
                        w[POS + 4 * i] = fb((12.5, -3.0, 40.0)[i])
                    for i in range(9):
                        w[OBJ + 0x2C + 4 * i] = fb(basis[i])
                        w[UVS + 4 * i] = fb(I3[i])
                    out.append({'args': [OBJ, POS, UVS if n % 4 else 0], 'words': w, 'kids': []})
    return out
