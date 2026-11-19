"""Seeds for AnimateTach (0x800EF62C): every recorded call is for one player, so the two- and three-player texture renames, the slot / player-count
and slot / human-count limits, the rev-meter switch, the autotransmission and the place lock are never taken at their boundary. Each distinct
recorded call (read from the recordings under $DC_CASES; nothing of them is copied into the repository) gives 60 seeded variants with the
player count 1..4, the human count 0..4, the node's slot (high nibble of its id) at players - 1, players and players + 1, its kind 0, 1 or 2, the
meter switch, the car's autotransmission and rpm, the place lock of the slot's record, and the node's hide flag; the tach anchor table is filled with
distinct values. The callee log is what the original calls (UpdateBlit, RenameBlit before the last UpdateBlit for two or more players); a variant
whose reference calls differ is dropped by the harness. Entry only; the reference records the result (seed_cases.py)."""
import glob
import os
import random

TEMPLATE = {'addr': 0x800EF62C, 'sym': b'', 'ret': 'i'}
UPDATE = 0x80094EC8
RENAME = 0x800EF5B0
NAME2 = 0x80120D9C
NAME3 = 0x80120DAC
NPLAYERS = 0x80151AD0
HUMANS = 0x8014A108
TACH_ON = 0x8015B25C
CARS = 0x8014A250
GAME_CARS = 0x80152818
ANCHOR = 0x80115B68


def phys(a):
    return a & 0x1FFFFFFF


def put8(w, addr, v):
    k = phys(addr) & ~3
    sh = (3 - (addr & 3)) * 8
    w[k] = (w.get(k, 0) & ~(0xFF << sh) | (v & 0xFF) << sh) & 0xFFFFFFFF


def put16(w, addr, v):
    k = phys(addr) & ~3
    sh = (2 - (addr & 2)) * 8
    w[k] = (w.get(k, 0) & ~(0xFFFF << sh) | (v & 0xFFFF) << sh) & 0xFFFFFFFF


def seeds(D):
    cases = os.environ.get('DC_CASES', '/tmp/r2-B6-cases')
    rng = random.Random(2049)
    seen = set()
    out = []
    for f in sorted(glob.glob(os.path.join(cases, '*', '800EF62C.dcc'))):
        for c in D.read(f):
            key = (c['args'][0][1], tuple(sorted((a, e) for a, e, x in c['w'])))
            if key in seen:
                continue
            seen.add(key)
            node = c['args'][0][1]
            base = {a & 0x1FFFFFFF: e for a, e, x in c['w']}
            for _ in range(60):
                np = rng.choice((1, 2, 3, 4))
                humans = rng.choice((0, 1, 2, 3, 4))
                slot = max(0, np - 1 + rng.choice((-1, 0, 1)))
                kind = rng.choice((0, 1, 2))
                on = rng.choice((0, 1, 1))
                auto = rng.choice((0, 0, 1))
                lock = rng.choice((0, 0, 1))
                hide = rng.choice((0, 1))
                rpm = rng.choice((0, 3000, -3000, 7400, 8000, 20000))
                owner = rng.choice((0, slot, 1))
                w = dict(base)
                put16(w, NPLAYERS, np)
                put16(w, HUMANS, humans)
                w[phys(node + 0x2C)] = (slot << 4) | kind
                put8(w, TACH_ON, on)
                car = CARS + 2056 * min(slot, 8)
                put8(w, car + 0xA, auto)
                put16(w, car + 0x7C6, owner)
                put16(w, car + 0x7D0, rpm)
                put8(w, GAME_CARS + 952 * owner + 0xEF, lock)
                put8(w, node + 0x1A, hide)
                for p in range(4):
                    for s in range(4):
                        a = ANCHOR + 32 * p + 8 * s
                        w[phys(a)] = 1000 * (p + 1) + 10 * s + 1
                        w[phys(a + 4)] = 1000 * (p + 1) + 10 * s + 2
                kids = []
                if slot >= np:
                    if hide != 1:
                        kids = [D.kid(UPDATE, [node])]
                else:
                    hidden = int(on == 0 or auto != 0 or lock == 1)
                    after = hide
                    if hidden != hide:
                        kids.append(D.kid(UPDATE, [node]))
                        after = hidden
                    if after == 0:
                        if np == 2:
                            kids.append(D.kid(RENAME, [node, NAME2, 0]))
                        elif np >= 3:
                            kids.append(D.kid(RENAME, [node, NAME3, 0]))
                        kids.append(D.kid(UPDATE, [node]))
                out.append({'args': [node], 'words': w, 'kids': kids})
    return out
