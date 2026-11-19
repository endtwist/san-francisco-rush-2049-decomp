import struct


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


TEMPLATE = {'addr': 0x800E8F10, 'sym': b'cam_path_follow', 'ret': 'v'}
OBJ = 0x80152818
CARS = 0x8014A250
ROUTES = 0x8012E5E8
PTS = 0x80420000
POSITION = 0x80819F00
MATRIX = 0x80819F20
CP_HDR = 0x80151CE8
CPS = 0x80151CF4
RACE_CLOCK = 0x801543CC
TICKS = 0x8002EB98
VIEWS = 0x80150B70
LAG = 0x80152708
BLEND = 0x80152720
A_PREV = 0x801391E8      # s16[4]
A_PREV2 = 0x80138668     # s16[4]
A_TRACK = 0x80138878     # s16[4]
A_START = 0x801392B8     # f32[4]
A_DIST = 0x80139308      # f32[4]


def put16(w, addr, v):
    a = addr & ~3
    cur = w.get(a, 0)
    sh = 16 if (addr & 2) == 0 else 0
    w[a] = (cur & ~(0xFFFF << sh) & 0xFFFFFFFF) | ((v & 0xFFFF) << sh)


def seeds(D):
    out = []
    pts = [(0, 0, 0), (100, 0, 0), (100, 50, 100), (-300, 20, 400), (7, 8, 9)]
    n = 0
    for update in (0, 1):
        for track in (0, 2):
            for prev in (0, 3, 4):
                for speed in (0, 200, -100):
                    for clock in (0.5, 10.0):
                        for start in (0.0, 100.0):
                            for matrix in (0, MATRIX):
                                for slot in (0, 1):
                                    n += 1
                                    if update == 0 and (prev != 0 or speed != 0 or clock != 0.5 or start != 0.0):
                                        continue
                                    w = {}
                                    w[OBJ + 0x358] = 0                                   # pl_car 0
                                    w[OBJ + 0x35C] = slot << 24
                                    w[OBJ + 0xF8] = (speed & 0xFFFF) << 16
                                    w[OBJ + 0x33C] = track << 16
                                    w[OBJ + 0xF4] = 0xFFFFFFFF                          # no scene node
                                    put16(w, CARS + 0x6C4, 0 if n % 3 else 0xFFFF)       # respawn
                                    w[RACE_CLOCK] = fb(clock)
                                    w[TICKS] = (3, 4, 5, 6)[n % 4]
                                    put16(w, A_PREV + 2 * slot, prev)
                                    put16(w, A_TRACK + 2 * slot, track)
                                    w[A_START + 4 * slot] = fb(start)
                                    w[A_DIST + 4 * slot] = fb(5.0 if n % 2 else 0.0)
                                    w[BLEND + 4 * slot] = fb(0.8)
                                    w[ROUTES + 8 * track] = 5 << 16
                                    w[ROUTES + 8 * track + 4] = PTS
                                    for i, p in enumerate(pts):
                                        w[PTS + 8 * i] = ((p[0] & 0xFFFF) << 16) | (p[1] & 0xFFFF)
                                        w[PTS + 8 * i + 4] = (p[2] & 0xFFFF) << 16
                                    w[CP_HDR] = (0 << 16) | 1                            # loop checkpoint 1
                                    w[CPS + 80 + 0x24] = (2 << 16)                       # its first point: 2
                                    w[CPS + 80 + 0x26] = (1 << 16) | 3
                                    w[CPS + 80 + 0x2A] = (1 << 16)
                                    for i in range(3):
                                        w[VIEWS + 152 * slot + 0x84 + 4 * i] = fb(1.0 + i)
                                        w[POSITION + 4 * i] = fb((12.5, -3.0, 40.0)[i])
                                    for i in range(9):
                                        w[MATRIX + 4 * i] = fb((1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)[i])
                                    out.append({'args': [update, OBJ, POSITION, matrix], 'words': w, 'kids': []})
    return out
