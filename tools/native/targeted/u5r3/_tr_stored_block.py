import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A8D9C, 'sym': b'_tr_stored_block', 'ret': 'v'}


def seeds(D):
    out = []
    n = 0
    for length in (0, 1, 2, 5, 31, 100, 1500):
        for eof in (0, 1, 2):
            for valid in (0, 1, 8, 9, 13, 14, 15, 16):
                for off in (0, 3):
                    n += 1
                    rng = random.Random(n)
                    w = dfl.state(rng)
                    dfl.fld(w, 'pending_buf', dfl.PEND)
                    dfl.fld(w, 'pending', rng.randint(0, 100))
                    dfl.fld(w, 'bi_valid', valid)
                    dfl.fld(w, 'bi_buf', rng.randint(0, 0xFFFF) & ((1 << valid) - 1) if valid < 16 else rng.randint(0, 0xFFFF), 2)
                    dfl.fld(w, 'compressed_len', rng.randint(0, 100000))
                    dfl.fld(w, 'last_eob_len', rng.randint(0, 20))
                    for a in range(dfl.WIN + off - 4, dfl.WIN + off + length + 8, 4):
                        w[a] = rng.randint(0, 0xFFFFFFFF)
                    out.append({'args': [dfl.S, dfl.WIN + off, length, eof], 'words': w, 'kids': []})
    return out
