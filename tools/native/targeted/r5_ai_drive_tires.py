#!/usr/bin/env python3
"""r5_ai_drive_tires.py CASES -- the cases that cover `dif < 2` of ai_drive at dif == 2 with a slipping tire.

At difficulty 2 and 3 the function never reads the two tire slip flags (the `dif < 2 &&` short-circuits), so a case recorded by the reference
has no word for them and the replay holds 0 there: the mutant `dif <= 2`, which does read them, would see 0 and behave like the original. This step
appends, to the cases of targeted/800E4B58.dcc whose difficulty byte is 2 or 3, copies with the tire 0 flag (car + 0x488) at 40, and with the tire 1
flag (car + 0x4E4) at 40: words the original does not touch (entry equal to exit), added to the touched-word list. The unconverted port has to pass
them (diffcheck without --state), the native code is replayed on them like any case. Run after seed_cases.py r5_ai_drive.py.
"""
import copy
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dcc_lib as D

DIF = 0x1543C8


def main():
    path = os.path.join(sys.argv[1], 'targeted', '800E4B58.dcc')
    cases = D.read(path)
    cases = [c for c in cases if not c.get('r5_tires')]
    out = list(cases)
    seen = set()
    for c in cases:
        W = {a: (e, x) for a, e, x in c['w']}
        if DIF not in W or (W[DIF][0] >> 24) < 2:
            continue
        car = c['args'][0][1] & 0x1FFFFFFF
        for off in (0x488, 0x4E4):
            if ((car + off) & ~3) in W:
                continue
            n = copy.deepcopy(c)
            n['w'].append([(car + off) & ~3, 40 << 24, 40 << 24])
            key = (repr(n['w']), repr(n['kids']))
            if key in seen:
                continue
            seen.add(key)
            if len(out) - len(cases) >= 80:
                break
            out.append(n)
    D.write(path, out)
    print('r5_ai_drive_tires: %d cases -> %d' % (len(cases), len(out)))


main()
