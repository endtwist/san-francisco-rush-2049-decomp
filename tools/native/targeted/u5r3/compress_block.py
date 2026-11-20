import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A8284, 'sym': b'compress_block', 'ret': 'v'}
LT = dfl.S + dfl.OFF['dyn_ltree']
DT = dfl.S + dfl.OFF['dyn_dtree']
LIT = 1024


def tree(w, base, n, rng, maxlen):
    for i in range(n):
        ln = rng.randint(1, maxlen)
        dfl.put(w, base + 4 * i, rng.randint(0, (1 << ln) - 1), 2)
        dfl.put(w, base + 4 * i + 2, ln, 2)


def seeds(D):
    out = []
    n = 0
    for last_lit in (0, 1, 2, 5, 20, 50):
        for dmax in (0, 8, 1024, 32768):
            for valid in (0, 3, 9, 15, 16):
                for maxlen, static in ((3, 0), (15, 0), (9, 1)):
                    n += 1
                    rng = random.Random(n)
                    w = dfl.state(rng)
                    dfl.zlib_tables(w)
                    dfl.fld(w, 'pending_buf', dfl.PEND)
                    dfl.fld(w, 'd_buf', dfl.PEND + LIT)
                    dfl.fld(w, 'l_buf', dfl.PEND + 3 * LIT)
                    dfl.fld(w, 'lit_bufsize', LIT)
                    dfl.fld(w, 'last_lit', last_lit)
                    dfl.fld(w, 'pending', rng.randint(0, 40))
                    dfl.fld(w, 'bi_valid', valid)
                    dfl.fld(w, 'bi_buf', rng.randint(0, 0xFFFF) & ((1 << valid) - 1), 2)
                    dfl.fld(w, 'last_eob_len', rng.randint(0, 20))
                    lt, dt = (0x801249F0, 0x80124E70) if static else (LT, DT)
                    tree(w, lt, 288 if static else 286, rng, maxlen)
                    tree(w, dt, 30, rng, maxlen)
                    for i in range(last_lit):
                        dist = 0 if (dmax == 0 or rng.random() < 0.4) else rng.randint(1, dmax)
                        dfl.put(w, dfl.PEND + LIT + 2 * i, dist, 2)
                        dfl.put(w, dfl.PEND + 3 * LIT + i, rng.randint(0, 255), 1)
                    out.append({'args': [dfl.S, lt, dt], 'words': w, 'kids': []})
    return out
