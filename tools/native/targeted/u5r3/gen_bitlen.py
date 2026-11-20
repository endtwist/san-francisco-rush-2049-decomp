import math
import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl
import dfl2

TEMPLATE = {'addr': 0x800A9054, 'sym': b'gen_bitlen', 'ret': 'v'}
MODES = ('one', 'two', 'sparse', 'dense', 'skew', 'flat', 'fib', 'rand')


def seeds(D):
    out = []
    n = 0
    for d, elems in enumerate((286, 30, 19)):
        for mode in MODES:
            for extra_len in (None, 0, 1, 3):
                n += 1
                rng = random.Random(n)
                w = dfl.state(rng)
                freqs = dfl2.random_freqs(rng, elems, mode)
                h = dfl2.huffman(freqs, elems)
                nz = max(2, sum(1 for f in h['freq'].values() if f))
                ml = None
                if extra_len is not None:
                    ml = [0, 0, 0]
                    ml[d] = max(2, math.ceil(math.log2(nz)) + extra_len)
                dfl2.descriptors(w, ml)
                dfl2.static_trees(w)
                dfl2.put_heap_state(w, h, dfl2.TREE_AT[d])
                dfl.put(w, dfl2.DESC_AT[d] + 4, h['max_code'], 4)
                for i in range(16):
                    dfl.put(w, dfl.S + dfl.OFF['bl_count'] + 2 * i, rng.randint(0, 99), 2)
                dfl.fld(w, 'opt_len', rng.randint(0, 5000))
                dfl.fld(w, 'static_len', rng.randint(0, 5000))
                out.append({'args': [dfl.S, dfl2.DESC_AT[d]], 'words': w, 'kids': []})
    return out
