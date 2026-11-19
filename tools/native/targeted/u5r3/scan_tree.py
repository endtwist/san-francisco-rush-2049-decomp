import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A9710, 'sym': b'scan_tree', 'ret': 'v'}
TREES = ((dfl.S + dfl.OFF['dyn_ltree'], 286), (dfl.S + dfl.OFF['dyn_dtree'], 30))
BL = dfl.S + dfl.OFF['bl_tree']


def seeds(D):
    out = []
    n = 0
    for tree, nel in TREES:
        for mc in (0, 1, 2, 3, 4, 6, 7, 8, 10, 11, 12, 20, 138, 139, 150, nel - 1):
            if mc >= nel:
                continue
            for mode in ('runs', 'zeros', 'same', 'rand', 'mix', 'zero_head'):
                n += 1
                rng = random.Random(n)
                w = dfl.state(rng)
                for i in range(19):
                    dfl.put(w, BL + 4 * i, rng.randint(0, 5000), 2)
                lens = []
                cur = rng.randint(0, 15)
                for i in range(nel + 1):
                    if mode == 'runs':
                        if rng.random() < 0.15:
                            cur = rng.randint(0, 15)
                    elif mode == 'zeros':
                        cur = 0 if rng.random() < 0.9 else rng.randint(1, 15)
                    elif mode == 'same':
                        cur = 5
                    elif mode == 'rand':
                        cur = rng.randint(0, 15)
                    elif mode == 'mix':
                        if rng.random() < 0.05:
                            cur = rng.choice((0, 0, 1, 15))
                    else:
                        cur = 0 if i < 150 else rng.randint(1, 3)
                    lens.append(cur)
                for i in range(nel + 1):
                    dfl.put(w, tree + 4 * i + 2, lens[i], 2)
                out.append({'args': [dfl.S, tree, mc], 'words': w, 'kids': []})
    return out
