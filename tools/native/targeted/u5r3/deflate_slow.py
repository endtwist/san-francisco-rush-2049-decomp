import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl
import dfl2

TEMPLATE = {'addr': 0x800AA708, 'sym': b'deflate_slow', 'ret': 'i'}


def seeds(D):
    out = []
    n = 0
    for mode in ('text', 'random', 'periodic', 'zeros'):
        for length in (0, 1, 2, 3, 4, 40, 300, 1100, 2600, 3500):
            for level in (4, 6, 9):
                for avail in (8192, 6, 300):
                    if length == 0 and (level != 6 or avail != 8192):
                        continue
                    n += 1
                    rng = random.Random(n)
                    w = dfl.state(rng)
                    data = dfl2.input_data(rng, mode, length)
                    dfl2.deflate_state(w, rng, data, level, avail)
                    out.append({'args': [dfl.S], 'words': w, 'kids': []})
    return out
