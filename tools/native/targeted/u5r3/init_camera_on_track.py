import os
import random
import struct
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800EB690, 'sym': b'init_camera_on_track', 'ret': 'v'}
OBJ = 0x80152818 + 952 * 2        # game_car[2]
ROUTES = 0x8012E5E8               # routes[k] {numPoints, points}
RP = 0x80470000                   # route point lists, 8 bytes per point
TABS = 0x801108B0                 # arr_801108B0[6]
TB = 0x80474000                   # fixed-camera table records
SENT = 0xC479C000                 # unk_80124558 (-999.0): the end of a table
SEED = 0x8011735C
TRACK_INDEX = 0x8014978C
STACK = 0x8081A000
PPN = 0x800B9338                  # path_point_next
POSPULL = 0x800C69C0
FIXCAM = 0x800E9C70


def fbits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def seeds(D):
    out = []
    n = 0
    for speed in (0, 63, 64, 300, -100, 1000, -320):
        for pidx in (0, 7):
            for track in (0, 1):
                for tidx, kind in ((0, 'none'), (1, 'first'), (2, 'second_flag'), (3, 'far'), (4, 'edge'), (5, 'edge_over')):
                    n += 1
                    rng = random.Random(n)
                    w = {}
                    # the car: speed s16 +0xF8 (high half of the word), path index s16 +0x338, track s16 +0x33C
                    dfl.put(w, OBJ + 0xF8, speed, 2)
                    dfl.put(w, OBJ + 0x338, pidx, 2)
                    dfl.put(w, OBJ + 0x33C, track, 2)
                    dfl.put(w, TRACK_INDEX, tidx, 1)
                    w[SEED] = rng.randint(0, 0xFFFFFFFF)
                    w[0x80124558] = SENT
                    advances = (speed >> 6) + 4
                    steps = max(advances + 1, 0)
                    # the path: every route has the same count so path_point_next just adds one (its callee is a recorded call)
                    idx = pidx
                    kids = []
                    for _ in range(steps):
                        kids.append(D.kid(PPN, [idx, 0], idx + 1, []))
                        idx += 1
                    base = RP + 0x4000 * track
                    w[ROUTES + 8 * track] = 400 << 16
                    w[ROUTES + 8 * track + 4] = base
                    for i in range(0, 64):
                        for k in range(3):
                            dfl.put(w, base + 8 * i + 2 * k, rng.randint(-300, 300), 2)
                    px = [dfl.get(w, base + 8 * idx + 2 * k, 2) for k in range(3)]
                    px = [v - 65536 if v >= 32768 else v for v in px]
                    if kind == 'none':
                        w[TABS + 4 * tidx] = 0
                    else:
                        w[TABS + 4 * tidx] = TB
                        ents = []
                        dist = {'first': 50.0, 'second_flag': 50.0, 'far': 500.0, 'edge': 200.0, 'edge_over': 200.5}[kind]
                        for e in range(4):
                            far = kind in ('far', 'edge_over') or (kind == 'second_flag' and e == 0) or e > 1
                            d = (dist if (not far or kind == 'edge_over') else 500.0)
                            if kind == 'second_flag' and e == 1:
                                d = 50.0
                            if kind == 'first' and e == 0:
                                d = 50.0
                            ents.append((rng.randint(0, 1) if kind != 'second_flag' else (1 if e == 1 else 0), d))
                        ents.append((0, None))
                        for e, (flag, d) in enumerate(ents):
                            a = TB + 16 * e
                            dfl.put(w, a, flag, 1)
                            if d is None:
                                w[a + 4] = fbits(0.0)
                                w[a + 8] = SENT
                                w[a + 12] = fbits(0.0)
                            else:
                                w[a + 4] = fbits(float(px[0]) + d)
                                w[a + 8] = fbits(rng.uniform(-50, 50))
                                w[a + 12] = fbits(float(px[2]))
                    # the callee log of the table walk / random placement
                    hit = None
                    if kind != 'none':
                        for e in range(4):
                            flag = dfl.get(w, TB + 16 * e, 1)
                            ex = struct.unpack('>f', struct.pack('>I', w[TB + 16 * e + 4]))[0]
                            ez = struct.unpack('>f', struct.pack('>I', w[TB + 16 * e + 12]))[0]
                            dx = struct.unpack('>f', struct.pack('>f', ex - float(px[0])))[0]
                            dz = struct.unpack('>f', struct.pack('>f', ez - float(px[2])))[0]
                            sq = struct.unpack('>f', struct.pack('>f', struct.unpack('>f', struct.pack('>f', dx * dx))[0] + struct.unpack('>f', struct.pack('>f', dz * dz))[0]))[0]
                            if not (200.0 < struct.unpack('>f', struct.pack('>f', sq ** 0.5))[0]):
                                hit = (e, flag)
                                break
                    if hit is not None:
                        kids.append(D.kid(FIXCAM, [hit[1], OBJ, TB + 16 * hit[0] + 4, STACK - 0x100], 0, []))
                    else:
                        kids.append(D.kid(POSPULL, [STACK - 0x80, STACK - 0xA0], rng.choice((0, 0x80248c7c)), []))
                        kids.append(D.kid(FIXCAM, [0, OBJ, STACK - 0x80, STACK - 0x100], 0, []))
                    out.append({'args': [OBJ], 'words': w, 'kids': kids})
    return out
