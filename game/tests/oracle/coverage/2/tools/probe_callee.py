#!/usr/bin/env python3
"""probe_callee.py NAME [N] — real arguments NAME receives in its captured
contexts (stock test/cases.txt + coverage/2/cases_capture.txt), via argprobe.
Output: dump-placeholder parent | a0 a1 a2 a3 sp+16 sp+20 sp+24 f12 f14 ..."""
import json, os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); COV = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(COV, '../../../../..'))
B = os.path.join(os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'game-build')), 'ported')
AP = os.environ.get('ARGPROBE', os.path.join(B, 'cov2', 'argprobe'))
table = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
name = sys.argv[1]; n = int(sys.argv[2]) if len(sys.argv) > 2 else 6
seen = 0
for f in (os.path.join(ROOT, 'game/tests/oracle/test/cases.txt'), os.path.join(COV, 'cases_capture.txt')):
    for l in open(f):
        p = l.split()
        if len(p) > 4 and p[0] == 'capture' and p[1] == name:
            d = p[2].replace('${ROOT}', ROOT).replace('${M64CTL}', os.environ.get('M64CTL', '/tmp/m64ctl')) \
                .replace('${COV2VAR}', os.path.join(B, 'cov2', 'variants'))
            if not os.path.exists(d):
                continue
            r = subprocess.run([AP, d, p[3], '%08X' % table[name]['addr'], '3'], capture_output=True, text=True)
            for line in r.stdout.splitlines():
                print(p[2].split('/')[-1], p[3], '|', line)
            seen += 1
            if seen >= n:
                sys.exit(0)
