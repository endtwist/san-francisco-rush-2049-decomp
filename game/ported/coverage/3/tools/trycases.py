#!/usr/bin/env python3
"""trycases.py CASEFILE [--keep OUT] — evaluate every case line of CASEFILE
alone with the coverage oracle (evalcases), print per case pass/fail/invalid
and the number of executed lines of the function, then per function the union
and the greedy-kept subset (cases adding new lines; FAILs always kept). With
--keep, append the kept lines to OUT (the case files are hand-assembled from
these; nothing here gates)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evalcases

a = sys.argv[1:]
lines = [l.rstrip('\n') for l in open(a[0]) if l.strip() and not l.startswith('#')]
items = [(l.split()[1], l) for l in lines]
res = evalcases.evaluate(items)
by = {}
for r in res:
    print('%-26s P%-3d F%-2d I%-3d L%-4d %s' % (r['name'], r['pass'], r['fail'], r['invalid'], len(r['lines']), r['case'][:150]))
    if r['fail']:
        print('    ', r['first_fail'])
    by.setdefault(r['name'], []).append(r)
kept = []
for n, rs in by.items():
    have = set()
    for r in sorted(rs, key=lambda r: -len(r['lines'])):
        new = set(r['lines']) - have
        if new or r['fail']:
            kept.append(r['case']); have |= set(r['lines'])
    print('== %-26s union %d lines, kept %d of %d cases' % (n, len(have), sum(1 for k in kept if k.split()[1] == n), len(rs)))
if '--keep' in a:
    with open(a[a.index('--keep') + 1], 'a') as f:
        for k in kept:
            f.write(k + '\n')
