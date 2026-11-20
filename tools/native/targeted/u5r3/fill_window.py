import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800AA454, 'sym': b'fill_window', 'ret': 'v'}


def seeds(D):
    out = []
    n = 0
    cases = []
    for strstart, look in ((0, 0), (0, 5), (100, 0), (100, 100), (500, 200), (1000, 261), (1500, 40), (1785, 100), (1786, 100), (1800, 0), (1900, 100),
                           (2048, 0), (2000, 48), (1790, 258)):
        for avail in (0, 1, 50, 300, 1000, 5000):
            for lvl in (0, 1):
                cases.append((strstart, look, avail, lvl))
    for strstart, look, avail, lvl in cases:
        n += 1
        rng = random.Random(n)
        w = dfl.state(rng)
        wsize, hsize = 1024, 2048
        for name, v in (('w_size', wsize), ('w_mask', wsize - 1), ('window_size', 2 * wsize), ('hash_size', hsize), ('hash_bits', 11), ('hash_mask', hsize - 1),
                        ('hash_shift', 4), ('window', dfl.WIN), ('prev', dfl.PREV), ('head', dfl.HEAD), ('strm', dfl.STRM), ('strstart', strstart),
                        ('lookahead', look), ('match_start', rng.randint(0, 3000)), ('block_start', rng.randint(-100, 3000)), ('ins_h', rng.randint(0, 2047))):
            dfl.fld(w, name, v)
        for i, v in enumerate((dfl.INB, avail, rng.randint(0, 9999), dfl.OUTB, 0, 0, dfl.S)):
            w[dfl.STRM + 4 * i] = v
        for a in range(dfl.WIN, dfl.WIN + 2048, 4):
            w[a] = rng.randint(0, 0xFFFFFFFF)
        for a in range(dfl.INB, dfl.INB + min(avail, 3000) + 4, 4):
            w[a] = rng.randint(0, 0xFFFFFFFF)
        for i in range(wsize):
            dfl.put(w, dfl.PREV + 2 * i, rng.randint(0, 2047) if lvl == 0 else rng.randint(0, 2000), 2)
        for i in range(hsize):
            dfl.put(w, dfl.HEAD + 2 * i, rng.randint(0, 2047), 2)
        out.append({'args': [dfl.S], 'words': w, 'kids': []})
    return out
