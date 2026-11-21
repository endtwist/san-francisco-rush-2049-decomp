"""Seeds for race_road_next (0x800B9F60), round 4 integration. The perturbed variants of its 25 recorded calls hit `branch == 0` and the end of a branch only by
chance (the survivor of the mutation run was `branch < 0` to `branch <= 0`): every recorded call is repeated with the main road and branches 0, 1, 2 and 5 and the
indices around the ends of the road and of a branch. The words a call reads are those of the recorded call (the rest of the table reads as 0); the reference (the
unconverted port) records the result (seed_cases.py). Run as: seed_cases.py --cases C --ref-tree REF --fn 0x800B9F60 --spec this file (the recordings are read from C)."""
import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as L

BRANCHES = (-1, 0, 1, 2, 5)
INDEX_DELTA = (-2, -1, 0, 1, 2)


def seeds(D):
    cases = os.environ.get('DC_CASES') or '/tmp/native-integrate/cases'
    out = []
    seen = set()
    for f in sorted(glob.glob(os.path.join(cases, '*', '800B9F60.dcc'))):
        if f.split(os.sep)[-2] in ('targeted', 'perturbed'):
            continue
        for c in L.read(f):
            args = [a[1] for a in c['args']]
            words = {w[0]: w[1] for w in c['w']}
            base_idx = args[1] if args[1] < 0x80000000 else args[1] - (1 << 32)
            for br in BRANCHES:
                for d in INDEX_DELTA:
                    key = (br, base_idx + d, tuple(sorted(words.items())))
                    if key in seen:
                        continue
                    seen.add(key)
                    out.append({'args': [br & 0xFFFFFFFF, (base_idx + d) & 0xFFFFFFFF, args[2], args[3]], 'words': dict(words), 'kids': []})
    return out
