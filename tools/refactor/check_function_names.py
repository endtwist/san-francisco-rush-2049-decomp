#!/usr/bin/env python3
"""check_function_names.py TABLE.tsv: validate a function rename table (the input of apply_names.py).

Checks: header and columns; every row is a live function of tools/coverage/data/levels.tsv (image, addr); one row
per function; proposed names are C identifiers with no address in them; no two functions get the same name; no
proposal takes a name that another live function keeps (its current name in levels.tsv / dispatch.tsv, when that
function is not itself renamed). Prints the chained renames (a proposal that is another renamed function's current
name), which the rewriter must apply in one pass. Exit 1 on any error.
"""
import collections
import csv
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TSV = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else sys.exit('usage: check_function_names.py TABLE.tsv')
DATA = os.path.join(ROOT, 'tools/coverage/data')
COLS = ['image', 'addr', 'current', 'proposed', 'source', 'confidence', 'kind', 'summary', 'evidence']


def A(x):
    return '0x%08X' % int(x, 16)


def main():
    err = []
    lines = [l for l in open(TSV) if not l.startswith('#')]
    rd = csv.DictReader(lines, delimiter='\t')
    if rd.fieldnames != COLS:
        sys.exit('bad header: %r' % rd.fieldnames)
    rows = list(rd)
    live = {(r['image'], A(r['addr'])): r['name'] for r in csv.DictReader(open(os.path.join(DATA, 'levels.tsv')), delimiter='\t')
            if r['dead'] == '-'}
    keep = collections.defaultdict(set)              # name -> functions that currently carry it
    for (img, a), n in live.items():
        keep[n].add((img, a))
    for r in csv.DictReader(open(os.path.join(DATA, 'dispatch.tsv')), delimiter='\t'):
        a = A(r['addr'])
        for img in ('static', 'game'):
            if (img, a) in live:
                keep[r['name']].add((img, a))
    seen = collections.Counter((r['image'], A(r['addr'])) for r in rows)
    err += ['two rows for %s %s' % k for k, v in seen.items() if v > 1]
    renamed = {(r['image'], A(r['addr'])) for r in rows if r['proposed']}
    by = collections.defaultdict(set)
    chains = []
    for r in rows:
        k = (r['image'], A(r['addr']))
        p = r['proposed']
        if k not in live:
            err.append('not a live function: %s %s' % k)
        if r['kind'] not in ('placeholder', 'misnomer', 'ledger'):
            err.append('bad kind %s at %s' % (r['kind'], k[1]))
        if not p:
            if r['confidence'] != '-' or r['source'] != '-':
                err.append('blank proposal needs source/confidence "-": %s' % k[1])
            continue
        if r['confidence'] not in ('high', 'medium', 'low'):
            err.append('bad confidence %s at %s' % (r['confidence'], k[1]))
        if not re.match(r'^[A-Za-z_]\w*$', p) or re.search(r'[0-9A-Fa-f]{8}', p):
            err.append('bad identifier %s at %s' % (p, k[1]))
        by[p].add(k)
        for h in keep.get(p, ()):
            if h != k:
                (chains if h in renamed else err).append('%s at %s is the current name of %s %s' % (p, k[1], h[0], h[1]))
    err += ['%s proposed for %d functions: %s' % (n, len(ks), sorted(ks)) for n, ks in by.items() if len(ks) > 1]
    print('%d rows, %d named, %d blank; %d chained renames (apply in one pass)'
          % (len(rows), len(renamed), len(rows) - len(renamed), len(chains)))
    for c in chains:
        print('  chain:', c)
    for e in err:
        print('ERROR', e)
    return 1 if err else 0


if __name__ == '__main__':
    sys.exit(main())
