#!/usr/bin/env python3
"""livein.py ADDR [ADDR...] [--dump PATH] [--calls] — the implicit interface of
ROM functions (docs/072): registers a function may read before writing them
(CFG backward liveness, delay slots and likely branches modelled, jump tables
followed), and the caller-frame stack words it reads (lw/lwc1 N(sp) with N at
or above its own frame). Front-end overlay statics do not follow o32: many take
s0/s1/fp/... from their caller and read the caller's outgoing-argument slots,
so a C port must make those explicit parameters.

A call to another function: its own live-ins are uses at the call site
(computed recursively for callees inside the overlay range, o32 a0-a3 /
f12 / f14 assumed for others), and it kills the caller-saved registers.
Analysis tool only; never part of the game."""
import os, re, sys
import capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mdis import load_dump, names  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
LOADS = {'lb', 'lbu', 'lh', 'lhu', 'lw', 'lwl', 'lwr', 'ld', 'ldl', 'ldr', 'lwu', 'lwc1', 'ldc1', 'll'}
STORES = {'sb', 'sh', 'sw', 'swl', 'swr', 'sd', 'sdl', 'sdr', 'swc1', 'sdc1', 'sc'}
BR2 = {'beq', 'bne', 'beql', 'bnel'}
BR1 = {'blez', 'bgtz', 'bltz', 'bgez', 'blezl', 'bgtzl', 'bltzl', 'bgezl', 'beqz', 'bnez', 'beqzl', 'bnezl'}
BRF = {'bc1t', 'bc1f', 'bc1tl', 'bc1fl'}
LIKELY = {'beql', 'bnel', 'blezl', 'bgtzl', 'bltzl', 'bgezl', 'bc1tl', 'bc1fl', 'beqzl', 'bnezl'}
CALLER_SAVED = {'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7', 't8', 't9',
                'hi', 'lo', 'fcc'} | {'f%d' % i for i in range(20)}
O32 = {'a0', 'a1', 'a2', 'a3', 'f12', 'f14'}
OVL = (0x8038A400, 0x803BB380)


def regs(op):
    return re.findall(r'\$(\w+)', op)


def norm(r):
    return {'s8': 'fp', '30': 'fp'}.get(r, r)


class Fn:
    def __init__(self, mem, addr, size):
        md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 + capstone.CS_MODE_BIG_ENDIAN)
        p = addr & 0x1FFFFFFF
        self.addr, self.size = addr, size
        self.ins = list(md.disasm(mem[p:p + size], addr))
        self.mem = mem
        self.frame = 0
        for i in self.ins[:12]:
            m = re.match(r'\$sp, \$sp, (-?0x[0-9a-f]+|-?\d+)$', i.op_str)
            if i.mnemonic == 'addiu' and m and int(m.group(1), 0) < 0:
                self.frame = -int(m.group(1), 0)
                break

    def w(self, a):
        p = a & 0x1FFFFFFF
        return int.from_bytes(self.mem[p:p + 4], 'big')


def use_def(i, frame, callee_live):
    mn, ops = i.mnemonic, i.op_str
    r = [norm(x) for x in regs(ops)]
    use, dfn, stack = set(), set(), []
    if mn in LOADS:
        dfn.add(r[0]); use.add(r[1])
        m = re.search(r'(-?0x[0-9a-f]+|-?\d+)\(\$sp\)', ops)
        if m and r[1] == 'sp' and int(m.group(1), 0) >= frame and frame:
            stack.append(int(m.group(1), 0) - frame)
        if mn in ('lwl', 'lwr', 'ldl', 'ldr'):
            use.add(r[0])
    elif mn in STORES:
        use.update(r)
    elif mn in BR2:
        use.update(r[:2])
    elif mn in BR1:
        use.add(r[0])
    elif mn in BRF:
        use.add('fcc')
    elif mn.startswith('c.'):
        use.update(r); dfn.add('fcc')
    elif mn in ('j', 'b', 'nop', 'break', 'sync', 'cache', 'syscall', 'eret'):
        pass
    elif mn in ('jal', 'bal'):
        use.update(callee_live); dfn.update(CALLER_SAVED)
    elif mn == 'jalr':
        use.add(r[-1]); use.update(O32); dfn.update(CALLER_SAVED)
    elif mn == 'jr':
        use.add(r[0])
    elif mn in ('mult', 'multu', 'div', 'divu', 'dmult', 'dmultu', 'ddiv', 'ddivu'):
        use.update(r[-2:]); dfn.update({'hi', 'lo'})
    elif mn in ('mfhi', 'mflo'):
        dfn.add(r[0]); use.add('hi' if mn == 'mfhi' else 'lo')
    elif mn in ('mthi', 'mtlo'):
        use.add(r[0]); dfn.add('hi' if mn == 'mthi' else 'lo')
    elif mn in ('mtc1', 'dmtc1'):
        use.add(r[0]); dfn.add(r[1])
    elif mn in ('mfc1', 'dmfc1'):
        dfn.add(r[0]); use.add(r[1])
    elif mn == 'ctc1':
        use.add(r[0])
    elif mn == 'cfc1':
        dfn.add(r[0])
    elif mn == 'lui':
        dfn.add(r[0])
    elif mn in ('move', 'neg', 'negu', 'not'):
        dfn.add(r[0]); use.update(r[1:])
    else:                                    # ALU / FPU: dst first
        if r:
            dfn.add(r[0]); use.update(r[1:])
    use.discard('zero'); dfn.discard('zero')
    return use, dfn, stack


def target(i):
    m = re.search(r'(0x[0-9a-f]+)$', i.op_str)
    return int(m.group(1), 16) if m else None


def analyse(mem, addr, size, nm, memo, depth=0):
    if addr in memo:
        return memo[addr]
    memo[addr] = (set(O32), [], set())          # recursion guard
    f = Fn(mem, addr, size)
    ins = f.ins
    idx = {i.address: k for k, i in enumerate(ins)}
    calls = set()
    callee_live = {}
    for i in ins:
        if i.mnemonic in ('jal', 'bal'):
            t = target(i)
            calls.add(t)
            if OVL[0] <= t < OVL[1] and t in nm and nm[t][1]:
                lv, st, _ = analyse(mem, t, nm[t][1], nm, memo, depth + 1)
                callee_live[i.address] = lv | O32
            else:
                callee_live[i.address] = set(O32)
    # successors (per instruction, delay slots: a branch at k has its slot k+1)
    n = len(ins)
    succ = [[] for _ in range(n)]
    k = 0
    while k < n:
        i = ins[k]
        mn = i.mnemonic
        if mn in BR2 | BR1 | BRF | {'b', 'j', 'jr'} and k + 1 < n:
            slot = k + 1
            t = target(i) if mn != 'jr' else None
            outs = []
            if mn == 'jr':
                if regs(i.op_str)[0] != 'ra':      # jump table: lui at,HI / addu at,at,r / lw r,LO(at) / jr r
                    hi = lo = None
                    for j in range(max(0, k - 6), k):
                        mm = re.match(r'\$at, (0x[0-9a-f]+)$', ins[j].op_str)
                        if ins[j].mnemonic == 'lui' and mm:
                            hi = int(mm.group(1), 16)
                        mm = re.match(r'\$\w+, (-?0x[0-9a-f]+)\(\$at\)', ins[j].op_str)
                        if ins[j].mnemonic == 'lw' and mm:
                            lo = int(mm.group(1), 16)
                    if hi is not None and lo is not None:
                        tab = ((hi << 16) + lo) & 0xFFFFFFFF
                        for e in range(64):
                            a = f.w(tab + 4 * e)
                            if a in idx:
                                outs.append(idx[a])
                            else:
                                break
            else:
                if t in idx:
                    outs.append(idx[t])
                if mn not in ('b', 'j') and slot + 1 < n:
                    if mn in LIKELY:
                        succ[k].append(slot + 1)      # not taken: the slot is skipped
                    else:
                        outs.append(slot + 1)
            succ[k].append(slot)
            succ[slot] = outs
            k += 2
            continue
        if k + 1 < n:
            succ[k].append(k + 1)
        k += 1
    # backward liveness to fixpoint; a callee-saved register stored to a
    # frame slot it is also reloaded from (save / restore pair) is a spill,
    # not a use
    UD = [use_def(i, f.frame, callee_live.get(i.address, O32)) for i in ins]
    CS = re.compile(r'\$(s[0-7]|s8|fp|f2[0-9]|f3[01]), (-?0x[0-9a-f]+|-?\d+)\(\$sp\)$')
    loads = {(norm(m.group(1)), int(m.group(2), 0)) for i in ins if i.mnemonic in ('lw', 'ldc1', 'lwc1')
             for m in [CS.match(i.op_str)] if m}
    for k, i in enumerate(ins):
        m = CS.match(i.op_str)
        if i.mnemonic in ('sw', 'sdc1', 'swc1') and m and (norm(m.group(1)), int(m.group(2), 0)) in loads:
            u, d, st = UD[k]
            UD[k] = (u - {norm(m.group(1))}, d, st)
    live_in = [set() for _ in range(n)]
    changed = True
    while changed:
        changed = False
        for k in range(n - 1, -1, -1):
            out = set()
            for s in succ[k]:
                out |= live_in[s]
            u, d, _ = UD[k]
            nv = u | (out - d)
            if nv != live_in[k]:
                live_in[k] = nv
                changed = True
    stack = sorted({s for _, _, st in UD for s in st})
    res = (live_in[0] - {'sp', 'ra'}, stack, calls)
    memo[addr] = res
    return res


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    dump = os.path.join(ROOT, 'dumps/m64ctl/menu_dl_main.bin')
    if '--dump' in sys.argv:
        dump = sys.argv[sys.argv.index('--dump') + 1]
        args.remove(dump)
    mem = load_dump(dump)
    nm = names()
    memo = {}
    for a in args:
        a = int(a, 16)
        if a not in nm or not nm[a][1]:
            print('0x%08X: size unknown' % a)
            continue
        lv, st, calls = analyse(mem, a, nm[a][1], nm, memo)
        odd = sorted(lv - O32)
        print('0x%08X %-28s frame 0x%-3X live-in %-28s %s%s' % (a, nm[a][0], Fn(mem, a, nm[a][1]).frame, ','.join(sorted(lv)),
              ('NON-O32 ' + ','.join(odd) + ' ') if odd else '', ('caller-stack +' + ',+'.join('0x%X' % s for s in st)) if st else ''))
        if '--calls' in sys.argv:
            for c in sorted(calls):
                print('      calls 0x%08X %s' % (c, nm.get(c, ('?', 0))[0]))


if __name__ == '__main__':
    main()
