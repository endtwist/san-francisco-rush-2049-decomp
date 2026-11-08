#!/usr/bin/env python3
"""regs_in.py NAME... — registers a function reads before writing them on its
straight-line entry path (until the first branch/jal), i.e. its likely register
parameters (o32 a0-a3/f12/f14, or IPA s*/t*/f* registers)."""
import capstone, gzip, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
t = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
d = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 | capstone.CS_MODE_BIG_ENDIAN)
import re
STORE = {'sb', 'sh', 'sw', 'swc1', 'sdc1', 'swl', 'swr'}
NODEST = STORE | {'mult', 'multu', 'div', 'divu', 'jr', 'jalr', 'mtc1', 'ctc1', 'c.lt.s', 'c.le.s', 'c.eq.s',
                  'c.lt.d', 'c.le.d', 'c.eq.d', 'mthi', 'mtlo', 'teq', 'tne'}
def regs_access(i):
    ops = [o.strip() for o in i.op_str.split(',')] if i.op_str else []
    regs = [re.findall(r'\$(\w+)', o) for o in ops]
    m = i.mnemonic
    if m.startswith('b') or m in NODEST:
        rd = [r for rs in regs for r in rs]
        if m == 'mtc1':
            return [regs[0][0]], [regs[1][0]]
        return rd, []
    if not regs:
        return [], []
    w = regs[0][:1]
    rd = [r for rs in regs[1:] for r in rs]
    if m in ('mfc1', 'cfc1'):
        return [regs[1][0]], [regs[0][0]]
    return rd, w
def scan(name):
    a, s = t[name]['addr'], t[name]['size']
    code = d[a & 0x1FFFFFFF:(a & 0x1FFFFFFF) + s]
    written, read = {'sp', 'zero', 'ra'}, []
    stop = None
    for i in md.disasm(code, a):
        rr, ww = regs_access(i)
        for r in rr:
            n = r
            if n not in written and n not in read and not (i.mnemonic == 'sw' and n in ('s0','s1','s2','s3','s4','s5','s6','s7','fp','ra') and 'sp' in i.op_str) \
               and not (i.mnemonic == 'sdc1' and 'sp' in i.op_str):
                read.append(n)
        for r in ww:
            written.add(r)
        if stop is not None and i.address >= stop:
            break
        if i.mnemonic in ('j', 'jal', 'jr', 'jalr') or i.mnemonic.startswith('b'):
            stop = i.address + 4      # include the delay slot
    return read
for n in sys.argv[1:]:
    print('%-24s %s' % (n, ' '.join(scan(n))))
