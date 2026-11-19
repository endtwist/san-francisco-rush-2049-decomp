"""Seeds for heap_free_locked_tail (0x8010FCC0), which no recorded session calls. It does what heap_free_locked (0x800960D4, the same code
in the memory overlay) does, and that one is called: the seeds are the entries of its recorded calls (argument, the words it read, the
calls it made: the lock receive, the heap_poison calls of the free, the lock send), given to the tail. Entry only; the reference port of
the tail records the result (seed_cases.py).

    HFL_CASES=DIR  a recording of heap_free_locked (tools/native/record_calls.py --fn heap_free_locked --out DIR)
"""
import glob
import os

TEMPLATE = {'addr': 0x8010FCC0, 'sym': b'', 'ret': 'v'}
MAX_SEEDS = 80


def seeds(D):
    seen = set()
    out = []
    for f in sorted(glob.glob(os.path.join(os.environ['HFL_CASES'], '*', '800960D4.dcc'))):
        for c in D.read(f):
            key = (tuple(c['args']), tuple((a, e) for a, e, x in c['w']), tuple((k['addr'], tuple(k['args'])) for k in c['kids']))
            if key in seen:
                continue
            seen.add(key)
            out.append({'args': [v for k, v in c['args']], 'words': {a: e for a, e, x in c['w']}, 'kids': c['kids']})
    # a spread over the sessions rather than the first ones
    step = max(1, len(out) // MAX_SEEDS)
    return out[::step][:MAX_SEEDS]
