#!/usr/bin/env python3
"""try.py NAME [CFILE] [-v]   (MUSYX_SHARED_ORACLE=1: shared oracle.c + cases_designed.txt)
 — build a one-function musyx oracle (CFILE, default the
override, else gen/NAME.c) and run it on NAME's cases. Prints the oracle output."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import w2
a = sys.argv[1:]
v = '-v' in a
a = [x for x in a if x != '-v']
name = a[0]
f = a[1] if len(a) > 1 else next(p for p in (os.path.join(w2.OUT, 'overrides', name + '.c'), os.path.join(w2.OUT, 'gen', name + '.c')) if os.path.exists(p))
exe, errs = w2.build({name: os.path.abspath(f)}, os.path.join(w2.BUILD, ('oracle_tryS_' if os.environ.get('MUSYX_SHARED_ORACLE') == '1' else 'oracle_try_') + name))
if errs:
    sys.exit(errs[name])
cf = os.environ.get('CASES')
if not cf:
    cf = w2.all_cases()
r = w2.run_oracle(exe, cf, os.path.join(w2.BUILD, 'try_%s.tsv' % name), [name],
                  extra=(['-v'] if v else []) + (['-z', os.path.join(w2.ROOT, 'tools/port/data/fninfo.tsv')] if os.environ.get('MUSYX_SHARED_ORACLE') == '1' else []))
out = r.stdout.splitlines()
print('\n'.join(l for l in out if v or l.startswith(('FAIL', 'PASS', 'functions', 'differentials', 'CASE')))[-6000:])
