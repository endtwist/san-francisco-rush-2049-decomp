#!/usr/bin/env python3
"""reach.py SURVEYDIR REPORT.tsv [GROUP] — for each GROUP function not tested in
REPORT, list (dump, root, ok, hits, icount) reaching it in the survey."""
import json, os, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../../../..'))
table = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
man = json.load(open(os.path.join(ROOT, 'game/tests/oracle/manifest.json')))['functions']
by = {v['addr']: k for k, v in table.items()}
def load(sd):
    idx = json.load(open(os.path.join(sd, 'index.json')))
    reach = collections.defaultdict(list)
    for k, p in idx.items():
        for line in open(os.path.join(sd, k + '.tsv')):
            par, ok, ic, hl = (line.rstrip('\n').split('\t') + [''] * 4)[:4]
            if not hl: continue
            for e in hl.split(','):
                a, n = e.split(':')
                reach[by[int(a, 16)]].append((p, by[int(par, 16)], int(ok), int(n), int(ic)))
    return reach
if __name__ == '__main__':
    reach = load(sys.argv[1])
    rep = {l.split('\t')[0]: l.split('\t')[3] for l in open(sys.argv[2]).read().splitlines()[1:]}
    grp = sys.argv[3] if len(sys.argv) > 3 else 'unknown'
    names = [n for n, r in man.items() if r.get('subsystem') == grp and r.get('compiles') and rep.get(n) == 'UNTESTED']
    nr = 0
    for n in sorted(names, key=lambda n: man[n]['addr']):
        r = [x for x in reach.get(n, []) if x[1] != n]
        if r:
            nr += 1
            ok1 = sum(1 for x in r if x[2]); dumps = len({x[0] for x in r}); roots = sorted({x[1] for x in r})
            print('%-26s ok1=%d ok0=%d dumps=%d roots=%s' % (n, ok1, len(r) - ok1, dumps, ' '.join(roots[:5])))
    print('reached: %d of %d untested' % (nr, len(names)))
