"""Register data-flow over the ROM-derived code images (static, ROM-only).

Flow(code).values(pc, reg) -> set of the values `reg` can hold at the instruction at `pc` (for a
jal/branch at `pc` its delay slot pc+4 is applied first, as on the CPU).

Method: classic reaching-definitions fixpoint over the control-flow graph of the enclosing
function, then the reaching definitions of `reg` are evaluated recursively.
  * CFG with MIPS delay slots: a conditional branch's delay slot flows to both the target and
    the fall-through; a branch-likely flows to its delay slot (taken) or past it (not taken);
    b / j / jr end their path after the delay slot.
  * a jal/jalr clobbers the caller-saved registers after its delay slot (value ('ret', target)).
  * stack slots `off(sp)` are tracked like registers (sw/sh/sb define them; lw from sp reads them).
  * the function entry defines every register as ('arg', name); only code reachable from the
    function entry contributes (unreachable branch-likely delay-slot copies are ignored).
Function extent = between consecutive jal targets (boot/game targets for all images, overlay
targets only within their own overlay), narrowed to the code after the previous `jr ra`+delay
slot and up to the next one (functions reached only through pointers).
Values: int constants (lui/addiu/ori/andi/addu/or/move/sll/srl/sra), ('mem', addr, opcode) for
loads from constant addresses, ('arg', reg), ('ret', target), ('unk', pc, text) otherwise.
"""
import bisect, struct

CALLER_SAVED = set(range(1, 16)) | {24, 25, 31}   # at, v0-v1, a0-a3, t0-t7, t8-t9, ra
REG = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
       's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
JR_RA = 0x03E00008


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


class Code:
    """One code image: base vram + big-endian words."""
    def __init__(self, name, base, data):
        self.name, self.base = name, base
        n = len(data) // 4
        self.w = list(struct.unpack('>%dI' % n, data[:4 * n]))
        self.n = n
        self.starts = []

    def idx(self, pc):
        return (pc - self.base) >> 2

    def set_starts(self, starts):
        self.starts = sorted(s for s in starts if 0 <= s - self.base < 4 * self.n)

    def func_range(self, i):
        pc = self.base + 4 * i
        st = self.starts
        k = bisect.bisect_right(st, pc) - 1
        lo = self.idx(st[k]) if k >= 0 else 0
        hi = self.idx(st[k + 1]) if k + 1 < len(st) else self.n
        for j in range(i - 1, lo, -1):
            if self.w[j] == JR_RA:
                lo = j + 2
                break
        for j in range(i, hi):
            if self.w[j] == JR_RA:
                hi = min(hi, j + 2)
                break
        return lo, hi


def branch(w):
    """-> (kind, offset_in_words_from_branch or None); kind in cond/likely/uncond/jump/jr/call/None"""
    op = w >> 26
    rs, rt = (w >> 21) & 31, (w >> 16) & 31
    off = s16(w & 0xFFFF) + 1
    if op == 4 and rs == 0 and rt == 0:
        return 'uncond', off
    if op in (4, 5, 6, 7):
        return 'cond', off
    if op in (0x14, 0x15, 0x16, 0x17):
        return 'likely', off
    if op == 1:
        if rt in (0, 1):
            return 'cond', off
        if rt in (2, 3):
            return 'likely', off
        if rt in (0x10, 0x11, 0x12, 0x13):
            return 'call', None
    if op == 0x11 and rs == 8:
        return ('likely' if rt & 2 else 'cond'), off
    if op == 2:
        return 'jump', None
    if op == 3:
        return 'call', None
    if op == 0 and (w & 0x3F) == 8:
        return 'jr', None
    if op == 0 and (w & 0x3F) == 9:
        return 'call', None
    return None, None


def dest(w):
    """General-purpose register (int) or stack slot ('sp', off) written by w, or None."""
    op = w >> 26
    rs, rt, rd = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    f = w & 0x3F
    if w == 0:
        return None
    if op == 0:
        if f in (8, 0x0C, 0x0D, 0x0F, 0x11, 0x13, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F):
            return None
        return rd or None
    if op == 3:
        return 31
    if op in (8, 9, 10, 11, 12, 13, 14, 15, 0x18, 0x19, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x30, 0x37, 0x1A, 0x1B):
        return rt or None
    if op in (0x10, 0x11, 0x12) and rs in (0, 1, 2):
        return rt or None
    if op in (0x28, 0x29, 0x2B) and rs == 29:
        return ('sp', s16(w & 0xFFFF))
    return None


class Flow:
    def __init__(self, code):
        self.c = code
        self.cache = {}

    def _analyse(self, lo, hi):
        key = (lo, hi)
        if key in self.cache:
            return self.cache[key]
        w = self.c.w
        n = hi - lo
        succ = [set() for _ in range(n)]
        clob = set()          # indices whose OUT applies a call clobber (delay slots of calls)
        for j in range(lo, hi):
            k, off = branch(w[j])
            r = j - lo
            if k is None:
                if r + 1 < n:
                    succ[r].add(r + 1)
                continue
            if r + 1 >= n:
                continue
            succ[r].add(r + 1)                     # into the delay slot
            ds = r + 1
            tgt = (j + off - lo) if off is not None else None
            if tgt is not None and not (0 <= tgt < n):
                tgt = None
            if k == 'cond':
                if ds + 1 < n: succ[ds].add(ds + 1)
                if tgt is not None: succ[ds].add(tgt)
            elif k == 'likely':
                if ds + 1 < n: succ[r].add(ds + 1)  # not taken: skip the delay slot
                if tgt is not None: succ[ds].add(tgt)
            elif k == 'uncond':
                if tgt is not None: succ[ds].add(tgt)
            elif k == 'call':
                if ds + 1 < n: succ[ds].add(ds + 1)
                clob.add(ds)
            # jump / jr: path ends after the delay slot
        # mark delay slots so the generic loop does not add a fall-through edge from them
        for j in range(lo, hi):
            k, _ = branch(w[j])
            if k is not None and j + 1 < hi:
                ds = j + 1 - lo
                if k in ('uncond', 'jump', 'jr', 'likely'):
                    succ[ds].discard(ds + 1)
        preds = [[] for _ in range(n)]
        for r in range(n):
            for s in succ[r]:
                preds[s].append(r)
        # reaching definitions: state = dict loc -> frozenset(def ids); def id = index (rel) |
        # ('call', rel) | 'entry'
        IN = [None] * n
        OUT = [None] * n
        work = [0]
        inq = {0}
        while work:
            r = work.pop(); inq.discard(r)
            st = {}
            if r != 0:
                live = [OUT[p] for p in preds[r] if OUT[p] is not None]   # unreachable preds ignored
                for o in live:
                    for loc, ds in o.items():
                        st[loc] = st.get(loc, frozenset()) | ds
                for loc in st:                     # absent on some path = still the entry value
                    if any(loc not in o for o in live):
                        st[loc] = st[loc] | {'entry'}
            IN[r] = st
            o = dict(st)
            d = dest(w[lo + r])
            if d is not None:
                o[d] = frozenset([r])
            if r in clob:
                for reg in CALLER_SAVED:
                    o[reg] = frozenset([('call', r - 1)])
            if o != OUT[r]:
                OUT[r] = o
                for s2 in succ[r]:
                    if s2 not in inq:
                        work.append(s2); inq.add(s2)
        res = (IN, OUT, clob)
        self.cache[key] = res
        return res

    def values(self, pc, reg):
        i = self.c.idx(pc)
        lo, hi = self.c.func_range(i)
        IN, OUT, clob = self._analyse(lo, hi)
        r = i - lo
        k, _ = branch(self.c.w[i])
        if k is not None and r + 1 < hi - lo:
            # state after the delay slot, before the call clobber / transfer
            st = dict(IN[r + 1] or {})
            d = dest(self.c.w[i + 1])
            if d is not None:
                st[d] = frozenset([r + 1])
        else:
            st = IN[r] or {}
        out = set()
        for df in st.get(reg, frozenset(['entry'])):
            out |= self._eval_def(lo, hi, df, reg, frozenset())
        return out

    def _src(self, lo, hi, r, loc, stack):
        if loc == 0:
            return {0}
        IN = self._analyse(lo, hi)[0]
        st = IN[r] or {}
        out = set()
        for df in st.get(loc, frozenset(['entry'])):
            out |= self._eval_def(lo, hi, df, loc, stack)
        return out

    def _eval_def(self, lo, hi, df, loc, stack):
        if df == 'entry':
            return {('arg', REG[loc] if isinstance(loc, int) else 'sp%+d' % loc[1])}
        if isinstance(df, tuple):
            j = df[1] + lo
            ww = self.c.w[j]
            t = ((ww & 0x3FFFFFF) << 2) | (self.c.base & 0xF0000000) if ww >> 26 == 3 else None
            return {('ret', t)}
        key = (df, loc)
        if key in stack:
            return set()
        stack = stack | {key}
        j = df + lo
        ins = self.c.w[j]
        pc = self.c.base + 4 * j
        op = ins >> 26
        rs, rt = (ins >> 21) & 31, (ins >> 16) & 31
        imm = ins & 0xFFFF
        f = ins & 0x3F
        src = lambda reg: self._src(lo, hi, df, reg, stack)
        out = set()
        if isinstance(loc, tuple):                     # store into a stack slot
            for v in src(rt):
                if op == 0x2B: out.add(v)
                elif isinstance(v, int): out.add(v & (0xFFFF if op == 0x29 else 0xFF))
                else: out.add(v)
            return out
        if op == 15:
            return {(imm << 16) & 0xFFFFFFFF}
        if op in (8, 9, 0x18, 0x19):
            for v in src(rs):
                out.add((v + s16(imm)) & 0xFFFFFFFF if isinstance(v, int) else ('unk', pc, 'addiu %+d on %r' % (s16(imm), v)))
            return out
        if op in (12, 13):
            for v in src(rs):
                out.add(((v | imm) if op == 13 else (v & imm)) if isinstance(v, int) else ('unk', pc, '%s 0x%X on %r' % ('ori' if op == 13 else 'andi', imm, v)))
            return out
        if op == 0 and f in (0x21, 0x25, 0x20, 0x2D):
            a, b = src(rs), src(rt)
            for x in a:
                for y in b:
                    if isinstance(x, int) and isinstance(y, int):
                        out.add(((x | y) if f == 0x25 else (x + y)) & 0xFFFFFFFF)
                    elif y == 0: out.add(x)
                    elif x == 0: out.add(y)
                    else: out.add(('unk', pc, 'sum of %r and %r' % (x, y)))
            return out
        if op == 0 and f in (0, 2, 3) and rs == 0:
            sh = (ins >> 6) & 31
            for v in src(rt):
                if isinstance(v, int):
                    out.add((v << sh) & 0xFFFFFFFF if f == 0 else (v >> sh if f == 2 else (s32(v) >> sh) & 0xFFFFFFFF))
                else:
                    out.add(('unk', pc, 'shift %d of %r' % (sh, v)))
            return out
        if op in (0x20, 0x21, 0x23, 0x24, 0x25):
            if rs == 29:
                return self._src(lo, hi, df, ('sp', s16(imm)), stack)
            for v in src(rs):
                out.add(('mem', (v + s16(imm)) & 0xFFFFFFFF, op) if isinstance(v, int) else ('unk', pc, 'load %+d via %r' % (s16(imm), v)))
            return out
        return {('unk', pc, '%08X' % ins)}


def images(img, patches=None):
    """Code objects for boot, game, ovl_a, ovl_b with function starts from jal targets.
    patches: {image name: {vram: word}} applied before analysis (mutation tests)."""
    import xref
    out = []
    for name, base, b in xref.segments(img):
        b = bytearray(b)
        for a, wv in (patches or {}).get(name, {}).items():
            struct.pack_into('>I', b, a - base, wv)
        out.append(Code(name, base, bytes(b)))
    OVL = 0x8038A400
    common, own = set(), {}
    for c in out:
        for wv in c.w:
            if wv >> 26 == 3:
                t = ((wv & 0x3FFFFFF) << 2) | 0x80000000
                if t < OVL: common.add(t)
                else: own.setdefault(c.name, set()).add(t)
    for c in out:
        c.set_starts(common | own.get(c.name, set()))
    return out


def fmt(v):
    if isinstance(v, int): return '0x%X' % v
    if v[0] == 'mem': return '*0x%08X' % v[1]
    if v[0] == 'ret': return 'ret(%s)' % ('0x%08X' % v[1] if v[1] else '?')
    if v[0] == 'arg': return 'arg(%s)' % v[1]
    return 'unk(%s)' % (v[2],)


def _defs(self, pc, reg):
    """Reaching definitions of reg at pc (before pc executes): list of def pcs, or ('entry',) /
    ('call', pc) markers."""
    i = self.c.idx(pc)
    lo, hi = self.c.func_range(i)
    IN = self._analyse(lo, hi)[0]
    st = IN[i - lo] or {}
    out = []
    for df in st.get(reg, frozenset(['entry'])):
        if df == 'entry': out.append(('entry',))
        elif isinstance(df, tuple): out.append(('call', self.c.base + 4 * (df[1] + lo)))
        else: out.append(self.c.base + 4 * (df + lo))
    return out


Flow.defs = _defs
