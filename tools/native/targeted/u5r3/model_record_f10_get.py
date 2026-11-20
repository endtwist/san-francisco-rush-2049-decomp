import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800ABB58, 'sym': b'model_record_f10_get', 'ret': 'f'}
TABS = 0x801161F4        # model_tabs[64] {ptr, count}
LISTS = 0x80140BDC       # the list count byte
RECS = 0x80460000        # the records, 88 bytes each, the radius float at +16


def seeds(D):
    out = []
    n = 0
    for idx in (0, 1, 3):
        for lists in (idx, idx + 1, idx + 2):
            for count in (1, 2, 5):
                for sub in (0, count - 1, count, count + 1):
                    n += 1
                    rng = random.Random(n)
                    w = {}
                    dfl.put(w, LISTS, lists, 1)
                    for t in range(4):
                        base = RECS + 0x2000 * t
                        w[TABS + 8 * t] = base
                        w[TABS + 8 * t + 4] = count + (t % 2)
                        for i in range(count + 2):          # one record past the count: the boundary index reads a real record
                            w[base + 88 * i + 16] = 0x3F800000 + rng.randint(1, 5000)
                    out.append({'args': [(idx << 10) | sub], 'words': w, 'kids': []})
    return out
