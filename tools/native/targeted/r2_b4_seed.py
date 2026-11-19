#!/usr/bin/env python3
"""tools/native/targeted/r2_b4_seed.py -- seed_cases.py for a spec whose function reads words only through its callees.

  r2_b4_seed.py --cases DIR --ref-tree TREE --fn NAME_OR_ADDR --spec SPEC.py

seed_cases.py keeps the words the REFERENCE touched. A function that hands a record to a callee (replayed from the declared log)
never reads those words itself, so the recorded case would lack them and the native code, which runs the callee for real, would see
zeros. After seed_cases.py has run, this adds every word the seed declares ('words': the entry state the call and its callees read)
that the recorded case does not hold, as an entry word (entry = exit: nothing in the seed is an expectation). The seeds come out in
the order they were declared.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dcc_lib as D  # noqa: E402
import seed_cases as S  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cases', required=True)
    ap.add_argument('--ref-tree', required=True)
    ap.add_argument('--fn', required=True)
    ap.add_argument('--spec', required=True)
    ap.add_argument('--entry', default='seeds')
    a = ap.parse_args()
    os.environ['DC_CASES'] = a.cases
    r = subprocess.run([sys.executable, os.path.join(HERE, 'seed_cases.py'), '--cases', a.cases, '--ref-tree', a.ref_tree, '--fn', a.fn,
                        '--spec', a.spec, '--entry', a.entry], capture_output=True, text=True)
    sys.stdout.write(r.stdout)
    if r.returncode:
        sys.exit(r.stderr or 'seed_cases failed')
    spec = S.load_spec(a.spec)
    seeds = getattr(spec, a.entry)(D)
    addr = None
    for line in r.stdout.splitlines():
        if line.startswith('seed_cases: 0x'):
            addr = int(line.split()[1].rstrip(':'), 16)
    out = os.path.join(a.cases, 'targeted', '%08X.dcc' % addr)
    got = D.read(out)
    if len(got) != len(seeds):
        sys.exit('r2_b4_seed: %d cases recorded for %d seeds: the order of the declared words is lost' % (len(got), len(seeds)))
    added = 0
    for c, sd in zip(got, seeds):
        have = {w[0] for w in c['w']}
        for ad, v in sorted(sd.get('words', {}).items()):
            p = ad & 0x1FFFFFFF
            if p not in have:
                c['w'].append([p, v & 0xFFFFFFFF, v & 0xFFFFFFFF])
                added += 1
        c['w'].sort()
    D.write(out, got)
    print('r2_b4_seed: %d declared entry words added to %d cases' % (added, len(got)))


if __name__ == '__main__':
    main()
