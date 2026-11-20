"""Seeds for battle_scorch_place (0x8038A408): every branch the 22 sessions do not reach (a session calls it only with the ring half filled). The four wheel-gap
tests (above and at 8.0), the four corner probes with every hit pattern, hit heights and distances on both sides of the 3.0 and 200 limits for each of the four
adjacent pairs, the ring not full / full, every next slot (the wrap of the slot at 24 and the fade entries wrapping at 25), empty and filled fade entries. Entry only
(the words the call reads and the calls it makes); the reference (the unconverted port) records the result (seed_cases.py)."""
import struct

TEMPLATE = {'addr': 0x8038A408, 'sym': b'game/battle/battle_scorch_place.c', 'ret': 'v', 'sp': 0x8081A000}
SP = 0x8081A000
FP = (SP - 0xF8) & ~7
CARS = 0x8014A250
CS = 0x808
RING = 0x80399A70
SPRITE = 0x80399AD8
PROBE, FLAG, ALLOC, POLY = 0x800C4200, 0x8008C874, 0x800A78BC, 0x8008C074
PRIM, FADE = 0x80394888, 0x803948B8
POOL = 0x8015B268
POS = 0x80152820          # CarData[0].pos


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def rec(k):
    return POOL + 88 * k if k is not None else 0


def seeds(D):
    out = []

    def one(gaps, pos, hits, full, nxt, marks, newrec, sprite=0x1234):
        """gaps: four wheel gaps; pos: (x, y, z); hits: per corner None or (x, y, z); full, nxt: ring; marks: 25 record indexes (None: empty)"""
        w = {0x8011ED04: 0x01000000}
        for i, g in enumerate(gaps):
            w[CARS + 0x5EC + 4 * i] = bits(g)
        for i in range(3):
            w[POS + 4 * i] = bits(pos[i])
        w[RING] = ((full & 0xFF) << 24) | (nxt & 0xFFFF)
        for k in range(25):
            w[RING + 4 + 4 * k] = rec(marks[k]) if marks[k] is not None else 0
        w[SPRITE] = (sprite & 0xFFFF) << 16
        kids = []
        ok = all(g <= 8.0 for g in gaps)
        corners = []
        if ok:
            for i in range(4):
                x, y, z = f32(pos[0]), f32(pos[1]), f32(pos[2])
                y = f32(y + 3.0)
                if i == 0: x, z = f32(x - 6.0), f32(z + 6.0)
                elif i == 1: x, z = f32(x - 6.0), f32(z - 6.0)
                elif i == 2: x, z = f32(x + 6.0), f32(z - 6.0)
                else: x, z = f32(x + 6.0), f32(z + 6.0)
                h = hits[i]
                chg = []
                if h is not None:
                    chg = [(FP + 0xEC, bits(h[0])), (FP + 0xF0, bits(h[1])), (FP + 0xF4, bits(h[2]))]
                kids.append(D.kid(PROBE, [FP + 0x98 + 12 * i, FP + 0xEC, FP + 0xC8], 1 if h is not None else 0, chg))
                if h is not None:
                    x, z, y = f32(h[0]), f32(h[2]), f32(f32(h[1]) + 0.25)
                corners.append((x, y, z))
            for a, b in ((0, 1), (1, 2), (2, 3), (3, 0)):
                dy = f32(corners[a][1] - corners[b][1]); dx = f32(corners[a][0] - corners[b][0]); dz = f32(corners[a][2] - corners[b][2])
                if 3.0 < abs(dy):
                    ok = False
                    break
                if 200.0 < f32(f32(dz * dz) + f32(f32(dx * dx) + f32(dy * dy))):
                    ok = False
                    break
        if ok:
            if full:
                kids.append(D.kid(FLAG, [rec(marks[nxt])] if marks[nxt] is not None else [0]))
                idx = nxt
            else:
                idx = nxt
                kids.append(D.kid(ALLOC, [4, PRIM, sprite & 0xFFFF, FADE, 0x820F, 1], rec(newrec)))
                marks = list(marks)
                marks[idx] = newrec
            n = idx + 1
            for s1 in range(1, 5):
                k = n if n < 25 else n - 25
                if marks[k] is not None:
                    kids.append(D.kid(POLY, [rec(marks[k]), 0, 0, 0, FADE + 4 * s1, 0, 0]))
                n += 1
            kids.append(D.kid(POLY, [rec(marks[idx]), 0, FP + 0x98, 0, FADE, 0x60F, 0]))
        out.append({'args': [POS, 0], 'words': w, 'kids': kids})

    flat = [None] * 25
    filled = list(range(25))
    near = [None] * 4
    # the wheel-gap gate
    for g in range(4):
        for v in (8.5, 8.0, 100.0):
            gaps = [0.0] * 4
            gaps[g] = v
            one(gaps, (100.0, 50.0, -30.0), near, 0, 3, filled[:3] + [None] * 22, 5)
    # hit patterns and the pair limits
    for pat in range(16):
        hits = []
        for i in range(4):
            hits.append(((100.0 + 5.0 * i, 50.0 - 2.0, -30.0 + 3.0 * i) if pat >> i & 1 else None))
        one([0.0] * 4, (100.0, 50.0, -30.0), hits, 0, 4, filled[:4] + [None] * 21, 9)
    for pair in range(4):
        for dy in (2.9, 3.0, 3.1, 5.0):
            hits = [None] * 4
            a, b = pair, (pair + 1) % 4
            hits[a] = (100.0, 40.0, -30.0)
            hits[b] = (100.0, 40.0 + dy, -30.0)
            one([0.0] * 4, (100.0, 50.0, -30.0), hits, 0, 2, filled[:2] + [None] * 23, 7)
        for dist in (6.0, 10.0, 12.0, 14.1, 14.2, 20.0, 100.0):
            hits = [None] * 4
            hits[pair] = (100.0 + dist, 52.0, -30.0)
            one([0.0] * 4, (100.0, 50.0, -30.0), hits, 0, 2, filled[:2] + [None] * 23, 7)
        hits = [None] * 4
        hits[pair] = (100.0, 52.0, 300.0)
        one([0.0] * 4, (100.0, 50.0, -30.0), hits, 0, 2, filled[:2] + [None] * 23, 7)
    # the ring: empty, filling, full; every slot
    for nxt in (0, 1, 5, 10, 20, 21, 22, 23, 24):
        one([0.0] * 4, (10.0, 5.0, 20.0), near, 0, nxt, filled[:nxt] + [None] * (25 - nxt), 40 + nxt)
        one([0.0] * 4, (10.0, 5.0, 20.0), near, 1, nxt, filled, 40)
        one([0.0] * 4, (10.0, 5.0, 20.0), near, 0, nxt, flat, 60)
    one([0.0] * 4, (10.0, 5.0, 20.0), near, 1, 3, [None] * 25, 40)
    one([0.0] * 4, (10.0, 5.0, 20.0), near, 1, 24, [None, 3] * 12 + [4], 40)
    one([0.0] * 4, (-250.5, 7.25, 1000.0), [(-250.5, 7.0, 1000.0), None, (-244.5, 7.0, 994.0), None], 0, 24, filled[:24] + [None], 41, sprite=0xFFFF)
    return out
