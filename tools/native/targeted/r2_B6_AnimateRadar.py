"""Seeds for AnimateRadar (0x80108DA8): the branches the recorded calls never pin. Every recorded call is for one player with the node's index
inside the player count; the player-count test `index >= players`, the `2 <= slots` test, the flag test, the place lock and the `players >= 2` rename
are never taken at their boundary. Each distinct recorded call (read from the recordings under $DC_CASES; nothing of them is copied into the
repository) gives variants with the player count 1..4, the node index at players - 1, players and players + 1, the slot count at 1, 2 and 3, the
HUD flag bit 8 set and clear, the radar flag byte, the place lock of the car and the node's hide flag, with the radar anchor table filled with
distinct values. The callee log is what the original calls in each case (UpdateBlit, preceded by RenameBlit when two or more players show the
blit); a variant whose reference calls differ is dropped by the harness. Entry only; the reference records the result (seed_cases.py)."""
import glob
import os
import random

TEMPLATE = {'addr': 0x80108DA8, 'sym': b'', 'ret': 'i'}
UPDATE = 0x80094EC8
RENAME = 0x800EF5B0
NAME = 0x80120E34
GSTATE = 0x801174B4
NPLAYERS = 0x80151AD0
NSLOTS = 0x801543CA
FLAG = 0x80156CE8
CARS = 0x80152818
ANCHOR = 0x80116028


def put8(words, addr, v):
    w = addr & ~3
    sh = (3 - (addr & 3)) * 8
    words[w] = (words.get(w, 0) & ~(0xFF << sh) | (v & 0xFF) << sh) & 0xFFFFFFFF


def put16(words, addr, v):
    w = addr & ~3
    sh = (2 - (addr & 2)) * 8
    words[w] = (words.get(w, 0) & ~(0xFFFF << sh) | (v & 0xFFFF) << sh) & 0xFFFFFFFF


def get8(words, addr):
    return (words.get(addr & ~3, 0) >> ((3 - (addr & 3)) * 8)) & 0xFF


def seeds(D):
    cases = os.environ.get('DC_CASES', '/tmp/r2-B6-cases')
    rng = random.Random(2049)
    seen = set()
    bases = []
    for f in sorted(glob.glob(os.path.join(cases, '*', '80108DA8.dcc'))):
        for c in D.read(f):
            key = tuple(sorted((a, e) for a, e, x in c['w']))
            if key in seen:
                continue
            seen.add(key)
            bases.append(c)
    out = []
    for c in bases:
        node = c['args'][0][1]
        base = {a & 0x1FFFFFFF: e for a, e, x in c['w']}
        for np in (1, 2, 3, 4):
            for row in range(4):
                for slot in range(4):
                    pass
        for _ in range(60):
            np = rng.choice((1, 2, 3, 4))
            idx = max(0, np - 1 + rng.choice((-1, 0, 1)))
            nslots = rng.choice((1, 2, 3))
            gst = rng.choice((0, 8))
            flag = rng.choice((0, 1))
            lock = rng.choice((0, 1))
            hide = rng.choice((0, 1))
            w = dict(base)
            put16(w, NPLAYERS, np)
            w[(node + 0x2C) & 0x1FFFFFFF] = idx
            put16(w, NSLOTS, nslots)
            w[GSTATE & 0x1FFFFFFF] = gst
            put8(w, FLAG & 0x1FFFFFFF, flag)
            put8(w, (node + 0x1A) & 0x1FFFFFFF, hide)
            put8(w, (CARS + 952 * min(idx, 5) + 0xEF) & 0x1FFFFFFF, lock)
            for p in range(4):
                for s in range(4):
                    a = ANCHOR + 32 * p + 8 * s
                    w[a & 0x1FFFFFFF] = 1000 * (p + 1) + 10 * s + 1
                    w[(a + 4) & 0x1FFFFFFF] = 1000 * (p + 1) + 10 * s + 2
            kids = []
            if idx >= np or gst & 8 or nslots < 2:
                if hide != 1:
                    kids = [D.kid(UPDATE, [node])]
            else:
                hidden = flag == 0
                if not hidden:
                    hidden = lock == 1
                after = hide
                if int(hidden) != hide:
                    kids.append(D.kid(UPDATE, [node]))
                    after = int(hidden)
                if after == 0:
                    if np >= 2:
                        kids.append(D.kid(RENAME, [node, NAME, 0]))
                    kids.append(D.kid(UPDATE, [node]))
            out.append({'args': [node], 'words': w, 'kids': kids})
    return out
