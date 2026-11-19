import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x800E9C70, 'sym': b'fix_camera_in_space', 'ret': 'v'}
OBJ = 0x80152818
CARS = 0x8014A250
POSITION = 0x80819F00
MATRIX = 0x80819F20
FIXED = 0x8012E638        # 12 bytes per view
FLAG = 0x8012E670         # s8 per view
FACTOR = 0x801244D4
RACE_CLOCK = 0x801543CC
TICKS = 0x8002EB98
VIEWS = 0x80150B70
BLEND = 0x80152720


def seeds(D):
    out = []
    n = 0
    for mode in (0, 1, 2, 3, -1):
        for flag in (0, 1):
            for slot in (0, 1, 3):
                for fixed in ((0.0, 0.0, 0.0), (100.0, 5.0, -40.0), (60.0, 0.0, 0.0), (51.0, 1.0, 0.0)):
                    for matrix in (0, MATRIX):
                        n += 1
                        w = {}
                        w[OBJ + 0x358] = 0
                        w[OBJ + 0x35C] = slot << 24
                        w[OBJ + 0xF4] = 0xFFFFFFFF
                        w[CARS + 0x6C4] = (0 if n % 3 else 0xFFFF) << 16
                        w[TICKS] = (3, 4, 5, 6)[n % 4]
                        w[FLAG + (slot & ~3)] = flag << (24 - 8 * (slot & 3))
                        w[FACTOR] = fb(0.5)
                        w[BLEND + 4 * slot] = fb(0.8)
                        for i in range(3):
                            w[FIXED + 12 * slot + 4 * i] = fb(fixed[i])
                            w[POSITION + 4 * i] = fb((0.0, 0.0, 0.0)[i] if n % 5 == 0 else (12.5, -3.0, 40.0)[i])
                            w[VIEWS + 152 * slot + 0x84 + 4 * i] = fb(1.0 + i)
                        for i in range(9):
                            w[MATRIX + 4 * i] = fb((1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)[i])
                        out.append({'args': [mode, OBJ, POSITION, matrix], 'words': w, 'kids': []})
    return out
