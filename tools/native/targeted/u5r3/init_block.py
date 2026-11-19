import os
import random
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfl

TEMPLATE = {'addr': 0x800A81FC, 'sym': b'init_block', 'ret': 'v'}


def seeds(D):
    out = []
    for k in range(12):
        rng = random.Random(1000 + k)
        w = dfl.state(rng)
        out.append({'args': [dfl.S], 'words': w, 'kids': []})
    return out
