import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A8778, 'sym': b'send_tree', 'ret': 'v'}
TREES = ((dfl.S + dfl.OFF['dyn_ltree'], 286), (dfl.S + dfl.OFF['dyn_dtree'], 30))
BL = dfl.S + dfl.OFF['bl_tree']


def seeds(D):
    out = []
    n = 0
    for tree, nel in TREES:
        for mc in (0, 1, 3, 4, 6, 7, 8, 11, 12, 20, 138, 139, 150, nel - 1):
            if mc >= nel:
                continue
            for mode in ('runs', 'zeros', 'same', 'rand', 'zero_head'):
                for valid in (0, 5, 15):
                    n += 1
                    rng = random.Random(n)
                    w = dfl.state(rng)
                    dfl.fld(w, 'pending_buf', dfl.PEND)
                    dfl.fld(w, 'pending', rng.randint(0, 40))
                    dfl.fld(w, 'bi_valid', valid)
                    dfl.fld(w, 'bi_buf', rng.randint(0, 0xFFFF) & ((1 << valid) - 1), 2)
                    for i in range(19):
                        ln = rng.randint(1, 7)
                        dfl.put(w, BL + 4 * i, rng.randint(0, (1 << ln) - 1), 2)
                        dfl.put(w, BL + 4 * i + 2, ln, 2)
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
                        else:
                            cur = 0 if i < 150 else rng.randint(1, 3)
                        dfl.put(w, tree + 4 * i + 2, cur, 2)
                    dfl.put(w, tree + 4 * (mc + 1) + 2, 0xFFFF, 2)       # the sentinel scan_tree leaves
                    out.append({'args': [dfl.S, tree, mc], 'words': w, 'kids': []})
    return out
