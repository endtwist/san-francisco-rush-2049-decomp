#!/usr/bin/env python3
"""Estimate which o32 argument registers a function consumes (read-before-write
scan over the function body in address order). usage: argscan.py dump addr..."""
import sys, os, json, re
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rdram
from capstone import Cs, CS_ARCH_MIPS, CS_MODE_MIPS64, CS_MODE_BIG_ENDIAN
from capstone.mips import MIPS_OP_REG, MIPS_OP_MEM
syms = json.load(open('/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'))
size = {f['vram']: f['size'] for s in syms for f in s['functions'] if s['name'] in ('main', 'ovl1', 'boot')}
md = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_BIG_ENDIAN); md.detail = True
ARGS = ['a0', 'a1', 'a2', 'a3', 'f12', 'f14', 'f13', 'f15']
def scan(r, a):
    n = size.get(a, 0x200)
    code = r.slice(a, n)
    written = set(); used = []
    for ins in md.disasm(code, a):
        m = ins.mnemonic; ops = [o.strip() for o in ins.op_str.split(',')] if ins.op_str else []
        regs = [re.findall(r'\$(\w+)', o) for o in ops]
        flat = [x for g in regs for x in g]
        allsrc = m in ('sw','sh','sb','swc1','sdc1','swl','swr','beq','bne','beql','bnel','blez','bgtz','bltz','bgez',
                       'blezl','bgtzl','bltzl','bgezl','jr','jalr','mult','multu','div','divu','mtc1','ctc1','c.lt.s','c.le.s',
                       'c.eq.s','c.lt.d','c.le.d','c.eq.d','beqz','bnez','beqzl','bnezl','mthi','mtlo','teq')
        if m == 'mtc1': src = regs[0]; dst = regs[1]
        elif allsrc: src = flat; dst = []
        else: src = [x for g in regs[1:] for x in g]; dst = regs[0] if regs else []
        if m == 'lw' and '($sp)' in ins.op_str:
            mm = re.search(r'(0x[0-9a-f]+|\d+)\(\$sp\)', ins.op_str)
            if mm and int(mm.group(1),0) >= 0x10: used.append('stk+' + mm.group(1))
        for x in src:
            if x in ARGS and x not in written and x not in used: used.append(x)
        for x in dst: written.add(x)
        if m in ('jal', 'jalr'):
            written.update(['a0','a1','a2','a3','f12','f14','v0','f0'])
    return used
if __name__ == "__main__":
    r = rdram.load(sys.argv[1])
    for x in sys.argv[2:]:
        a = int(x, 16)
        print("%08X size=%s uses=%s" % (a, size.get(a, "?"), scan(r, a)))
