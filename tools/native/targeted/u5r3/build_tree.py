import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl
import dfl2

TEMPLATE = {'addr': 0x800A9390, 'sym': b'build_tree', 'ret': 'v'}
MODES = ('none', 'one', 'two', 'sparse', 'dense', 'skew', 'flat', 'fib', 'rand')


def seeds(D):
    out = []
    n = 0
    for d, elems in enumerate((286, 30, 19)):
        for mode in MODES:
            for rep in range(4):
                n += 1
                rng = random.Random(n)
                w = dfl.state(rng)
                dfl2.descriptors(w)
                dfl2.static_trees(w)
                dfl.zlib_tables(w)
                freqs = dfl2.random_freqs(rng, elems, mode)
                if rep == 1 and elems > 3:
                    freqs[:2] = [0, 0]              # symbols 0 and 1 unused: the forced node takes symbol max_code + 1 or 0
                if rep == 2:
                    freqs[-1] = 0
                for i in range(elems):
                    dfl.put(w, dfl2.TREE_AT[d] + 4 * i, freqs[i], 2)
                    dfl.put(w, dfl2.TREE_AT[d] + 4 * i + 2, rng.randint(0, 600), 2)
                for i in range(573):
                    dfl.put(w, dfl.S + dfl.OFF['depth'] + i, rng.randint(0, 9), 1)
                dfl.fld(w, 'opt_len', rng.randint(0, 5000))
                dfl.fld(w, 'static_len', rng.randint(0, 5000))
                out.append({'args': [dfl.S, dfl2.DESC_AT[d]], 'words': w, 'kids': []})
    return out
