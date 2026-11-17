#!/usr/bin/env python3
"""untested.py REPORT.tsv — list unknown-group functions with verdict, sig, size,
static callers (prototype callgraph) and their verdicts."""
import json, os, re, sys, glob
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../../../../..'))
P = os.path.join(ROOT, 'game/tests/oracle')
man = json.load(open(os.path.join(P, 'manifest.json')))['functions']
cg = json.load(open(os.path.join(ROOT, 'tools/plan/port_proto/callgraph.json')))
rep = {}
for l in open(sys.argv[1]).read().splitlines()[1:]:
    f = l.split('\t'); rep[f[0]] = f
def sig(n):
    src = open(os.path.join(P, man[n]['file'])).read()
    m = re.search(r'PPPortInfo pp_info_%s = \{[^}]*\}' % re.escape(n), src)
    return re.findall(r'"([^"]*)"', m.group(0))[1] if m else '?'
grp = sys.argv[2] if len(sys.argv) > 2 else 'unknown'
for n in sorted((n for n, r in man.items() if r.get('subsystem') == grp and r.get('compiles')), key=lambda n: man[n]['addr']):
    v = rep.get(n, ['']*4)[3]
    callers = sorted(set(cg['callers'].get(n, [])))
    cs = ' '.join('%s[%s]' % (c, (rep.get(c, ['']*4)[3] or ('-' if c not in man else 'x'))[:2]) for c in callers[:6])
    print('%-8s %-28s %s %5d %-6s callers(%d): %s' % (v, n, man[n]['addr'], man[n]['size'], sig(n), len(callers), cs))
