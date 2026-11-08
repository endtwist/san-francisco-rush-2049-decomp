#!/usr/bin/env python3
"""trymany.py NAME,NAME,... | @FILE  — one oracle with the current choice (override, else gen/) of
every named function, run on their cases (MUSYX_SHARED_ORACLE=1: shared oracle.c +
cases_designed.txt, evidence verdicts). Prints one row per function:
verdict diffs ref_changed evidence contexts branch-coverage."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import w2
arg = sys.argv[1]
names = open(arg[1:]).read().split() if arg.startswith('@') else arg.split(',')
choice = {}
for n in names:
    for p in (os.path.join(w2.OUT, 'overrides', n + '.c'), os.path.join(w2.OUT, 'gen', n + '.c')):
        if os.path.exists(p):
            choice[n] = p
            break
shared = os.environ.get('MUSYX_SHARED_ORACLE') == '1'
exe, errs = w2.build(choice, os.path.join(w2.BUILD, 'oracle_many%s' % ('S' if shared else '')))
for n, e in errs.items():
    print('COMPILE-ERROR', n, e[:300])
rep = os.path.join(w2.BUILD, 'trymany.tsv')
extra = ['-z', os.path.join(w2.ROOT, 'tools/port/data/fninfo.tsv')] if shared else []
r = w2.run_oracle(exe, w2.all_cases(), rep, list(choice), extra=extra)
open(os.path.join(w2.BUILD, 'trymany.log'), 'w').write(r.stdout + r.stderr)
rows = w2.read_report(rep)
for n in names:
    x = rows.get(n)
    if not x:
        print('%-16s %-9s' % (n, 'NOCASE' if n in choice else 'NOSRC'))
        continue
    bt, bo = int(x.get('br_total') or 0), int(x.get('br_outcomes') or 0)
    print('%-16s %-9s %5s/%-5s wrote %-8s %-10s ctx %-3s br %s/%s (%.0f%%)' % (
        n, x['verdict'], x['diff_pass'], x['diff_total'], x.get('ref_changed', ''), x.get('evidence', ''),
        x.get('contexts', ''), bo, 2 * bt, 100.0 * bo / (2 * bt) if bt else 100.0))
