import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800C4F68, 'sym': b'car_place_on_path', 'ret': 'v'}
CARS = 0x8014A250
GAME_CARS = 0x80152818
CP_HDR = 0x80151CE8
CPS = 0x80151CF4
ROUTES = 0x8012E5E8
RP = 0x80470000
ROUTE_PTS = 0x801407F4
RPTS = 0x80478000
GSTATE = 0x801174B4
GAME_MODE = 0x8014A110
SPAWN = 0x80154348
IDENT = 0x8011418C
M1 = 0xFFFFFFFF
ORIENT = 0x800C46D0
NEAREST = 0x800C4CF8
FROMSEC = 0x800C4078
COPY3 = 0x8008D6B0
NORM = 0x8008E0B8


def seeds(D):
    out = []
    n = 0
    for mode in (0, 0, 0, 2, 1, 3):
        for gst in (0, 8):
            for gm in (0, 4, 6, 3):
                for player in (0, 1, 2, 3):
                    for rep in range(2):
                        n += 1
                        rng = random.Random(n)
                        w = {}
                        car = CARS + 0x808 * rng.randint(0, 3)
                        dfl.put(w, car + 0x7C6, player, 2)
                        dfl.put(w, car + 0x7E2, rng.randint(0, 5), 2)
                        dfl.put(w, car + 0x7E4, rng.randint(0, 5), 2)
                        for off in list(range(0x66C, 0x69C, 4)) + [0x6C0, 0x714, 0x794, 0x798, 0x79C]:
                            w[car + off] = rng.randint(0, 0xFFFFFFFF)
                        w[GSTATE] = (rng.randint(0, 0xFFFFFFFF) & ~8) | gst
                        w[GAME_MODE] = gm
                        spawn = rng.randint(0, 9)
                        dfl.put(w, SPAWN, spawn, 2)
                        count = rng.randint(2, 6)
                        dfl.put(w, CP_HDR + 8, count, 2)
                        dfl.put(w, CP_HDR + 2, rng.randint(0, count - 1), 2)
                        for i in range(10):
                            base = CPS + 80 * i
                            for off in range(0, 24, 4):
                                w[base + off] = rng.randint(0, 0xFFFFFFFF)
                            dfl.put(w, base + 0x22, rng.randint(0, 12) if rep == 0 else (i * 2), 2)
                        for off in range(0, 36, 4):
                            w[IDENT + off] = rng.randint(0, 0xFFFFFFFF)
                        # the player's path point and the route lists
                        gc = GAME_CARS + 952 * player
                        track = rng.randint(0, 1)
                        pidx = rng.randint(0, 20)
                        dfl.put(w, gc + 0x338, pidx, 2)
                        dfl.put(w, gc + 0x33C, track, 2)
                        w[ROUTES + 8 * track] = 400 << 16
                        w[ROUTES + 8 * track + 4] = RP + 0x4000 * track
                        for i in range(40):
                            for k in range(3):
                                dfl.put(w, RP + 0x4000 * track + 8 * i + 2 * k, rng.randint(-500, 500), 2)
                        w[ROUTE_PTS] = RPTS
                        for i in range(40):
                            for k in range(3):
                                dfl.put(w, RPTS + 6 * i + 2 * k, rng.randint(-500, 500), 2)
                        m = car + 0x678
                        kids = []
                        if mode == 0:
                            if gst:
                                kids = [D.kid(ORIENT, [1, spawn, M1, m], 0, []), D.kid(NEAREST, [car, M1, spawn], 0, [])]
                            elif gm in (4, 6):
                                kids = [D.kid(COPY3, [IDENT, m], 0, []), D.kid(NORM, [m + 24], 0, []), D.kid(NORM, [m], 0, []), D.kid(FROMSEC, [player], 0, [])]
                            else:
                                cur = dfl.get(w, car + 0x7E2, 2)
                                node = dfl.get(w, CPS + 80 * (cur if cur < 10 else 0) + 0x22, 2)
                                kids = [D.kid(ORIENT, [1, node, M1, m], 0, []), D.kid(FROMSEC, [player], 0, [])]
                        out.append({'args': [mode, car, 0], 'words': w, 'kids': kids})
    return out
