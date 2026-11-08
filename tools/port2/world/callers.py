#!/usr/bin/env python3
"""callers.py NAME... — jal sites of NAME in the game image (race_t1 fixture), with the
enclosing function (functable) and the 6 instructions before each call (arg setup)."""
import capstone, gzip, json, os, sys, bisect
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
t = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
fs = sorted((v['addr'], v['size'], k) for k, v in t.items())
starts = [f[0] for f in fs]
d = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 | capstone.CS_MODE_BIG_ENDIAN)
lo, hi = fs[0][0], fs[-1][0] + fs[-1][1]
for n in sys.argv[1:]:
    a = t[n]['addr']
    w = (3 << 26) | ((a >> 2) & 0x3FFFFFF)
    pat = w.to_bytes(4, 'big')
    print('== %s 0x%08X' % (n, a))
    i = (lo & 0x1FFFFFFF)
    while True:
        i = d.find(pat, i, hi & 0x1FFFFFFF)
        if i < 0:
            break
        if i % 4 == 0:
            pc = 0x80000000 | i
            k = bisect.bisect_right(starts, pc) - 1
            par = fs[k][2] if k >= 0 and pc < fs[k][0] + fs[k][1] else '?'
            ins = list(md.disasm(d[i - 24:i + 8], pc - 24))
            print('  %08X in %s: %s' % (pc, par, ' | '.join('%s %s' % (x.mnemonic, x.op_str) for x in ins)))
        i += 4
