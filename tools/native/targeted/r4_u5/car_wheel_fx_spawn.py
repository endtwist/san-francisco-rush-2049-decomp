"""Seeds for car_wheel_fx_spawn (0x8008E408): no session spawns wheel dust. The car record (game_car[idx], 952 bytes from 0x80152818: heading +20,
the three words at +44 the original takes for the velocity, the speed halfword at +248, the wheel positions from +116), the fired-wheel flags
(0x801392D8 + 4 * idx), the random state (0x8011735C), the effect pool (header 0x8013F1E0: the doubly linked flag in the top byte of the first
word, active head +16, free head +20; 100 records of 88 bytes from 0x8013C378) and the model ids (u16 from 0x801427C0).
Families: every wheel type 0..3 with its flag already set or not, the speed halfword below 90 forward, below 90 reversing, at 90 and above (no
scaling), a pool that gives two records, one, or none (the first or the second allocation empty), the pool doubly linked or not, the six cars.
The callee log is the pool allocation and the two scene nodes (vec3_normalize, LookInDir and mat3_copy are called directly, dc-direct).
Entry only: the reference records the result (seed_cases.py).

    seed_cases.py --cases C --ref-tree REF --dc-tree game --fn 0x8008E408 --spec car_wheel_fx_spawn.py
"""
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lib

TEMPLATE = {'addr': 0x8008E408, 'sym': b'car_wheel_fx_spawn', 'ret': 'v'}
CAR0 = 0x80152818
FLAGS = 0x801392D8
SEED = 0x8011735C
POOL = 0x8013F1E0
RECS = 0x8013C378
TEXF = 0x801427C0
ALLOC = 0x8008E3C0
NODE = 0x8008E26C


def rec(k):
    return RECS + 88 * k


def seeds(D):
    out = []
    n = 0
    speeds = (-300, -40, 0, 5, 40, 89, 90, 95, 400)
    for idx in (0, 3, 5):
        for typ in (0, 1, 2, 3):
            for fired in (0, 1):
                for speed in speeds:
                    for pool in ('two', 'one', 'none', 'two_doubly'):
                        n += 1
                        rng = random.Random(n)
                        w = {}
                        car = CAR0 + 952 * idx
                        bit = 256 << typ
                        lib.put(w, FLAGS + 4 * idx, bit if fired else rng.choice([0, 0xFFFFFFFF & ~bit, 0x10]))
                        for j in range(3):
                            lib.putf(w, car + 20 + 4 * j, lib.rnd_f(rng, -1, 1))
                            lib.putf(w, car + 44 + 4 * j, lib.rnd_f(rng, -30, 30))
                        lib.put(w, car + 248, ((speed * 4) & 0xFFFF) << 16 | rng.randint(0, 0xFFFF))
                        for j in range(12):
                            lib.putf(w, car + 116 + 4 * j, lib.rnd_f(rng, -100, 100))
                        lib.put(w, SEED, rng.randint(0, 0xFFFFFFFF))
                        doubly = 1 if pool == 'two_doubly' else 0
                        k0, k1 = rng.randint(0, 40), rng.randint(50, 90)
                        active0 = rec(rng.randint(91, 99)) if rng.random() < 0.5 else 0
                        lib.put(w, POOL, doubly << 24)
                        lib.put(w, POOL + 16, active0)
                        kids = []
                        if not fired:
                            # the first allocation takes record k0 (free head), the second k1; each one's link word is the next free
                            free0 = rec(k0) if pool != 'none' else 0
                            lib.put(w, POOL + 20, free0)
                            if pool != 'none':
                                link1 = rec(rng.randint(41, 49))
                                lib.put(w, rec(k0), rec(k1) if pool != 'one' else 0)
                                if pool != 'one':
                                    lib.put(w, rec(k1), link1)
                                for kk in (k0, k1):
                                    lib.put(w, rec(kk) + 4, 0)
                                chg1 = [(POOL + 20, w[rec(k0)] if False else (rec(k1) if pool != 'one' else 0)), (rec(k0), active0), (POOL + 16, rec(k0))]
                                if doubly:
                                    chg1 += [(rec(k0) + 4, 0)] + ([(active0 + 4, rec(k0))] if active0 else [])
                                kids.append(D.kid(ALLOC, [POOL], rec(k0), chg1))
                                ids = [rng.randint(1, 60000) for _ in range(2)]
                                lib.put(w, TEXF + 2 * 205, ids[0], 2)
                                lib.put(w, TEXF + 2 * 209, ids[1], 2)
                                kids.append(D.kid(NODE, [ids[0], rec(k0) + 4, 0xFFFFFFFF, 262144], rng.randint(1, 0x7FFF)))
                                if pool == 'one':
                                    kids.append(D.kid(ALLOC, [POOL], 0, []))
                                else:
                                    chg2 = [(POOL + 20, link1), (rec(k1), rec(k0)), (POOL + 16, rec(k1))]
                                    if doubly:
                                        chg2 += [(rec(k1) + 4, 0), (rec(k0) + 4, rec(k1))]
                                    kids.append(D.kid(ALLOC, [POOL], rec(k1), chg2))
                                    kids.append(D.kid(NODE, [ids[1], rec(k1) + 4, 0xFFFFFFFF, 262144], rng.randint(1, 0x7FFF)))
                            else:
                                kids.append(D.kid(ALLOC, [POOL], 0, []))
                        out.append({'args': [idx, typ], 'words': w, 'kids': kids})
    return out
