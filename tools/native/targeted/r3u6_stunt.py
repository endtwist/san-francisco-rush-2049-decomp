"""Seeds of round 3, task U6 for stunt_detect_flip (0x800C2430) and stunt_detect_spin (0x800C26C4).

The 22 sessions call each detector a few times (no accumulation step with an award, no comparison taken at its limit). The seeds state the entry of
a call: the detector record of the player (flags +0, the accumulated x / y / z totals), the car's angular rates, the three comparison words
(`off_axis_limit`, `window_min`, `window_max`, `assist_min`, the two turn adjustments), the airborne flag and the rate words, the assist words, and
the score record the award writes (the same entry as the stunt_award seeds). Totals are chosen so that the sums of the accumulation hit the limit
words exactly (`<` against `<=`), and so that each side of the window test and of the assist test is taken. Entry only: the reference records the
result (seed_cases.py).
"""
import itertools
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from r2_b7_stunt import score_words, trick_words, CLOCK  # noqa: E402

TRICKS = 0x801569B8
CARS = 0x80152818
SCORES = 0x80152038
MODE = 0x80157238
AIRBORNE = 0x80161360
RATES = 0x80161388
FLIP = 0x80123EEC
SPIN = 0x80123F04
ASSIST_NOW = 0x80156BC8      # stunt_tricks[4] +0x20: assist in flip (unk_80156B88.unk_40)
ASSIST_NOW_SPIN = 0x80156BD8  # spin (unk_80156B88.unk_50)

LIMITS = dict(off=2.0, wmin=5.0, wmax=7.0, assist=4.0, tpos=-6.0, tneg=6.0)


def fb(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def params(base):
    return {base + 0: fb(LIMITS['off']), base + 4: fb(LIMITS['wmin']), base + 8: fb(LIMITS['wmax']), base + 12: fb(LIMITS['assist']),
            base + 16: fb(LIMITS['tpos']), base + 20: fb(LIMITS['tneg'])}


def vals(extra=()):
    """accumulator / rate values: round numbers, the limits and one step each side of them"""
    out = {0.0, 0.5, -0.5, 1.5, -1.5, 3.0, -3.0}
    for lim in (LIMITS['off'], LIMITS['wmin'], LIMITS['wmax'], LIMITS['assist']):
        for d in (0.0, -0.5, 0.5, -0.25, 0.25):
            out.add(lim + d)
            out.add(-(lim + d))
    out.update(extra)
    return sorted(out)


def detector(D, spin):
    rnd = random.Random(0x2430 if not spin else 0x26C4)
    out = []
    pool = vals()
    base_flag = 16 if spin else 64
    # offsets of the three totals in the record: flip +16 +20 +24, spin +28 +32 +36
    acc_off = (28, 32, 36) if spin else (16, 20, 24)
    params_base = SPIN if spin else FLIP
    assist_addr = ASSIST_NOW_SPIN if spin else ASSIST_NOW
    seeds = []

    def seed(idx, flags, acc, v, e8, assist, mode, air, rates, other=0):
        w = {}
        w.update(trick_words(idx))
        b = TRICKS + 124 * idx
        w[b] = flags
        for k in range(3):
            w[b + acc_off[k]] = fb(acc[k])
        c = CARS + 952 * idx
        w[c + 872] = fb(v[0])
        w[c + 876] = fb(v[1])
        w[c + 880] = fb(v[2])
        w[c + 232] = e8
        w[assist_addr] = assist
        w[MODE] = mode
        w[AIRBORNE] = air
        for k in range(3):
            w[RATES + 4 * k] = fb(rates[k])
        w.update(params(params_base))
        w.update(score_words(idx, active=0, time=1.0, best=40, cur=10, count=1, lastcode=2, cnt=[0] * 10, mult=3, prevm=2, new_types=4, flag=5))
        w[CLOCK] = fb(7.25)
        return {'args': [idx], 'words': w, 'kids': []}

    # tracking: the accumulation, the cancel conditions, every side of the window and the assist test
    for idx in (0, 1, 2, 3):
        n = 120 if idx == 0 else 40
        for _ in range(n):
            flags = base_flag | rnd.choice((0, 128, 1, 2 if spin else 32, 8))
            acc = [rnd.choice(pool) for _ in range(3)]
            v = [rnd.choice(pool) for _ in range(3)]
            seeds.append(seed(idx, flags, acc, v, rnd.choice((0, 1048576, 8, 1048576 | 8)), rnd.choice((0, 0, 1)), rnd.choice((0, 0, 1, 2, 3, 5)), 1,
                              (0.5, 0.5, 0.5)))
    # sums that land exactly on a limit: total + rate = limit on the axis of the trick and on the two other axes
    axis = 1 if spin else 0
    for idx in (0, 2):
        for lim in (LIMITS['wmin'], LIMITS['wmax'], LIMITS['assist'], LIMITS['off']):
            for sgn in (1, -1):
                for step in (0.5, 1.0):
                    for other_axis in range(3):
                        acc = [0.25, 0.25, 0.25]
                        v = [0.5, 0.5, 0.5]
                        acc[other_axis] = sgn * (lim - step)
                        v[other_axis] = sgn * step
                        for e8, assist, mode in ((0, 0, 0), (1048576, 0, 0), (0, 1, 0), (0, 0, 1), (0, 0, 3)):
                            seeds.append(seed(idx, base_flag | 128, acc, v, e8, assist, mode, 1, (0.5, 0.5, 0.5)))
    # start condition: airborne, the rate words in every order and at equality
    rv = [0.0, 0.5, 1.0, 1.5]
    for idx in (0, 1, 3):
        for r in itertools.product(rv, repeat=3):
            if rnd.random() < 0.55:
                continue
            for air in (0, 1, 1):
                for flags in (0, 128):
                    v = [rnd.choice(pool) for _ in range(3)]
                    acc = [rnd.choice(pool) for _ in range(3)]
                    seeds.append(seed(idx, flags, acc, v, 0, 0, 0, air, r))
    return seeds


def seeds_flip(D):
    return detector(D, False)


def seeds_spin(D):
    return detector(D, True)
