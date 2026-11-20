import math
import os
import random
import struct
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800C46D0, 'sym': b'car_orient_on_path', 'ret': 'v'}
CP_HDR = 0x80151CE8
CPS = 0x80151CF4
ROUTES = 0x8012E5E8
RP = 0x80470000
ROUTE_PTS = 0x801407F4
RPTS = 0x80478000
MAP_NET = 0x801407F0
ROAD = 0x801407F8
RB = 0x80480000
RL = 0x80482000
PI_WORD = 0x80123F84
FP = 0x8081A000 - 48          # the frame of the original (template sp 0x8081A000, PP_FRAME 48)
KIND_F = 102
NORMSAFE = 0x80098A54
PROBE = 0x800C4200
ASIN = 0x8009C3F8
HEADING = 0x800C4180
SINF = 0x80008730
COSF = 0x800088F0
ROT02 = 0x800C40E8


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def kidf(addr, args, ret_f=None, chg=()):
    """a callee-log entry with float arguments: args are ('i', v) or ('f', value)"""
    a = []
    for k, v in args:
        a.append((KIND_F, bits(v)) if k == 'f' else (105, v & 0xFFFFFFFF))
    ri = 0
    rf = bits(ret_f) if ret_f is not None else 0
    return {'addr': addr, 'args': a, 'ret': (ri, 0, rf, 0), 'chg': [(x & 0x1FFFFFFF, y) for x, y in chg], 'in': []}


def seeds(D):
    out = []
    n = 0
    for kind in ('route', 'route_end', 'set', 'set_end', 'road', 'road_end', 'road_end_route'):
        for probe in (0, 1):
            for neg in (0, 1):
                for rep in range(3):
                    n += 1
                    rng = random.Random(n)
                    w = {}
                    m = 0x8014A250 + 0x808 * rng.randint(0, 3) + 0x678
                    for k in range(9):
                        w[m + 4 * k] = rng.randint(0, 0xFFFFFFFF)
                    w[PI_WORD] = 0x40490FDB
                    idx = rng.randint(0, 12)
                    path = rng.randint(0, 3)
                    w[ROUTE_PTS] = RPTS
                    for i in range(40):
                        for k in range(3):
                            dfl.put(w, RPTS + 6 * i + 2 * k, rng.randint(-400, 400), 2)
                    loop = rng.randint(0, 3)
                    dfl.put(w, CP_HDR + 2, loop, 2)
                    cp = CPS + 80 * loop
                    for off in (0x22, 0x24, 0x26, 0x28, 0x2A):
                        dfl.put(w, cp + off, rng.randint(0, 20), 2)
                    w[ROUTES + 8 * path] = (idx + 1 if kind == 'set_end' else idx + 5 + rng.randint(0, 20)) << 16
                    w[ROUTES + 8 * path + 4] = RP + 0x4000 * path
                    for i in range(40):
                        for k in range(3):
                            dfl.put(w, RP + 0x4000 * path + 8 * i + 2 * k, rng.randint(-400, 400), 2)
                    # road descriptors
                    w[ROAD + 4] = RB
                    dfl.put(w, ROAD, 8, 1)
                    prevs = [rng.choice((-1, 1, 2)) for _ in range(4)]
                    for b in range(4):
                        a = RB + 16 * b
                        dfl.put(w, a + 4, prevs[b], 1)
                        dfl.put(w, a + 6, rng.randint(0, 3), 2)
                        npts = idx + 1 if (kind in ('road_end', 'road_end_route') and b == path) else idx + 4 + rng.randint(0, 6)
                        dfl.put(w, a + 10, npts, 2)
                        w[a + 12] = RL + 0x400 * b
                        for i in range(40):
                            for k in range(3):
                                dfl.put(w, RL + 0x400 * b + 6 * i + 2 * k, rng.randint(-400, 400), 2)
                    if kind == 'road_end_route':
                        dfl.put(w, RB + 16 * path + 4, 0x80, 1)         # prev < 0: the route block holds the end point
                    # the geometry the function computes
                    def pt(arr, base, stride, i):
                        v = [dfl.get(w, base + stride * i + 2 * k, 2) for k in range(3)]
                        return [x - 65536 if x >= 32768 else x for x in v]
                    if kind in ('route', 'route_end'):
                        mode, pth = 1, (-1 if True else path)
                        if neg == 0:
                            pass
                        pth = -1
                        end = kind == 'route_end'
                        dfl.put(w, MAP_NET, idx + 1 if end else idx + 9, 2)
                        p0 = pt(None, RPTS, 6, idx)
                        if end:
                            node = dfl.get(w, cp + 0x22, 2)
                            p1 = pt(None, RPTS, 6, node)
                        else:
                            p1 = pt(None, RPTS, 6, idx + 1)
                        dir_ = [f32(float(p1[k] - p0[k])) for k in range(3)]
                    elif kind in ('set', 'set_end'):
                        mode, pth = 0, path
                        dfl.put(w, MAP_NET, 3, 2)
                        p0 = pt(None, RP + 0x4000 * path, 8, idx)
                        if kind == 'set_end':
                            first = dfl.get(w, cp + 0x24 + 2 * path, 2)
                            p1 = pt(None, RP + 0x4000 * path, 8, first)
                        else:
                            p1 = pt(None, RP + 0x4000 * path, 8, idx + 1)
                        dir_ = [f32(float(p1[k] - p0[k])) for k in range(3)]
                    else:
                        mode, pth = 1, path
                        dfl.put(w, MAP_NET, 3, 2)
                        p0 = pt(None, RL + 0x400 * path, 6, idx)
                        if kind == 'road_end':
                            prev = prevs[path]
                            pp = dfl.get(w, RB + 16 * path + 6, 2)
                            p1 = pt(None, RL + 0x400 * prev, 6, pp) if prev >= 0 else pt(None, RPTS, 6, pp)
                        elif kind == 'road_end_route':
                            pp = dfl.get(w, RB + 16 * path + 6, 2)
                            p1 = pt(None, RPTS, 6, pp)
                        else:
                            p1 = pt(None, RL + 0x400 * path, 6, idx + 1)
                        v0 = [f32(float(p0[k])) for k in range(3)]
                        dir_ = [f32(f32(float(p1[k])) - v0[k]) for k in range(3)]
                    if neg:
                        pass
                    kids = [kidf(NORMSAFE, [('i', FP + 12)], 0.0)]
                    kids.append({'addr': PROBE, 'args': [(105, FP), (105, FP + 24), (105, m)], 'ret': (0x80248C7C if probe else 0, 0, 0, 0), 'chg': [], 'in': []})
                    if probe:
                        ang = f32(rng.uniform(-1.0, 1.0))
                        kids.append(kidf(ASIN, [('f', dir_[0]), ('i', 0)], ang))
                        if dir_[2] < 0.0:
                            ang = f32(f32(math.pi) - ang)
                        h = f32(rng.uniform(-0.5, 0.5))
                        kids.append({'addr': HEADING, 'args': [(105, m), (105, FP + 40)], 'ret': (0, 0, 0, 0), 'chg': [((FP + 40) & 0x1FFFFFFF, bits(h))], 'in': []})
                        a2 = f32(ang + h)
                        s = f32(rng.uniform(-1.0, 1.0))
                        c = f32(rng.uniform(-1.0, 1.0))
                        kids.append(kidf(SINF, [('f', a2)], s))
                        kids.append(kidf(COSF, [('f', a2)], c))
                        kids.append(kidf(ROT02, [('f', f32(-s)), ('f', c), ('i', m)]))
                    else:
                        ln = f32(math.sqrt(f32(f32(dir_[2] * dir_[2]) + f32(dir_[0] * dir_[0]))))
                        s = dir_[1]
                        if dir_[2] < 0.0:
                            s = f32(-dir_[1])
                        kids.append(kidf(ROT02, [('f', f32(-dir_[0])), ('f', dir_[2]), ('i', m)]))
                    out.append({'args': [mode, idx, pth, m], 'words': w, 'kids': kids})
    return out
