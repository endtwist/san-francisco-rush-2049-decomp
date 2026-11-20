import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A80D0, 'sym': b'flush_pending', 'ret': 'v'}


def seeds(D):
    out = []
    n = 0
    for pending in (0, 1, 7, 64, 1000):
        for avail in (0, 1, 7, 64, 999, 1000, 1001, 5000):
            for off in (0, 13, 2048):
                n += 1
                rng = random.Random(n)
                w = dfl.state(rng)
                dfl.fld(w, 'pending_buf', dfl.PEND)
                dfl.fld(w, 'pending_out', dfl.PEND + off)
                dfl.fld(w, 'pending', pending)
                dfl.fld(w, 'strm', dfl.STRM)
                for a in range(dfl.PEND + off - 4, dfl.PEND + off + pending + 8, 4):
                    if a >= dfl.PEND:
                        w[a] = rng.randint(0, 0xFFFFFFFF)
                for i, v in enumerate((dfl.INB, rng.randint(0, 99), rng.randint(0, 1 << 20), dfl.OUTB, avail, rng.randint(0, 1 << 20), dfl.S)):
                    w[dfl.STRM + 4 * i] = v
                for a in range(dfl.OUTB - 4, dfl.OUTB + min(avail, pending) + 8, 4):
                    if a >= dfl.OUTB:
                        w[a] = rng.randint(0, 0xFFFFFFFF)
                n_copy = min(pending, avail)
                kids = [dfl.memcpy_kid(D, w, dfl.OUTB, dfl.PEND + off, n_copy)] if n_copy else []
                out.append({'args': [dfl.STRM], 'words': w, 'kids': kids})
    return out
