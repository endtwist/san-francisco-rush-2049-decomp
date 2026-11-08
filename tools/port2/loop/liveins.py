#!/usr/bin/env python3
"""tools/port2/loop/liveins.py NAME... — registers a function reads before it
writes them (linear scan in address order; a quick IPA-parameter detector:
anything beyond a0-a3/f12/f14/sp/ra/zero is a non-o32 input)."""
import re, subprocess, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
for n in sys.argv[1:]:
    out = subprocess.run([sys.executable, '-B', os.path.join(HERE, 'mdis2.py'), n], capture_output=True, text=True).stdout
    written, live = set(), []
    for line in out.splitlines():
        m = re.match(r'(\w+): (\S+)\s*(.*?)(  ;.*)?$', line)
        if not m:
            continue
        mn, ops = m.group(2), m.group(3)
        regs = re.findall(r'\$(\w+)', ops)
        if not regs:
            continue
        stores = mn.startswith(('s', 'b', 'mtc1', 'jr')) and not mn.startswith(('sll', 'srl', 'sra', 'slt', 'sub', 'sltu', 'seb', 'seh'))
        if mn in ('sw', 'sd', 'swc1', 'sdc1') and regs[-1] == 'sp' and \
                re.match(r'(s[0-8]|fp|ra|31|f2[0-9]|f3[01])$', regs[0]):
            continue                       # callee-saved register spill, not a use
        if mn in ('mtc1',):
            dst, src = [regs[1]], [regs[0]]
        elif stores or mn.startswith('c.') or mn in ('mult', 'multu', 'div', 'divu', 'jalr'):
            dst, src = [], regs
        else:
            dst, src = regs[:1], regs[1:]
        for r in src:
            if r not in written and r not in live and r not in ('zero', 'sp', 'ra'):
                live.append(r)
        written.update(dst)
        if mn == 'jal':
            written.update(['v0', 'v1', 'f0', 'a0', 'a1', 'a2', 'a3'])
    odd = [r for r in live if r not in ('a0', 'a1', 'a2', 'a3', 'f12', 'f14')]
    print('%-26s live-in: %-30s %s' % (n, ','.join(live), ('NON-O32: ' + ','.join(odd)) if odd else ''))
