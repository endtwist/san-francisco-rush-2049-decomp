#!/usr/bin/env python3
"""gen_report.py BASECOV.json FINALCOV.json MUT.json EVDIR OUT.tsv — per-function table
for the group: evidence class, differentials per class, line/branch coverage before
and after, executed-line mutant kill rate, weak flag + reason."""
import csv, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.abspath(os.path.join(HERE, '../../..'))
ROOT = os.path.abspath(os.path.join(P, '../..'))
GROUP = os.environ.get('GROUP', 'unknown')
base, fin, mut = (json.load(open(x)) for x in sys.argv[1:4])
ev, out = sys.argv[4], sys.argv[5]
man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
inv = {r['name']: r for r in csv.DictReader(open(os.path.join(ROOT, 'tools/plan/inventory/functions.csv'))) if r['image'] == 'game'}
ipa = set()
for f in (os.path.join(ROOT, 'tools/port/data/argmaps.txt'), os.path.join(P, 'coverage/1/argmaps.txt')):
    for l in open(f):
        if l.strip() and not l.startswith('#'): ipa.add(l.split()[0])
def rep(k):
    d = {}
    for l in open(os.path.join(ev, 'ev_%s.tsv' % k)).read().splitlines()[1:]:
        f = l.split('\t'); d[f[0]] = int(f[4])
    return d
cls = {k: rep(k) for k in ('suite', 'real', 'patched', 'direct')}
names = sorted((n for n, r in man.items() if r.get('subsystem') == GROUP and r.get('compiles')), key=lambda n: man[n]['addr'])
rows = []
for n in names:
    b, f, m = base.get(n, {}), fin.get(n, {}), mut.get(n, {})
    dp = {k: cls[k].get(n, 0) for k in cls}
    if dp['suite'] or dp['real']: evid = 'real'
    elif dp['patched']: evid = 'perturbed-real'
    elif dp['direct']: evid = 'synthetic'
    else: evid = 'none'
    reach = inv.get(n, {}).get('reach', '')
    L, LE = f.get('lines', 0), f.get('lines_exec', 0)
    BR, BC = 2 * f.get('branches', 0), f.get('br_cov', 0)
    M, K = m.get('mutants', 0), m.get('killed', 0)
    why = []
    if f.get('count', 0) == 0: why.append('not executed')
    if evid == 'synthetic':
        why.append('synthetic args only (%s)' % ('dead code: no ROM reference' if reach == 'no-ref-found' else
                                                'ROM-called but no captured state reaches it'))
    if n in ipa and evid == 'synthetic': why.append('IPA entry')
    if L and LE / L < 0.7: why.append('lines %d/%d' % (LE, L))
    if BR and BC / BR < 0.5: why.append('branch edges %d/%d' % (BC, BR))
    if M >= 3 and K / M < 0.6: why.append('kill %d/%d' % (K, M))
    rows.append([n, man[n]['addr'], man[n]['size'], reach, evid, dp['suite'], dp['real'], dp['patched'], dp['direct'],
                 '%d/%d' % (b.get('lines_exec', 0), b.get('lines', 0)), '%d/%d' % (LE, L),
                 '%d/%d' % (b.get('br_cov', 0), 2 * b.get('branches', 0)), '%d/%d' % (BC, BR),
                 '%d/%d' % (K, M), ('%.0f%%' % (100.0 * K / M)) if M else 'n/a',
                 m.get('note', ''), 'WEAK' if why else '', '; '.join(why),
                 ' | '.join(m.get('survived', [])[:4])])
hdr = ['name', 'addr', 'size', 'rom_refs', 'evidence', 'diff_suite', 'diff_real_new', 'diff_perturbed', 'diff_synthetic',
       'lines_before', 'lines_after', 'branch_edges_before', 'branch_edges_after', 'mutants_killed', 'kill_rate',
       'mutation_note', 'weak', 'weak_reason', 'survivors(first 4)']
with open(out, 'w') as fo:
    fo.write('\t'.join(hdr) + '\n')
    for r in rows: fo.write('\t'.join(str(x) for x in r) + '\n')
import collections
c = collections.Counter(r[4] for r in rows)
M = sum(mut.get(n, {}).get('mutants', 0) for n in names); K = sum(mut.get(n, {}).get('killed', 0) for n in names)
print('functions %d; evidence %s; weak %d; mutants %d/%d killed (%.1f%%); functions with mutants %d' % (
    len(rows), dict(c), sum(1 for r in rows if r[16]), K, M, 100.0 * K / max(M, 1), sum(1 for n in names if mut.get(n, {}).get('mutants'))))
