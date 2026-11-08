#!/usr/bin/env python3
"""tools/port2/ui/mipsdis.py — MIPS disassembly (capstone) of a game function from
the race_t1 fixture image, plus a ROM-arity check (which o32 argument
registers a0-a3 / f12 / f14 are read before written on some path from entry).

  mipsdis.py NAME|ADDR            disassembly (jal targets named from functable)
  mipsdis.py --args NAME|ADDR     arg registers live at entry
  mipsdis.py --args-all           arity for every function of the ui batch
"""
import gzip, json, os, sys
import capstone
from capstone import mips as M

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../..'))
FT = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
BYADDR = {v['addr']: k for k, v in FT.items()}
_IMG = None


def img():
    global _IMG
    if _IMG is None:
        _IMG = gzip.open(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz')).read()
    return _IMG


def resolve(x):
    if x in FT:
        return FT[x]['addr'], FT[x]['size']
    a = int(x, 16)
    n = BYADDR.get(a)
    return a, (FT[n]['size'] if n else 256)


def insns(addr, size):
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
    md.detail = True
    p = addr & 0x1FFFFFFF
    return list(md.disasm(img()[p:p + size], addr))


def show(addr, size):
    for i in insns(addr, size):
        s = '%08X: %s %s' % (i.address, i.mnemonic, i.op_str)
        if i.mnemonic in ('jal', 'j'):
            t = i.operands[0].imm
            s += '    <%s>' % BYADDR.get(t, '?')
        print(s)


ARGS = ['a0', 'a1', 'a2', 'a3', 'f12', 'f13', 'f14', 'f15',
        's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 'v0', 'v1', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
        't8', 't9', 'at', 'fp', 'gp'] + ['f%d' % i for i in range(32) if i not in (12, 13, 14, 15)]
STORES = {'sb', 'sh', 'sw', 'swc1', 'sdc1', 'swl', 'swr', 'sd'}
READ_ALL = {'mult', 'multu', 'div', 'divu', 'jr', 'mthi', 'mtlo', 'teq', 'tne'}


def access(i):
    """(read names, written names) — capstone 5 has no MIPS regs_access."""
    m = i.mnemonic
    regs = [i.reg_name(op.reg) for op in i.operands if op.type == M.MIPS_OP_REG]
    mem = [i.reg_name(op.mem.base) for op in i.operands if op.type == M.MIPS_OP_MEM]
    rd, wr = set(mem), set()
    if m in STORES:
        # saving a callee-saved register to the frame is not a use
        if mem == ['sp'] and regs and (regs[0][0] == 's' and regs[0] != 'sp' or regs[0] == 'fp' or
                                       regs[0] in ('f20', 'f22', 'f24', 'f26', 'f28', 'f30', 'f21', 'f23', 'f25', 'f27', 'f29', 'f31')):
            return set(), set()
        rd |= set(regs)
    elif m.startswith('b') and m not in ('bal', 'bgezal', 'bltzal') or m in READ_ALL or m.startswith('c.'):
        rd |= set(regs)
    elif m in ('mtc1', 'ctc1', 'dmtc1'):
        rd.add(regs[0]); wr |= set(regs[1:])
    elif m in ('jal', 'j', 'nop'):
        pass
    elif regs:
        wr.add(regs[0]); rd |= set(regs[1:])
    for r in i.regs_read:
        rd.add(i.reg_name(r))
    for r in i.regs_write:
        wr.add(i.reg_name(r))
    def norm(x):
        return {('f%d' % (int(r[1:]) & ~1)) if False else r for r in x}
    rd.discard('zero'); wr.discard('zero')
    return rd, wr


def regname(md, r):
    return md.reg_name(r)


def live_args(addr, size):
    """forward walk over all paths: an arg register read before any write.
    Delay slots handled by treating branch+slot as a unit."""
    ins = insns(addr, size)
    idx = {i.address: k for k, i in enumerate(ins)}
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_BIG_ENDIAN)
    live = set()
    seen = {}
    work = [(0, frozenset())]
    while work:
        k, written = work.pop()
        while k < len(ins):
            key = (k, written)
            if key in seen:
                break
            seen[key] = 1
            i = ins[k]
            rn, wn = access(i)
            for a in ARGS:
                if a in rn and a not in written:
                    live.add(a)
            m = i.mnemonic
            if m in ('jal', 'jalr', 'bal', 'bgezal', 'bltzal'):
                # delay slot first, then the callee clobbers argument registers
                sw = set()
                if k + 1 < len(ins):
                    s = ins[k + 1]
                    sr, sw = access(s)
                    for a in ARGS:
                        if a in sr and a not in written:
                            live.add(a)
                written = frozenset(written | sw | set(ARGS[:8]) | {'v0', 'v1', 'at', 'f0', 'f1', 'f2', 'f3'})
                k += 2
                continue
            written = frozenset(written | wn)
            if m in ('jr',) or (m == 'j' and False):
                # return / jump table: process delay slot, stop
                if k + 1 < len(ins):
                    s = ins[k + 1]
                    sr, sw = access(s)
                    for a in ARGS:
                        if a in sr and a not in written:
                            live.add(a)
                break
            if m.startswith('b') or m == 'j':
                tgt = None
                for op in i.operands:
                    if op.type == M.MIPS_OP_IMM:
                        tgt = op.imm
                slot_w = written
                if k + 1 < len(ins):
                    s = ins[k + 1]
                    sr, sw = access(s)
                    for a in ARGS:
                        if a in sr and a not in written:
                            live.add(a)
                    slot_w = frozenset(written | sw)
                likely = m.endswith('l') and m not in ('bal',)
                if tgt is not None and tgt in idx:
                    work.append((idx[tgt], slot_w))
                if m in ('b', 'j') or (m == 'beq' and i.op_str.startswith('$zero, $zero')):
                    break
                # fallthrough (likely: slot not executed on fallthrough)
                written = written if likely else slot_w
                k += 2
                continue
            k += 1
    order = [a for a in ARGS if a in live]
    return order


def worklist():
    out = []
    for l in open(os.path.join(ROOT, 'tools/port2/batches/ui.txt')):
        if l.startswith('0x'):
            t = l.split()
            out.append((int(t[0], 16), t[1], int(t[2])))
    return out


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == '--args-all':
        for addr, n, sz in worklist():
            print('%-26s %s' % (n, ','.join(live_args(addr, sz)) or '-'))
    elif a[0] == '--args':
        print(','.join(live_args(*resolve(a[1]))) or '-')
    else:
        show(*resolve(a[0]))


def callers(addr):
    """jal sites of addr in the game image (word scan) -> list of site addresses."""
    lo = min(v['addr'] for v in FT.values())
    hi = max(v['addr'] + v['size'] for v in FT.values())
    d = img()
    w = 0x0C000000 | ((addr >> 2) & 0x3FFFFFF)
    pat = w.to_bytes(4, 'big')
    out = []
    p = d.find(pat, lo & 0x1FFFFFFF, hi & 0x1FFFFFFF)
    while p >= 0:
        if p % 4 == 0:
            out.append(0x80000000 | p)
        p = d.find(pat, p + 1, hi & 0x1FFFFFFF)
    return out


def ret_used(addr):
    """does any caller read v0 (or f0) after the call before writing it?
    -> set of {'v0','f0'} read; linear scan of up to 24 instructions after the
    delay slot, stopping at the first write or control transfer."""
    used = set()
    for site in callers(addr):
        ins = insns(site + 8, 4 * 24)
        for reg in ('v0', 'f0'):
            for i in ins:
                rd, wr = access(i)
                if reg in rd:
                    used.add(reg)
                    break
                if reg in wr or i.mnemonic in ('jr', 'jal', 'jalr', 'j') or i.mnemonic.startswith('b'):
                    break
    return used


def rom_callees(addr, size):
    """jal targets, and j targets outside the function (tail calls)."""
    out = set()
    for i in insns(addr, size):
        if i.mnemonic in ('jal', 'j'):
            t = i.operands[0].imm
            if i.mnemonic == 'jal' or not (addr <= t < addr + size):
                out.add(t)
    return out
