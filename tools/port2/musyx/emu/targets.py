#!/usr/bin/env python3
"""tools/port2/musyx/emu/targets.py [EVERY] [MAX] — w2cap targets for every musyx worklist
function that has no PASS/FAIL verdict in the last test.sh report (UNTESTED / NOT BUILT)."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE)); sys.dont_write_bytecode = True
import w2, gen as G
every = int(sys.argv[1]) if len(sys.argv) > 1 else 53
mx = int(sys.argv[2]) if len(sys.argv) > 2 else 6
rp = w2.read_report(os.path.join(w2.BUILD, 'test', 'report.tsv'))
print('# ADDR NAME MAXCAP SKIP EVERY — musyx functions without a verdict')
for f in G.worklist():
    r = rp.get(f['name'])
    if r and r['verdict'] in ('PASS', 'FAIL', 'KFAIL', 'XPASS'):
        continue
    print('%08X %s %d 0 %d' % (f['addr'], f['name'], mx, every))
