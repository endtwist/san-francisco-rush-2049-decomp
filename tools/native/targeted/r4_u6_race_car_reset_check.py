"""Seeds for race_car_reset_check (0x800CF69C), the first loop over the cars: the 22 sessions reach few of its boundaries. One car (owner 0 or 1), no human players (the second
loop is covered by the recorded cases). A model of the loop turns a scenario into the entry words and the callee log: the fall below y = -190 (below, at, above), the active /
clear / respawn guards, the drone scale against its threshold (below, equal, above), the speed gate at 25, the stuck timer (unset, set, the elapsed time at, below and above
6 and 12 seconds for the two pad factors), the forced placement, the game modes and state flags that skip the check, the slot kind and the special flag. Entry only; the
reference (the unconverted port) records the result (seed_cases.py)."""
import itertools
import random
import struct

TEMPLATE = {'addr': 0x800CF69C, 'sym': b'game/race/race_car_reset_check.c', 'ret': 'v', 'sp': 0x8081A000}
CARS = 0x8014A250
CS = 0x808
CD = 0x80152818
CDS = 952
SLOTS = 0x80153E88
PLAYERS = 0x8014A118
TRACKED, RESPAWN, PLACE = 0x800CF604, 0x800C54F0, 0x800C4F68


def fb(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def seeds(D):
    out = []
    rnd = random.Random(20261121)

    def one(owner, clock, special, kind, force, posy, excl, clear, respawn, mode, gstate, auto_abort, over_b, over, locked, drone, thr, magvel, stuck, vclock, rev, cur, tracked):
        b = {}

        def setb(a, v):
            b[a] = v & 0xFF

        def seth(a, v):
            setb(a, v >> 8); setb(a + 1, v)

        def setw(a, v):
            for k in range(4):
                setb(a + k, v >> (24 - 8 * k))
        v = CARS + owner * CS
        m = CD + owner * CDS
        setw(0x801543CC, fb(clock))
        setb(0x80152744, 1)
        seth(CARS + 0x7C6, owner)           # car 0's slot is the owner under test
        seth(v + 0x7C6, owner)
        seth(v + 0x7CA, special)
        setb(SLOTS + 8 * owner + 7, kind)
        seth(v + 0x7E0, force)
        setw(m + 12, fb(posy))
        setb(m + 0x359, excl)
        setb(m + 0x358, clear)
        seth(v + 0x6C4, respawn)
        setw(0x8014A110, mode)
        setw(0x801174B4, gstate)
        setb(0x801403D0, auto_abort)
        setb(0x80152718, over_b)
        setb(0x8013FECB, over)
        setb(m + 0xEF, locked)
        setw(v + 0x7EC, fb(drone))
        setw(0x80124124, fb(thr))
        setw(v + 0x3F0, fb(magvel))
        setw(v + 0x7D8, fb(stuck))
        setw(v + 0x714, fb(vclock))
        setw(PLAYERS + 76 * owner + 44, rev)
        setw(PLAYERS + 76 * owner + 8, cur)
        setw(0x8014A108 & ~3, 0)             # no human players
        w = {0x8011ED04: 0}
        for a, val in b.items():
            wa = a & ~3
            w[wa] = w.get(wa, 0) | (val << (24 - 8 * (a & 3)))
        kids = []
        pos = f32(posy)
        if not (clock < 5.0) and (special or kind == 6):
            if pos < f32(-190.0) and not excl and not clear and respawn == 0xFFFF:
                kids.append(D.kid(RESPAWN, [owner, 0]))
            elif mode not in (4, 5, 6):
                g = (gstate & 4194312) and mode != 1 and not auto_abort and not over_b and not over and locked != 1
                if g:
                    kids.append(D.kid(TRACKED, [owner], tracked))
                if g and tracked and f32(drone) > f32(thr) and (f32(magvel) < 25.0 or force):
                    fo = force
                    if not fo:
                        if f32(stuck) == 0.0:
                            pass
                        else:
                            factor = 2 if (rev & cur) else 1
                            if 6.0 * factor < f32(f32(vclock) - f32(stuck)):
                                fo = 1
                    if fo:
                        kids.append(D.kid(PLACE, [2, v, 1]))
        out.append({'args': [], 'words': w, 'kids': kids})

    base = dict(clock=10.0, special=1, kind=0, force=0, posy=0.0, excl=0, clear=0, respawn=0xFFFF, mode=0, gstate=8, auto_abort=0, over_b=0, over=0, locked=0, drone=2.0, thr=1.0, magvel=5.0,
                stuck=1.0, vclock=3.0, rev=0, cur=0, tracked=1)

    def var(**kw):
        d = dict(base)
        d.update(kw)
        one(**{k: d[k] for k in base} | {'owner': kw.get('owner', 0)})
    for owner in (0, 1):
        var(owner=owner)
        for y in (-189.0, -190.0, -190.5, -191.0, -1000.0):
            for respawn in (0xFFFF, 0, 5):
                var(owner=owner, posy=y, respawn=respawn)
        for ex in (0, 1, -1):
            var(owner=owner, posy=-300.0, excl=ex & 0xFF)
            var(owner=owner, posy=-300.0, clear=ex & 0xFF)
        for diff in (5.9, 6.0, 6.1, 6.9, 7.0, 7.1, 11.9, 12.0, 12.1, 13.0):
            for rev, cur in ((0, 0), (4, 4), (4, 2)):
                var(owner=owner, stuck=1.0, vclock=f32(1.0 + diff), rev=rev, cur=cur)
        for drone, thr in ((2.0, 2.0), (2.0, 2.0000002), (2.0000002, 2.0), (1.0, 2.0), (3.0, 2.0)):
            var(owner=owner, drone=drone, thr=thr)
        for mg, fo in ((24.9, 0), (25.0, 0), (25.1, 0), (25.1, 1), (100.0, 1)):
            var(owner=owner, magvel=mg, force=fo)
        for mode in (0, 1, 2, 3, 4, 5, 6, 7):
            var(owner=owner, mode=mode)
        for gs in (0, 4, 8, 0x400000, 0x400008, 1, 0x7FFFFFFF):
            var(owner=owner, gstate=gs)
        for kw in ({'auto_abort': 1}, {'over_b': 1}, {'over': 1}, {'locked': 1}, {'locked': 2}, {'tracked': 0}, {'special': 0}, {'special': 0, 'kind': 6}, {'special': 0, 'kind': 5}, {'stuck': 0.0}, {'force': 1}, {'clock': 4.9}, {'clock': 5.0}):
            var(owner=owner, **kw)
    return out
