import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A8F64, 'sym': b'gen_codes', 'ret': 'v'}
TREES = ((dfl.S + dfl.OFF['dyn_ltree'], 573), (dfl.S + dfl.OFF['dyn_dtree'], 61), (dfl.S + dfl.OFF['bl_tree'], 39))
BL = dfl.S + dfl.OFF['bl_count']


def seeds(D):
    out = []
    n = 0
    for tree, nel in TREES:
        for mc in (-1, 0, 1, 2, 5, 18, nel - 1):
            if mc >= nel:
                continue
            for cmax in (1, 3, 40):
                for lens in ('mixed', 'dense', 'zero'):
                    n += 1
                    rng = random.Random(n)
                    w = dfl.state(rng)
                    for i in range(16):
                        dfl.put(w, BL + 2 * i, rng.randint(0, cmax), 2)
                    for i in range(nel):
                        ln = 0 if lens == 'zero' else (rng.randint(1, 15) if lens == 'dense' else rng.choice((0, 0, 1, 2, 3, 7, 15)))
                        dfl.put(w, tree + 4 * i + 2, ln, 2)
                    out.append({'args': [tree, mc, BL], 'words': w, 'kids': []})
    return out
