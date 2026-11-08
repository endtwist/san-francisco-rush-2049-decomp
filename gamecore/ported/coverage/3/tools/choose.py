#!/usr/bin/env python3
"""choose.py — choose REAL capture contexts per function by measured coverage.

  choose.py REACH.json OUT.json [--names a,b] [--cands 40] [--keep 10] [--min 6]

For every function of coverage/3 (functions.txt) that the survey reached:
up to --cands candidate `capture` cases (distinct dump x parent, round-robin
over dumps so each dump/parent pair is tried before a second parent of the
same dump), each evaluated alone with the coverage oracle (evalcases.py).
Greedy selection: repeatedly keep the case adding the most new executed
lines (ties: more passing differentials); then top up with passing cases
from dumps not yet used until --min cases (value diversity for mutants),
at most --keep cases in all. FAIL cases are always kept (they are findings).
OUT.json: {name: {"cases": [line...], "lines": [...], "evaluated": n, "results": [...]}}
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import evalcases

HERE = os.path.dirname(os.path.abspath(__file__))


def opt(a, k, d):
    return a[a.index(k) + 1] if k in a else d


def candidates(name, reach, dumps, ncand, hits=8):
    rows = sorted(reach.get(name, []), key=lambda r: (r[3], r[1]))   # cheap parents first
    per = {}
    for h, parent, n, ic in rows:
        per.setdefault(h, [])
        if parent not in [p for p, _ in per[h]] and parent != name:
            per[h].append((parent, ic))
    out, rnd = [], 0
    while len(out) < ncand and any(len(v) > rnd for v in per.values()):
        for h in sorted(per):
            if rnd < len(per[h]) and len(out) < ncand:
                parent = per[h][rnd][0]
                pa = int(parent[2:], 16) if parent.startswith('x_') else FT[parent]['addr']
                am = (' ' + ARGMAPS[name]) if name in ARGMAPS else ''
                out.append('capture %s %s %08X %d%s # parent %s' % (name, dumps[h], pa, hits, am, parent))
        rnd += 1
    return out


def greedy(results, keep, minc):
    chosen, lines, used = [], set(), set()
    pool = [r for r in results if r['pass'] + r['fail'] > 0]
    for r in pool:
        if r['fail']:
            chosen.append(r); lines |= set(r['lines']); used.add(r['case'].split()[2])
    while len(chosen) < keep:
        best = max(pool, key=lambda r: (len(set(r['lines']) - lines), r['pass']), default=None)
        if best is None or not (set(best['lines']) - lines):
            break
        chosen.append(best); lines |= set(best['lines']); used.add(best['case'].split()[2]); pool.remove(best)
    for r in sorted(pool, key=lambda r: -r['pass']):
        if len(chosen) >= max(minc, len(chosen)) and len(chosen) >= minc:
            break
        if r in chosen or r['case'].split()[2] in used:
            continue
        chosen.append(r); used.add(r['case'].split()[2])
    return chosen, lines


ARGMAPS = {}
for _l in open(os.path.join(evalcases.ROOT, 'tools/port/data/argmaps.txt')):
    if _l.strip() and not _l.startswith('#'):
        ARGMAPS[_l.split()[0]] = _l.split()[1]
FT = json.load(open(os.path.join(evalcases.ROOT, 'tools/port/data/functable.json')))


def main():
    a = sys.argv[1:]
    J = json.load(open(a[0]))
    reach, dumps = J['reach'], J['dumps']
    names = opt(a, '--names', None)
    names = names.split(',') if names else [l.strip() for l in open(os.path.join(HERE, '../functions.txt')) if l.strip()]
    ncand, keep, minc = int(opt(a, '--cands', 40)), int(opt(a, '--keep', 10)), int(opt(a, '--min', 6))
    items = []
    for n in names:
        for c in candidates(n, reach, dumps, ncand):
            items.append((n, c))
    print('%d candidate cases for %d functions' % (len(items), len(names)), flush=True)
    res = evalcases.evaluate(items)
    by = {}
    for r in res:
        by.setdefault(r['name'], []).append(r)
    out = {}
    for n in names:
        rs = by.get(n, [])
        ch, lines = greedy(rs, keep, minc)
        out[n] = {'cases': [r['case'] for r in ch], 'lines': sorted(lines), 'evaluated': len(rs),
                  'results': [{k: r[k] for k in ('case', 'pass', 'fail', 'invalid', 'first_fail')} | {'nlines': len(r['lines'])} for r in rs]}
    json.dump(out, open(a[1], 'w'), indent=0)
    print('selected %d cases' % sum(len(v['cases']) for v in out.values()))


if __name__ == '__main__':
    main()
