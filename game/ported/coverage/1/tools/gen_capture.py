#!/usr/bin/env python3
"""gen_capture.py SURVEYDIR[,SURVEYDIR...] OUT [PER_FN] [HITS] — capture candidates for GROUP
functions from the survey (any root that reaches the target in mipsi on a real
dump, including roots that do not return cleanly: the differential happens at
the real entry, the root's later fate does not matter). Diversity first:
distinct dumps, then distinct roots, clean roots first."""
import json, os, sys, collections
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import reach as R
P = os.path.abspath(os.path.join(HERE, '../../..'))
GROUP = os.environ.get('GROUP', 'unknown')
man = json.load(open(os.path.join(P, 'gen/manifest.json')))['functions']
table = R.table
sd, out = sys.argv[1], sys.argv[2]
per = int(sys.argv[3]) if len(sys.argv) > 3 else 24
hits = int(sys.argv[4]) if len(sys.argv) > 4 else 8
reach = {}
for one in sd.split(','):
    for k, v in R.load(one).items(): reach.setdefault(k, []).extend(v)
argmaps = {}
for f in (os.path.join(P, '../../tools/port/data/argmaps.txt'), os.path.join(P, 'coverage/1/argmaps.txt')):
    for l in open(f):
        if l.strip() and not l.startswith('#'): argmaps[l.split()[0]] = l.split()[1]
lines = []
gfns = {n for n, r in man.items() if r.get('subsystem') == GROUP and r.get('compiles')}
# dump economy: dumps that reach many GROUP functions (and repo fixtures, which cost
# nothing to keep) come first, so the selector concentrates on few dumps
score = collections.Counter()
for n in gfns:
    for p in {x[0] for x in reach.get(n, [])}: score[p] += 1
def rank(p):
    return (0 if '/gamecore/' in p and '/fixtures/' in p and '/coverage/' not in p else 1, -score[p])
for n in sorted(gfns, key=lambda n: man[n]['addr']):
    ctx = [x for x in reach.get(n, []) if x[1] != n]
    ctx.sort(key=lambda x: (rank(x[0]), -x[2], x[4]))
    chosen, seen = [], set()
    for p, root, ok, nh, ic in ctx:
        if len(chosen) >= per: break
        if (p, root) in seen: continue
        seen.add((p, root)); chosen.append((p, root))
    for p, root in chosen:
        lines.append(('capture %s %s %08X %d %s' % (n, p, table[root]['addr'], hits, argmaps.get(n, ''))).rstrip())
open(out, 'w').write('\n'.join(lines) + '\n')
print('%d candidate lines for %d functions' % (len(lines), len({l.split()[1] for l in lines})))
