"""Seeds for prim_alloc (0x800A78BC): the sessions allocate with a pool of a few dozen records. The seeds state the pool count (0, 1, 5, 199, 200), the
first record in use or free at every place of the pool (the free record before the count, none free below the count, a full pool), the high-water mark
below, at and above the count, the texture index and flags, indexed or not, and the vertex count, with the one poly_record_set call a successful
allocation makes. Entry only; the reference records the result (seed_cases.py)."""
import glob
import os
import random
import dcc_lib as D

TEMPLATE = {'addr': 0x800A78BC, 'sym': b'prim_alloc', 'ret': 'i', 'sp': 0x8081A000}
POOL = 0x8015B268
COUNT = 0x801613B4
PEAK = 0x8014269C
SET = 0x8008C074


def template():
    for f in sorted(glob.glob(os.path.join(os.environ.get('DC_CASES', ''), '*', '800A78BC.dcc'))):
        if '/perturbed/' in f or '/targeted/' in f:
            continue
        for c in D.read(f):
            return c
    raise SystemExit('no recorded call of prim_alloc')


def seeds(_):
    t = template()
    base = {(w[0] | 0x80000000): w[1] for w in t['w']}
    rnd = random.Random(2049)
    out = []

    def one(count, free_at, peak, indexed, active, parameter, flags):
        words = dict(base)
        words[COUNT] = count
        words[PEAK] = peak
        for i in range(min(count, 200)):
            used = 0 if i == free_at else 1 + rnd.randrange(4)
            words[POOL + 88 * i] = (used << 16) | rnd.getrandbits(16)
        # the record the allocation takes: the first with a vertex count of 0 below the count, else the one at the count (none: the pool is full)
        taken = None
        for i in range(min(count, 200)):
            if (words[POOL + 88 * i] >> 16) == 0:
                taken = i
                break
        if taken is None:
            taken = count
        if taken >= 200:
            return {'args': [active, 0x8011AD90, parameter, 0x8011AD8C, flags, indexed], 'words': words, 'kids': []}
        words.setdefault(POOL + 88 * taken, 0)
        kid = D.kid(SET, [POOL + 88 * taken, active, 0x8011AD90, parameter, 0x8011AD8C, 0, indexed], 0)
        return {'args': [active, 0x8011AD90, parameter, 0x8011AD8C, flags, indexed], 'words': words, 'kids': [kid]}

    for count in (0, 1, 5, 40, 199, 200):
        for free_at in (None, 0, count // 2, count - 1):
            if free_at is not None and not 0 <= free_at < count:
                continue
            for peak in (0, count - 1, count, count + 1, count + 7):
                if peak < 0:
                    continue
                for indexed in (0, 1):
                    out.append(one(count, free_at, peak, indexed, rnd.choice((0, 3, 4)), rnd.randrange(0x10000), rnd.randrange(0x10000)))
    return out
