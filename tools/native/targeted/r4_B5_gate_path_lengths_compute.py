"""Seeds for gate_path_lengths_compute (0x800B93A8), which no session calls. Entry only; the reference records the result (seed_cases.py).

The call reads cp_hdr (+2 loop checkpoint, +4 finish, +6 arming, +8 count), the first point (+0x24), timers (+0x1E, +0x20) of the checkpoint
records, routes[0] (point count in the high half of the first word, point list address in the second), the 8-byte route points and the float
at 0x80123DF4. It calls path_point_next(i, 0) three times per section, so the callee log is written from the walk of the C: pass 0 from the
arming checkpoint, pass 1 from the finish checkpoint, each until the finish checkpoint is reached (pass 0 once more when the arming
checkpoint is not 0). The generator only keeps walks that end (loop checkpoint at or before the finish checkpoint on the way round).
"""
import os
import random
import struct
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'u5r3'))
import dfl

TEMPLATE = {'addr': 0x800B93A8, 'sym': b'gate_path_lengths_compute', 'ret': 'v'}
CP_HDR = 0x80151CE8
CPS = 0x80151CF4
ROUTES = 0x8012E5E8
RP = 0x80470000
CONST = 0x80123DF4
PPN = 0x800B9338


def fbits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def walk(arming, finish, loop, ncp, first, npts):
    """the closing point of each section the C visits, in order; None when the walk does not end"""
    out = []

    def nxt(c):
        return loop if c + 1 == ncp else c + 1

    def section(cur):
        n = nxt(cur)
        stop = (npts if n < cur else first[n]) - 1
        i = first[cur]
        while i < stop:
            i += 1
        return n, i

    for pas in (0, 1):
        done = arming == 0 or pas != 0
        cur = arming if pas == 0 else finish
        steps = 0
        while True:
            n, i = section(cur)
            out.append(i)
            cur = n
            steps += 1
            if steps > 60:
                return None
            if n != finish:
                continue
            if done:
                break
            done = True
    v = finish
    for _ in range(40):
        v = nxt(v)
        if v == finish:
            return out
    return None


def seeds(D):
    out = []
    tries = 0
    while len(out) < 600 and tries < 20000:
        tries += 1
        rng = random.Random(tries)
        ncp = rng.randint(1, 10)
        finish = rng.randint(0, ncp - 1)
        loop = rng.randint(0, finish)
        if rng.random() < 0.2:
            finish = loop = ncp - 1       # the last section loops to itself: its next checkpoint is not behind it
        arming = rng.choice([0, 0, rng.randint(0, ncp - 1)])
        npts = 40                         # the dc-const of the file: the point count word is in every case
        kind = rng.randint(0, 3)
        first = [rng.randint(0, npts - 1) for _ in range(10)]
        if kind == 1:
            first = sorted(first)
        walked = walk(arming, finish, loop, ncp, first, npts)
        if walked is None:
            continue
        w = {}
        dfl.put(w, CP_HDR + 0, rng.randint(-300, 300), 2)
        dfl.put(w, CP_HDR + 2, loop, 2)
        dfl.put(w, CP_HDR + 4, finish, 2)
        dfl.put(w, CP_HDR + 6, arming, 2)
        dfl.put(w, CP_HDR + 8, ncp, 2)
        for c in range(10):
            b = CPS + 80 * c
            dfl.put(w, b + 0x24, first[c], 2)
            dfl.put(w, b + 0x1E, rng.randint(-2000, 2000), 2)
            dfl.put(w, b + 0x20, rng.randint(-2000, 2000), 2)
        w[ROUTES] = npts << 16
        w[ROUTES + 4] = RP
        r = 30000 if kind == 3 else 600
        for i in range(npts):
            for k in range(3):
                dfl.put(w, RP + 8 * i + 2 * k, rng.randint(-r, r), 2)
            dfl.put(w, RP + 8 * i + 6, rng.choice([1, 2, 7, 64, 128, 200, 255]) if rng.random() < 0.5 else rng.randint(1, 255), 1)
            dfl.put(w, RP + 8 * i + 7, rng.randint(0, 255), 1)
        w[CONST] = fbits(rng.choice([1.0, 0.5, 0.0123, 2.0, 0.07, 1.0 / 3.0]))
        same = rng.random() < 0.4
        kids = []
        for i in walked:
            rets = [rng.randint(0, npts - 1)] * 3 if same else [rng.randint(0, npts - 1) for _ in range(3)]
            for rv in rets:
                kids.append(D.kid(PPN, [i, 0], rv, []))
        out.append({'args': [], 'words': w, 'kids': kids})
    return out
