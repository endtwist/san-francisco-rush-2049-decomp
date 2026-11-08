#!/usr/bin/env python3
"""mdis2.py NAME|ADDR [DUMP] — capstone MIPS disassembly of a game function (size
from functable) over a fixture dump (default race_t1). Annotations: jal
targets named; registers holding a constant (lui / addiu / ori chains, tracked
linearly; cleared on other writes and caller-saved regs at calls) resolve
loads/stores/address formation to absolute addresses (+ symbol, + float value
for lwc1). Linear tracking: an annotation after a branch target can be stale."""
import gzip, json, os, re, struct, sys
import capstone
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/port')); sys.dont_write_bytecode = True
import port as P
P.SYMS = P.load_symbols()
rev = {}
for k, v in P.SYMS.items(): rev.setdefault(v, k)
t = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
arg = sys.argv[1]
if arg in t: a, n = t[arg]['addr'], t[arg]['size']
else:
    a = int(arg, 16); n = next((v['size'] for v in t.values() if v['addr'] == a), 256)
dp = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')
d = gzip.open(dp).read() if dp.endswith('.gz') else open(dp, 'rb').read()
code = d[a & 0x1FFFFFFF:(a & 0x1FFFFFFF) + n]
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
CS = {'at','v0','v1','a0','a1','a2','a3','t0','t1','t2','t3','t4','t5','t6','t7','t8','t9'}
val = {}
pend_clear = False
def nm(v): return rev.get(v, '')
for ins in md.disasm(code, a):
    s, m = ins.op_str, ins.mnemonic
    note = ''
    ops = [x.strip() for x in s.split(',')]
    dst = ops[0].lstrip('$') if ops and ops[0].startswith('$') else None
    mem = re.match(r'\$?(\w+), (-?0x[0-9a-f]+|-?\d+)\(\$(\w+)\)$', s)
    newval = None
    if m == 'lui':
        newval = int(ops[1], 0) << 16
    elif m in ('addiu', 'ori') and len(ops) == 3 and ops[1].lstrip('$') in val:
        b = val[ops[1].lstrip('$')]; imm = int(ops[2], 0)
        newval = (b + imm) & 0xFFFFFFFF if m == 'addiu' else (b | (imm & 0xFFFF))
        note = '= 0x%08X %s' % (newval, nm(newval))
    elif m == 'move' and ops[1].lstrip('$') in val:
        newval = val[ops[1].lstrip('$')]
    if mem and mem.group(3) in val:
        v = (val[mem.group(3)] + int(mem.group(2), 0)) & 0xFFFFFFFF
        fl = ''
        if m == 'lwc1':
            fl = ' (%g)' % struct.unpack('>f', d[v & 0x1FFFFFFF:(v & 0x1FFFFFFF) + 4])[0]
        note = '@ 0x%08X %s%s' % (v, nm(v), fl)
    if m in ('jal', 'j'):
        note = nm(int(s, 0))
    if m == 'mtc1' and ops[0].lstrip('$') in val:
        note = '(%g)' % struct.unpack('>f', struct.pack('>I', val[ops[0].lstrip('$')]))[0]
    print('%08X: %-8s %-28s %s' % (ins.address, m, s, ('; ' + note) if note else ''))
    # update tracking (stores/branches do not write their first operand)
    writes = dst and not (m.startswith('s') and mem) and not m.startswith('b') and m not in ('jr', 'mtc1', 'jal', 'j', 'nop') \
        and not m.startswith('c.') and not m.startswith('swc') and not m.startswith('sdc')
    if pend_clear:
        for r in CS: val.pop(r, None)
        pend_clear = False
    if writes:
        if newval is not None: val[dst] = newval
        else: val.pop(dst, None)
    if m in ('jal', 'jalr'):
        pend_clear = True          # after the delay slot
