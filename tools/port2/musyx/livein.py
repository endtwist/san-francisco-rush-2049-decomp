"""tools/port2/musyx/livein.py — ROM live-in registers of a function (capstone CFG,
must-be-written forward dataflow). Used to decide whether a function really takes no
parameters (direct0 cases are only legitimate when the ROM reads no register input),
and to spot IPA register parameters (inputs outside a0-a3/f12/f14).
Ignored: zero, sp, ra, gp, k0, k1, at; stores of callee-saved registers to the stack
(prologue saves) are not reads."""
import gzip, os, capstone
from capstone import mips as CM

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
_D = None
IGN = {'zero', 'sp', 'ra', 'gp', 'k0', 'k1', 'at', 'pc', 'hi', 'lo', 'fcc0'}
SAVED = {'s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 'fp', 's8', 'ra'} | {'f%d' % i for i in range(20, 32)}


def image():
    global _D
    if _D is None:
        _D = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
    return _D


def livein(addr, size):
    d = image()
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
    md.detail = True
    p = addr & 0x1FFFFFFF
    ins = list(md.disasm(d[p:p + size], addr))
    idx = {x.address: i for i, x in enumerate(ins)}
    end = addr + size

    STORES = {'sb', 'sh', 'sw', 'sd', 'swc1', 'sdc1', 'swl', 'swr', 'sc', 'scd', 'sdl', 'sdr'}
    ALLREAD = STORES | {'mult', 'multu', 'div', 'divu', 'dmult', 'dmultu', 'ddiv', 'ddivu', 'jr', 'jalr',
                        'mtc1', 'ctc1', 'mthi', 'mtlo', 'teq', 'tne', 'tge', 'tlt', 'dmtc1'}

    def regs(x):
        out = []
        for o in x.operands:
            if o.type == CM.MIPS_OP_REG:
                out.append(('r', x.reg_name(o.reg)))
            elif o.type == CM.MIPS_OP_MEM:
                out.append(('m', x.reg_name(o.mem.base)))
        return out

    def rw(x):
        m = x.mnemonic
        ops = regs(x)
        R, W = set(), set()
        if m in ('mtc1', 'dmtc1', 'ctc1'):
            R = {ops[0][1]}; W = {ops[1][1]} if len(ops) > 1 else set()
        elif m.startswith('b') or m.startswith('c.') or m in ALLREAD:
            R = {r for _, r in ops}
            if m in STORES and len(ops) == 2 and ops[1] == ('m', 'sp') and ops[0][1] in SAVED:
                R = set()
            if m in ('jalr',):
                W = {'ra'}
        elif ops:
            W = {ops[0][1]} if ops[0][0] == 'r' else set()
            R = {r for _, r in ops[1:]}
            if m in ('mfhi', 'mflo'):
                R = set()
        if m in ('jal', 'jalr', 'bal'):
            W |= {'v0', 'v1', 'f0', 'f1', 'f2', 'f3'}
        # doubles: an even FPR used as a double also names its odd partner (ignored: reads of f12 cover it)
        return R - IGN, W - IGN

    def succ(i):
        x = ins[i]
        m = x.mnemonic
        br = m.startswith('b') and m not in ('break',) or m in ('j', 'jr')
        if not br:
            return [i + 1] if i + 1 < len(ins) else []
        # branch: delay slot i+1, then target and/or fallthrough i+2
        out = []
        likely = m.endswith('l') and m not in ('bal',)
        tgt = None
        if m == 'jr':
            if x.reg_name(x.operands[0].reg) == 'ra':
                return []
            # jump table: conservatively, any later instruction may be a target
            return [('ds', j) for j in range(i + 2, len(ins))]
        for o in x.operands:
            if o.type == CM.MIPS_OP_IMM:
                tgt = o.imm
        uncond = m in ('b', 'j') or (m == 'beq' and len(x.operands) == 3 and x.operands[0].reg == x.operands[1].reg)
        if tgt is not None and addr <= tgt < end and tgt in idx:
            out.append(('ds', idx[tgt]))
        if not uncond:
            out.append(('ds' if not likely else 'nods', i + 2))
        return out

    INF = None
    state = {0: frozenset()}
    work = [0]
    live = set()
    seen_in = {}
    while work:
        i = work.pop()
        if i >= len(ins):
            continue
        W = set(state[i])
        x = ins[i]
        R, Wi = rw(x)
        live |= R - W
        W |= Wi
        m = x.mnemonic
        nxt = succ(i)
        if nxt and isinstance(nxt[0], tuple):
            # delay slot executes (except on the not-taken path of a likely branch)
            ds = ins[i + 1] if i + 1 < len(ins) else None
            Rd, Wd = rw(ds) if ds else (set(), set())
            for kind, j in nxt:
                if kind == 'ds':
                    live |= Rd - W
                    S = frozenset(W | Wd)
                else:
                    S = frozenset(W)
                if j >= len(ins):
                    continue
                old = state.get(j)
                new = S if old is None else old & S
                if old != new:
                    state[j] = new
                    work.append(j)
            if m == 'jal' or m == 'jalr':
                pass
            continue
        if m in ('jal', 'jalr'):
            # call: delay slot then return to i+2
            ds = ins[i + 1]
            Rd, Wd = rw(ds)
            live |= Rd - W
            W |= Wd | {'v0', 'v1', 'f0', 'f2'}
            nxt = [i + 2]
        if m == 'j':
            ds = ins[i + 1] if i + 1 < len(ins) else None
            if ds is not None:
                live |= rw(ds)[0] - W
            continue
        for j in nxt:
            if j >= len(ins):
                continue
            S = frozenset(W)
            old = state.get(j)
            new = S if old is None else old & S
            if old != new:
                state[j] = new
                work.append(j)
    return sorted(live)


if __name__ == '__main__':
    import sys
    sys.path.insert(0, HERE)
    import gen as G
    for f in G.worklist():
        if len(sys.argv) > 1 and f['name'] not in sys.argv[1:]:
            continue
        print('%-28s %s' % (f['name'], ','.join(livein(f['addr'], f['size']))))
