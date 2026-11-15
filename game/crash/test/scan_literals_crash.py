#!/usr/bin/env python3
"""scan_literals_crash.py — no ROM-derived literal tables or constants in gamecore/crash
(docs/056 sec. 9, docs/078): the checks of gamecore/physics/test/scan_literals.py (float
literals must be lui-buildable, no literal tables, no packed constants), run over every
.c/.h of gamecore/crash (test/ excluded). Exit 1 on any finding."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
GC = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(GC, 'physics', 'test'))
import scan_literals as sl
sl.DIRS = [os.path.join(GC, 'crash')]
if not sl.selftest():
    print('FAIL scan_literals selftest'); sys.exit(1)
found, n = [], 0
for p in sl.files():
    n += 1
    found += sl.scan_text(open(p).read(), os.path.relpath(p, GC))
for f in found: print('FAIL ' + f)
print('%s scan_literals: %d files in gamecore/crash, %d findings' % ('PASS' if not found else 'FAIL', n, len(found)))
sys.exit(1 if found else 0)
