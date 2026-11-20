import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A928C, 'sym': b'pqdownheap', 'ret': 'v'}
TREES = ((dfl.S + dfl.OFF['dyn_ltree'], 573), (dfl.S + dfl.OFF['dyn_dtree'], 61), (dfl.S + dfl.OFF['bl_tree'], 39))


def seeds(D):
    out = []
    n = 0
    for tree, nel in TREES:
        for hl in (1, 2, 4, 8, 16, 38, 100, 572):
            if hl >= nel:
                continue
            for fmax in (1, 3):
                for k in sorted({1, hl // 2 + 1, hl}):
                    if k < 1 or k > hl:
                        continue
                    n += 1
                    rng = random.Random(n)
                    w = dfl.state(rng)
                    for i in range(nel):
                        dfl.put(w, tree + 4 * i, rng.randint(0, fmax), 2)
                    for i in range(573):
                        dfl.put(w, dfl.S + dfl.OFF['depth'] + i, rng.randint(0, 3), 1)
                    nodes = list(range(nel))
                    for i in range(1, hl + 1):
                        dfl.put(w, dfl.S + dfl.OFF['heap'] + 4 * i, rng.choice(nodes))
                    dfl.fld(w, 'heap_len', hl)
                    out.append({'args': [dfl.S, tree, k], 'words': w, 'kids': []})
    return out
