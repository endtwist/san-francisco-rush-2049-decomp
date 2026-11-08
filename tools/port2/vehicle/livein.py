#!/usr/bin/env python3
"""livein.py NAME... — registers live at function entry (backward dataflow over
the CFG, delay slots included; callee-saved spills to the stack and jal
clobbers handled). Non-o32 live-ins (s*, t*, fp, f20+, v*) mean an -O3 IPA
register parameter -> needs an argmap."""
import gzip, json, os, re, sys
import capstone
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
t = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
d = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
md.detail = True
CALLER_SAVED = {'at','v0','v1','a0','a1','a2','a3','t0','t1','t2','t3','t4','t5','t6','t7','t8','t9','ra'} | \
    {'f%d' % i for i in range(20)}
from capstone import mips as CM
STORES = {'sb','sh','sw','swc1','sdc1','swl','swr','sd','sdl','sdr'}
def regs(ins):
    ops = []
    mem = []
    for o in ins.operands:
        if o.type == CM.MIPS_OP_REG: ops.append(ins.reg_name(o.reg))
        elif o.type == CM.MIPS_OP_MEM: mem.append(ins.reg_name(o.mem.base))
    fix = lambda x: 'fp' if x == 's8' else ('f%s' % x[1:] if re.fullmatch(r'\$?f\d+', x) else x)
    ops = [fix(x.lstrip('$')) for x in ops]; mem = [fix(x.lstrip('$')) for x in mem]
    m = ins.mnemonic
    R, W = set(mem), set()
    if m in STORES or (m.startswith('b') and m != 'break') or m in ('jr', 'teq', 'tne'):
        R |= set(ops)
    elif m in ('mult', 'multu', 'div', 'divu', 'dmult', 'dmultu', 'ddiv', 'ddivu'):
        R |= set(ops); W |= {'hi', 'lo'}
    elif m in ('mfhi', 'mflo'):
        W |= set(ops[:1]); R |= {'hi' if m == 'mfhi' else 'lo'}
    elif m in ('mthi', 'mtlo'):
        R |= set(ops); W |= {'hi' if m == 'mthi' else 'lo'}
    elif m in ('mtc1', 'ctc1', 'dmtc1'):
        R |= set(ops[:1]); W |= set(ops[1:2])
    elif m.startswith('c.'):
        R |= set(ops); W |= {'fcc'}
    elif m == 'jalr':
        R |= set(ops[-1:]); W |= {'ra'}
    elif m in ('jal', 'j', 'nop', 'break', 'syscall'):
        pass
    else:
        W |= set(ops[:1]); R |= set(ops[1:])
    if m.startswith('bc1'):
        R = {'fcc'}
    R.discard('zero'); W.discard('zero')
    if m in ('sw', 'sdc1', 'swc1', 'sd') and mem == ['sp']:
        src = ops[0]
        if src.startswith('s') or src in ('fp', 'ra') or re.fullmatch(r'f(2[0-9]|3[01])', src):
            R.discard(src)
    if m.endswith('.d') or m in ('ldc1', 'sdc1') or m.startswith('cvt.d') or (m.startswith('cvt.') and m.endswith('.d')):
        for S in (R, W):
            for x in list(S):
                mm = re.fullmatch(r'f(\d+)', x)
                if mm and int(mm.group(1)) % 2 == 0: S.add('f%d' % (int(mm.group(1)) + 1))
    return R, W
def livein(name):
    if name in t:
        a, n = t[name]['addr'], t[name]['size']
    else:                       # ADDR:SIZE (static image etc.)
        a, n = int(name.split(':')[0], 16), int(name.split(':')[1], 0)
    ins = list(md.disasm(d[a & 0x1FFFFFFF:(a & 0x1FFFFFFF) + n], a))
    idx = {x.address: i for i, x in enumerate(ins)}
    N = len(ins)
    succ = [[] for _ in range(N)]
    use, dfn = [], []
    for i, x in enumerate(ins):
        R, W = regs(x)
        m = x.mnemonic
        if m in ('jal', 'jalr', 'bal'):
            W = W | CALLER_SAVED; R = R | ({'a0','a1','a2','a3'} & set())
        use.append(R); dfn.append(W)
    for i, x in enumerate(ins):
        m = x.mnemonic
        isbr = m.startswith('b') and m not in ('break',)
        likely = m.endswith('l') and isbr and m not in ('bal',)
        if i > 0 and ins[i-1].mnemonic.startswith(('b', 'j')) and ins[i-1].mnemonic not in ('break',) : pass
        if m == 'jr':
            succ[i] = [i + 1] if i + 1 < N else []   # delay slot, then exit
            continue
        if isbr or m == 'j':
            tgt = int(x.op_str.split(',')[-1].strip(), 0)
            s = [i + 1] if i + 1 < N else []
            succ[i] = s
            continue
        succ[i] = [i + 1] if i + 1 < N else []
    # model delay slot: branch at i -> slot i+1 -> {target, fallthrough i+2}
    slot_succ = {}
    for i, x in enumerate(ins):
        m = x.mnemonic
        if m == 'jr':
            slot_succ[i + 1] = []
        elif (m.startswith('b') and m != 'break') or m == 'j':
            tgt = int(x.op_str.split(',')[-1].strip(), 0)
            T = [idx[tgt]] if tgt in idx else []
            if m in ('j', 'b') or (m == 'beq' and x.op_str.startswith('$zero, $zero')):
                slot_succ[i + 1] = T
            elif m.endswith('l') and m != 'bal':
                succ[i] = [i + 1] + ([i + 2] if i + 2 < N else [])   # likely: slot only if taken
                slot_succ[i + 1] = T
            else:
                slot_succ[i + 1] = T + ([i + 2] if i + 2 < N else [])
    for k, v in slot_succ.items():
        if k < N: succ[k] = v
    live = [set() for _ in range(N)]
    ch = True
    while ch:
        ch = False
        for i in range(N - 1, -1, -1):
            out = set()
            for s in succ[i]: out |= live[s]
            new = use[i] | (out - dfn[i])
            if new != live[i]: live[i] = new; ch = True
    # stack-slot parameters: loads from the caller's frame (>= own frame size)
    # with no earlier store to that offset (linear order; good enough to flag)
    fs = 0
    if ins and ins[0].mnemonic == 'addiu' and ins[0].op_str.startswith('$sp, $sp, -'):
        fs = int(ins[0].op_str.split('-')[-1], 0)
    stored, slots = set(), set()
    for x in ins:
        mm = re.match(r'\$\w+, (0x[0-9a-f]+|\d+)\(\$sp\)$', x.op_str)
        if not mm or not fs:
            continue
        off = int(mm.group(1), 0)
        if off < fs:
            continue
        if x.mnemonic in STORES:
            stored.add(off)
        elif off not in stored and off - fs >= 16 or (off not in stored and x.mnemonic[0] == 'l'):
            slots.add('sp+%d' % (off - fs))
    return sorted(live[0] - {'sp', 'ra'}) + sorted(slots)
for nm in sys.argv[1:]:
    L = livein(nm)
    odd = [x for x in L if x not in ('a0','a1','a2','a3','f12','f13','f14','f15')]
    print('%-26s %-40s %s' % (nm, ','.join(L), ('IPA? ' + ','.join(odd)) if odd else ''))
