#!/usr/bin/env python3
"""tools/native/recorder/direct_argorder.py CASES_DIR [OUT_DIR] -- the direct-call records made before a private copy got its ARGMAP row.

direct_calls.py records a private copy's call with the copy's parameters as the arguments; a copy whose parameters are the registry entry's in
another order (direct_calls.ARGMAP) records them in the entry's order from then on. The records made before that (the dir__<session> sets of
record_calls.py) hold the copy's order: this rewrites the arguments of those records into the entry's order (argument k of the entry is the copy's
parameter ARGMAP[k]). Only dir__* sets are touched, only records of an address with a reordering row whose argument count is the copy's.
Without OUT_DIR the files are rewritten in place (once: a second run reorders again); with it the rewritten files go to
OUT_DIR/<set>/<ADDR>.dcc.
"""
import glob
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'targeted'))
sys.path.insert(0, HERE)
import dcc_lib  # noqa: E402
from direct_calls import ARGMAP  # noqa: E402

# the rows that only reorder (a copy with as many parameters as the entry): the others drop parameters, which no record can get back
REORDER = {addr: m for (addr, n), m in ARGMAP.items() if len(m) == n and sorted(m) == list(range(n))}


def main():
    src = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else None
    for addr, m in sorted(REORDER.items()):
        for f in sorted(glob.glob(os.path.join(src, 'dir__*', '%08X.dcc' % addr))):
            cs = dcc_lib.read(f)
            n = 0
            for c in cs:
                if c['addr'] == addr and len(c['args']) == len(m):
                    c['args'] = [c['args'][j] for j in m]
                    n += 1
            dst = os.path.join(out, os.path.basename(os.path.dirname(f)), os.path.basename(f)) if out else f
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            dcc_lib.write(dst, cs)
            print('%s: %d of %d records reordered -> %s' % (f, n, len(cs), dst))


if __name__ == '__main__':
    main()
