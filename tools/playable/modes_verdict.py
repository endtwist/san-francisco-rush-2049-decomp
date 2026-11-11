#!/usr/bin/env python3
"""modes_verdict.py TABLE [KNOWN] — the --modes gate verdict (docs/076 sec. 5).

FAIL: any mode whose run ended in DIED / TIMEOUT or produced no summary ('?'),
and any race-mode script (race, stunt, obstacle, battle) that never reaches
the first race frame (state 0x200000), unless the (mode, kind) pair is listed
in KNOWN (default tools/playable/known_issues.txt) — then KNOWN.
Exit 1 on any FAIL."""
import os, sys
RACE_MODES = ('race', 'stunt', 'obstacle', 'battle')
tab = sys.argv[1]
known_p = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(__file__)), 'known_issues.txt')
known = {}
for ln in open(known_p):
    if ln.strip() and not ln.startswith('#'):
        c = ln.split(None, 3)
        known[(c[0], c[1])] = ' '.join(c[2:]).strip()
fails = 0
for ln in open(tab):
    c = ln.split()
    if len(c) < 9 or c[0] in ('mode', '#'):
        continue
    m, final, states = c[0], c[6], c[-1]
    issues = []
    if '(TIMEOUT)' in final: issues.append('TIMEOUT')
    elif '(DIED)' in final: issues.append('DIED')
    elif final == '?': issues.append('DIED')
    if m in RACE_MODES and '>200000' not in states: issues.append('NO_RACE_FRAME')
    for k in issues:
        if (m, k) in known:
            print('KNOWN %-10s %-14s %s' % (m, k, known[(m, k)]))
        else:
            print('FAIL  %-10s %-14s final=%s states=%s' % (m, k, final, states)); fails += 1
print('modes verdict: %s' % ('FAIL (%d)' % fails if fails else 'PASS'))
sys.exit(1 if fails else 0)
