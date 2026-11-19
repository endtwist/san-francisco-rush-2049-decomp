import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A8174, 'sym': b'bi_windup', 'ret': 'v'}


def seeds(D):
    out = []
    n = 0
    for valid in (-3, -1, 0, 1, 7, 8, 9, 15, 16, 17):
        for pending in (0, 1, 2, 3, 100, 4090):
            for buf in (0, 1, 0x80, 0xFF, 0x100, 0x1234, 0xFFFF):
                n += 1
                rng = random.Random(n)
                w = dfl.state(rng)
                dfl.fld(w, 'pending_buf', dfl.PEND)
                dfl.fld(w, 'bi_valid', valid)
                dfl.fld(w, 'pending', pending)
                dfl.fld(w, 'bi_buf', buf, 2)
                for a in range(dfl.PEND + (pending & ~3) - 8, dfl.PEND + pending + 12, 4):
                    if a >= dfl.PEND:
                        w[a] = rng.randint(0, 0xFFFFFFFF)
                out.append({'args': [dfl.S], 'words': w, 'kids': []})
    return out
