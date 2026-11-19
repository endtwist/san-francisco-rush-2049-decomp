import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x800EA2DC, 'sym': b'UpdateCarObj', 'ret': 'v'}
OBJ = 0x80152818
CARS = 0x8014A250
VEL = 0x80819F00
MAT = 0x80819F20
CARPOS = 0x80819F60
TICKS = 0x8002EB98
VIEWS = 0x80150B70
CHASE_DIR = 0x801526E0
CHASE_AXIS = 0x801526F8
BLEND = 0x80152720
I3 = (1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)
R3 = (0.0, 0.0, 1.0, 0.0, 1.0, 0.0, -1.0, 0.0, 0.0)


def seeds(D):
    out = []
    n = 0
    for mode in (10, 4, 8, 1):
        for vel in ((0.0, 0.0, 0.0), (0.3, 0.0, 0.4), (30.0, 2.0, 40.0), (-90.0, 5.0, 70.0), (150.0, -1.0, 20.0), (100.0, 0.0, 0.0)):
            for axis in (5.0, -3.0):
                for basis in (I3, R3):
                    for slot in (0, 2):
                        n += 1
                        w = {}
                        w[OBJ + 0x358] = 0
                        w[OBJ + 0x35C] = (slot << 24) | (mode << 16)
                        w[OBJ + 0xF4] = 0xFFFFFFFF
                        w[CARS + 0x6C4] = (0 if n % 3 else 0xFFFF) << 16
                        w[TICKS] = (3, 4, 5, 6)[n % 4]
                        w[CHASE_DIR + 4 * slot] = fb(16.0)
                        w[CHASE_AXIS + 4 * slot] = fb(axis)
                        w[BLEND + 4 * slot] = fb(0.8)
                        for i in range(3):
                            w[OBJ + 0x14 + 4 * i] = fb(vel[i])
                            w[OBJ + 0xA4 + 4 * i] = fb((2.0, -7.0, 11.0)[i])
                            w[VIEWS + 152 * slot + 0x84 + 4 * i] = fb(1.0 + i)
                            w[VEL + 4 * i] = fb((3.0, 4.0, 5.0)[i])
                            w[CARPOS + 4 * i] = fb((12.5, -3.0, 40.0)[i])
                        for i in range(9):
                            w[OBJ + 0x2C + 4 * i] = fb(basis[i])
                            w[MAT + 4 * i] = fb(I3[i])
                        out.append({'args': [OBJ, VEL if n % 5 else 0, MAT, CARPOS], 'words': w, 'kids': []})
    return out
