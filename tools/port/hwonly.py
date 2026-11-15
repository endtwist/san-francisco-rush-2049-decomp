#!/usr/bin/env python3
"""hwonly.py — HWONLY branch outcomes (docs/056 sec. 9 "Hardware-only branches", owner decision
2026-11-11; batch 12 integration, docs/070).

A ROM conditional-branch outcome is HWONLY when it depends solely on a hardware status the emulator / oracle
never produces (PI/SI error bits, DMA-busy waits), or when it is an explicit trap check whose triggering condition
is PROVABLY unreachable (batch 12 audit). A divide check by itself is not hardware-only: whether IDO's
`break 7` (divisor == 0) or its overflow test (divisor == -1, then numerator == INT_MIN -> `break 6`) runs
depends on data, so a trap outcome becomes a row only when the Prover below shows it can never run. Tagged
outcomes leave the branch-outcome denominator (V2 bar: >= 80 % of the remaining outcomes); everything else
must still meet the bars. Mutants inside a tagged arm leave the mutation denominator: the wave-1 / wave-2
mutation passes (tools/port/mutgate.py, mutgate_w2.py) only mutate executed C lines, so a never-executed arm
has no mutants already; the compiler-inserted trap checks have no C counterpart at all. No row is ever an
outcome an oracle run of the gate covered (scan drops and reports such a row).

ONE file lists every exclusion: tools/port/data/hwonly.tsv
    addr  branch_pc  outcome  reason  method
  addr      function entry (ROM vaddr), branch_pc the conditional branch, outcome taken | fallthrough
  method    trap-break/P   the outcome's next instruction (nops skipped) is `break` (IDO divide-by-zero check
                           `bnez d,+2; nop; break 7`, or the overflow check's `bne n,INT_MIN; nop; break 6`)
                           AND it is proven never to run; P = the proof, written out in `reason`:
                             const  the tested register is a constant that fails the trap condition
                             guard  a dominating branch outcome (or an earlier check of the same divisor,
                                    whose trap ends execution) excludes the trap condition on every path
                             range  the register's value range from its definitions (lbu/lhu/andi/slt/
                                    srl/addiu ...) excludes it (e.g. lhu + 1 is never 0, never -1)
                             arm    the branch itself is unreachable (inside a proven-infeasible arm)
            trap-ovf/P     IDO's signed-divide overflow idiom `li at,-1; bne d,at,L; lui at,0x8000; bne n,at,L;
                           nop; break 6; L:` - the fall-through of `bne d,at` (divisor == -1), proven never to
                           run (P as above: the divisor is proven != -1)
            hwreg          mechanical: backward dependency trace of the branch condition ends ONLY in loads
                           of a PI/SI/SP/AI DMA-status register (KSEG1 0xA4xxxxxx: PI_STATUS, SI_STATUS,
                           SP_STATUS / SP_DMA_BUSY / SP_DMA_FULL, AI_STATUS) masked to busy / error bits
            fpe            mechanical (batch 15 lane G, docs/109): IDO float->int conversion flag test (`ctc1 r,$31`; cvt.w /
                           trunc.w ...; `cfc1 x,$31`; `andi x,x,0x78`; `beq(l)/bne(l) x,$zero`): the flags-set outcome needs
                           the conversion to set O/V, but the R4300 traps (Unimplemented Operation) instead; owner rule
                           2026-11-13 (float->int overflow = HWONLY)
            arm            mechanical: the branch lies inside an arm that is reachable ONLY through an
                           outcome tagged above (CFG of the function with the tagged edges removed);
                           both of its outcomes go
            written        a reason written by hand (kept verbatim by `scan`; the only non-mechanical rows)
  Trap checks whose condition is data-dependent are NOT rows: they stay in the denominator (scan prints how
  many). Prover assumptions: `break` ends execution; callees preserve $s0-$s7/$fp/$sp/$gp (o32 ABI); the
  function is entered only at its first instruction.

  hwonly.py scan [--gcb DIR] [--fe10 FILE]   -> rewrites tools/port/data/hwonly.tsv: every function with a row
        in an uncovered-branch list of the last gate run ($GCB/ported/branches_unexecuted.txt,
        $GCB/wave2-*/*/evidence/branches_unexecuted.txt, $GCB/fe10-test/branches_unexecuted.txt) is
        scanned whole (all its branches, independent of what was covered); `written` rows are kept.
        Refuses (exit 2, hwonly.tsv untouched) when DIR lacks the uncovered-branch list of a part that has
        mechanical rows (wave1, wave2/<batch>, fe10; part of a function = its tools/coverage/data/evidence.tsv
        row, fe10 for the rest): a partial build dir would silently delete those rows (docs/127 sec. 7).
  hwonly.py show ADDR                         -> the rows of one function

Library (tools/port/report.py, dumps/fe12/rows.py, tools/coverage/reachmap.py):
  load() -> {addr: {(pc, outcome): (reason, method)}}
  uncovered_outcomes(kind) -> the outcomes an oracle -C / -c line kind names
  excluded(addr, uncovered) -> number of tagged outcomes of addr that are uncovered (a tagged outcome the
        oracle DID cover is not excluded: the emulator produced it, so the tag is contradicted and counted
        in `contradicted(...)`)
Code bytes: de-swapped RDRAM dumps (static + ovl1: gamecore/frontend/fixtures/track.bin.gz, else car.bin.gz;
ovl2: gamecore/battle/fixtures/battle_start.bin.gz). Analysis tool only (local dumps; the TSV is the record)."""
import glob, gzip, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
TSV = os.path.join(HERE, 'data/hwonly.tsv')
OVL_LO = 0x8038A400
COLS = ['addr', 'branch_pc', 'outcome', 'reason', 'method']

# KSEG1 hardware status registers and the bits that are DMA-busy / error status (never produced by the
# oracle's mipsi: every KSEG1 read returns 0, gamecore/ported/rt/mipsi.c addr_ok)
HWREG = {
    0xA4600010: ('PI_STATUS', 0x7),          # DMA busy | IO busy | error
    0xA4800018: ('SI_STATUS', 0xB),          # DMA busy | IO read busy | DMA error
    0xA4040010: ('SP_STATUS', 0xC),          # DMA busy | DMA full
    0xA4040014: ('SP_DMA_FULL', 0x1),
    0xA4040018: ('SP_DMA_BUSY', 0x1),
    0xA450000C: ('AI_STATUS', 0xC0000000),   # FIFO full | DMA busy
}


# ---- code -------------------------------------------------------------------------------------------
def _load_dump(path):
    d = gzip.open(path).read() if path.endswith('.gz') else open(path, 'rb').read()
    w = d[0x400:0x404]
    if w == bytes.fromhex('3C088003')[::-1] or ((int.from_bytes(w, 'little') >> 26) == 0x0F and (int.from_bytes(w, 'big') >> 26) != 0x0F):
        b = bytearray(d)
        for i in range(0, len(b) - 3, 4):
            b[i:i + 4] = b[i:i + 4][::-1]
        d = bytes(b)
    return d


_MEM = {}


def mem(image):
    if image not in _MEM:
        cands = {'ovl2': ['gamecore/battle/fixtures/battle_start.bin.gz', 'gamecore/battle/fixtures/battle_k1.bin.gz']}.get(
            image, ['gamecore/frontend/fixtures/track.bin.gz', 'gamecore/frontend/fixtures/car.bin.gz'])
        _MEM[image] = [_load_dump(os.path.join(ROOT, p)) for p in cands if os.path.exists(os.path.join(ROOT, p))]
    return _MEM[image]


def symbols():
    """addr -> (size, image) from SFRush2049-decomp/data/rom_symbols.json (facts) + tools/port/data/fninfo.tsv"""
    out = {}
    p = os.path.join(ROOT, 'SFRush2049-decomp/data/rom_symbols.json')
    if os.path.exists(p):
        for im in json.load(open(p)):
            img = im['name'] if im['name'] in ('ovl1', 'ovl2') else 'static'
            for f in im['functions']:
                out.setdefault((img, f['vram']), f['size'])
    fi = os.path.join(HERE, 'data/fninfo.tsv')
    if os.path.exists(fi):
        for l in open(fi):
            t = l.rstrip('\n').split('\t')
            if len(t) >= 2 and not l.startswith('#'):
                a = int(t[0], 16)
                out.setdefault(('ovl1' if a >= OVL_LO else 'static', a), int(t[1]))
    return out


def code(addr, size, image, nbr_expect=None):
    """the function's words from the first dump whose copy has the expected branch count (if given)"""
    best = None
    for m in mem(image):
        p = addr & 0x1FFFFFFF
        if p + size > len(m):
            continue
        ws = [int.from_bytes(m[p + 4 * k:p + 4 * k + 4], 'big') for k in range(size // 4)]
        if best is None:
            best = ws
        if nbr_expect is None or sum(is_cbr(w) for w in ws) == nbr_expect:
            return ws
    return best


# ---- decode -----------------------------------------------------------------------------------------
def f(w):
    return dict(op=w >> 26, rs=(w >> 21) & 31, rt=(w >> 16) & 31, rd=(w >> 11) & 31, sh=(w >> 6) & 31, fn=w & 63,
                imm=w & 0xFFFF, simm=(w & 0xFFFF) - ((w & 0x8000) << 1))


def is_cbr(w):
    """the oracle's conditional-branch rule (gamecore/ported/rt/oracle.c analyze)"""
    d = f(w); op, rs, rt = d['op'], d['rs'], d['rt']
    if op in (4, 0x14, 5, 0x15) and rs != rt: return True
    if op in (6, 7, 0x16, 0x17) and rs != 0: return True
    if op == 1 and (rt < 4 or rt in (0x10, 0x11)) and rs != 0: return True
    if op == 0x11 and rs == 8: return True
    return False


def is_break(w):
    return (w >> 26) == 0 and (w & 63) == 0x0D


def likely(w):
    d = f(w)
    return d['op'] in (0x14, 0x15, 0x16, 0x17) or (d['op'] == 1 and d['rt'] in (2, 3, 0x12, 0x13)) or (d['op'] == 0x11 and d['rt'] in (2, 3))


def target(pc, w):
    return pc + 4 + (f(w)['simm'] << 2)


def succ(ws, base, k):
    """CFG successors of instruction k (branch delay slots folded into the branch)."""
    w = ws[k]; d = f(w); n = len(ws)
    out = {}
    if is_cbr(w):
        t = (target(base + 4 * k, w) - base) // 4
        out['taken'] = t
        out['fallthrough'] = k + 2
        return out
    if d['op'] == 4 and d['rs'] == d['rt']:                 # b / beq x,x: unconditional
        return {'u': (target(base + 4 * k, w) - base) // 4}
    if d['op'] == 2:                                       # j (tail call out, or local)
        t = ((base + 4 * k) & 0xF0000000 | (w & 0x3FFFFFF) << 2)
        return {'u': (t - base) // 4} if base <= t < base + 4 * n else {}
    if d['op'] == 0 and d['fn'] == 8:                       # jr
        return {}
    if is_break(w):
        return {}
    if d['op'] == 3 or (d['op'] == 0 and d['fn'] == 9):     # jal / jalr: returns after the delay slot
        return {'u': k + 2}
    return {'u': k + 1}


def reach(ws, base, cut=frozenset()):
    """instructions reachable from entry; `cut` = {(k, outcome)} edges removed"""
    seen, st = set(), [0]
    while st:
        k = st.pop()
        if k in seen or not 0 <= k < len(ws):
            continue
        seen.add(k)
        w = ws[k]
        if is_cbr(w) or (f(w)['op'] in (2, 3, 4) or (f(w)['op'] == 0 and f(w)['fn'] in (8, 9))):
            if k + 1 < len(ws) and not likely(w):
                seen.add(k + 1)                             # delay slot
        for o, t in succ(ws, base, k).items():
            if (k, o) not in cut:
                st.append(t)
    return seen


# ---- mechanical classes -----------------------------------------------------------------------------
def _next_real(ws, k):
    while 0 <= k < len(ws) and ws[k] == 0:
        k += 1
    return k


def trap_candidates(ws, base):
    """the outcomes that run a compiler-inserted trap test: {(pc, outcome): (what, method)}. These are only
    CANDIDATES: whether they run depends on data (divisor == 0, divisor == -1, numerator == INT_MIN); a
    candidate becomes a row only if Prover proves it never runs (classify)."""
    out = {}
    for k, w in enumerate(ws):
        if not is_cbr(w):
            continue
        pc = base + 4 * k
        for o, t in succ(ws, base, k).items():
            j = _next_real(ws, t)
            if 0 <= j < len(ws) and is_break(ws[j]):
                code = (ws[j] >> 16) & 0x3FF
                out[(pc, o)] = ('explicit trap: outcome runs `break %d`%s' % (code, {7: ' (IDO divide-by-zero check)', 6: ' (IDO divide overflow check, numerator == INT_MIN)'}.get(code, '')), 'trap-break')
        # IDO signed-divide overflow idiom: li at,-1; bne d,at,L; lui at,0x8000; bne n,at,L; nop; break 6; L:
        d = f(w)
        if (k >= 1 and ws[k - 1] == 0x2401FFFF and d['op'] == 5 and d['rt'] == 1 and k + 4 < len(ws)
                and ws[k + 1] == 0x3C018000 and f(ws[k + 2])['op'] == 5 and f(ws[k + 2])['rt'] == 1
                and ws[k + 3] == 0 and is_break(ws[k + 4])
                and target(pc, w) == target(pc + 8, ws[k + 2]) == pc + 20):
            out[(pc, 'fallthrough')] = ('IDO divide overflow check: divisor == -1 enters the `break 6` test', 'trap-ovf')
    return out


def _writes(w):
    """the GPR an instruction writes (None if none / not decoded)"""
    d = f(w); op = d['op']
    if w == 0:
        return None
    if op == 0:
        if d['fn'] == 9:
            return d['rd']
        return d['rd'] if d['fn'] not in (0x08, 0x0D, 0x0C, 0x18, 0x19, 0x1A, 0x1B, 0x11, 0x13) else None
    if op in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x37):
        return d['rt']
    if op == 3:
        return 31
    if op in (0x10, 0x11) and d['rs'] in (0, 2):  # mfc0 cfc0 mfc1 cfc1
        return d['rt']
    return None


def _preds(ws, base):
    """instruction-level predecessors with delay slots modelled (the slot runs after its branch)"""
    n = len(ws); pr = {k: set() for k in range(n)}
    for k, w in enumerate(ws):
        d = f(w); op = d['op']
        is_j = op in (2, 3) or (op == 0 and d['fn'] in (8, 9))
        if is_cbr(w) or (op == 4 and d['rs'] == d['rt']) or is_j:
            if k + 1 < n:
                pr[k + 1].add(k)                                     # the delay slot
            if is_cbr(w) or (op == 4 and d['rs'] == d['rt']):
                t = (target(base + 4 * k, w) - base) // 4
                if 0 <= t < n:
                    pr[t].add(k + 1)                                 # taken: after the slot
                if is_cbr(w) and k + 2 < n:
                    pr[k + 2].add(k if likely(w) else k + 1)         # not taken (likely: slot annulled)
            elif op == 2:
                t = ((base + 4 * k) & 0xF0000000 | (w & 0x3FFFFFF) << 2)
                if base <= t < base + 4 * n:
                    pr[(t - base) // 4].add(k + 1)
            elif op == 3 or (op == 0 and d['fn'] == 9):
                if k + 2 < n:
                    pr[k + 2].add(k + 1)                             # call returns
        elif is_break(w):
            pass
        elif k + 1 < n and not (k > 0 and _transfer(ws[k - 1])):
            # (batch 15 lane G3, docs/113) a delay slot never falls through on its own: after an unconditional
            # jump / jr / b the next instruction is not a successor at all, after a conditional branch the
            # not-taken edge is the one added above (likely: from the branch, the slot annulled)
            pr[k + 1].add(k)
    return pr


def _transfer(w):
    """w is a branch / jump with a delay slot (conditional or not, call or not)"""
    d = f(w); op = d['op']
    return is_cbr(w) or (op == 4 and d['rs'] == d['rt']) or op in (2, 3) or (op == 0 and d['fn'] in (8, 9))


class _Flow:
    """reaching definitions of a register before an instruction (backward search over the CFG)"""
    def __init__(self, ws, base):
        self.ws, self.base, self.pr = ws, base, _preds(ws, base)

    def defs(self, k, r):
        """the instructions that last wrote r on every path into k; None if some path reaches the entry"""
        out, seen, st = set(), set(), list(self.pr[k])
        if k == 0 or not self.pr[k] and k != 0:
            if k == 0:
                return None
        while st:
            j = st.pop()
            if j in seen:
                continue
            seen.add(j)
            if _writes(self.ws[j]) == r:
                out.add(j)
                continue
            if j == 0:
                return None
            st.extend(self.pr[j])
        return out

    def const(self, k, r, depth=0):
        """the constant value r holds before k on every path, else None"""
        if r == 0:
            return 0
        ds = self.defs(k, r)
        if not ds or depth > 8:
            return None
        vals = set()
        for j in ds:
            d = f(self.ws[j]); op = d['op']
            if op == 0x0F:
                v = d['imm'] << 16
            elif op in (0x0D, 0x09, 0x08):
                b = self.const(j, d['rs'], depth + 1)
                if b is None:
                    return None
                v = (b | d['imm']) if op == 0x0D else (b + d['simm'])
            else:
                return None
            vals.add(v & 0xFFFFFFFF)
        return vals.pop() if len(vals) == 1 else None

    def status(self, k, r, depth=0):
        """(regs, masks, ok): every value r holds before k derives only from hardware-register loads
        (masked with andi) — regs = the KSEG1 addresses read, masks = the andi masks met on the way"""
        if depth > 12:
            return set(), [], False
        ds = self.defs(k, r)
        if not ds:
            return set(), [], False
        regs, masks = set(), []
        for j in ds:
            d = f(self.ws[j]); op = d['op']
            if op in (0x20, 0x21, 0x23, 0x24, 0x25, 0x27):           # load
                a = self.const(j, d['rs'])
                if a is None:
                    return set(), [], False
                regs.add((a + d['simm']) & 0xFFFFFFFF)
            elif op == 0x0C:                                         # andi: the status bits tested
                rr, mm, ok = self.status(j, d['rs'], depth + 1)
                if not ok:
                    return set(), [], False
                regs |= rr; masks += [d['imm']] + mm
            elif op == 0 and d['fn'] == 0x24:                        # and with a constant mask register
                c = self.const(j, d['rt'])
                src = d['rs']
                if c is None:
                    c, src = self.const(j, d['rs']), d['rt']
                if c is None:
                    return set(), [], False
                rr, mm, ok = self.status(j, src, depth + 1)
                if not ok:
                    return set(), [], False
                regs |= rr; masks += [c] + mm
            else:
                return set(), [], False
        return regs, masks, True


FPE_CVT_FN = (0x24, 0x0C, 0x0D, 0x0E, 0x0F)    # cvt.w / round.w / trunc.w / ceil.w / floor.w (.s / .d)


def fpe_outcomes(ws, base):
    """IDO float->int conversion flag tests (owner rule 2026-11-13, docs/056 sec. 9: float->integer overflow
    branches are HWONLY). Mechanical idiom: `ctc1 r, $31` (FCSR rewritten: every sticky flag cleared), then within
    a few instructions a cvt.w / trunc.w / round.w / ceil.w / floor.w (.s or .d), `cfc1 x, $31`, `andi x, x, 0x78`
    (the U/O/Z/V flags; inexact excluded) and `beq(l) x, $zero` / `bne(l) x, $zero`. The outcome taken when the
    flags are non-zero needs the conversion to set O or V, but on the R4300 an out-of-range or NaN cvt.w raises the
    unmaskable Unimplemented Operation exception instead of setting a flag (libultra __osException -> panic), and
    U/Z cannot come from a conversion; the arm is never reached alive (gamecore/ported/rt/mipsi.c models the trap).
    The second conversion of IDO's unsigned sequence lies inside that arm (classify: `arm`)."""
    out = {}

    def ctl(w):          # a control transfer (branch / jump / jal / jr / jalr / eret): the idiom never spans one
        e = f(w)
        return is_cbr(w) or e['op'] in (2, 3, 4, 5, 0x14, 0x15) or (e['op'] == 0 and e['fn'] in (8, 9)) or w == 0x42000018

    def back(k, want, x, lim=8):
        """the nearest i < k (within lim instructions, no control transfer, no other write of GPR x between)
        whose word satisfies want(f(w), w); None if absent"""
        for i in range(k - 1, max(-1, k - 1 - lim), -1):
            w = ws[i]
            if ctl(w):
                return None
            if want(f(w), w):
                return i
            if x is not None and _writes(w) == x:
                return None
        return None
    fl = _Flow(ws, base)
    for k, w in enumerate(ws):
        if not is_cbr(w):
            continue
        d = f(w)
        if d['op'] not in (4, 5, 0x14, 0x15) or d['rt'] != 0:
            continue
        x = d['rs']
        j = back(k, lambda e, w: e['op'] == 0x0C and e['rs'] == x and e['rt'] == x and e['imm'] == 0x78, x, 6)   # andi x,x,0x78
        if j is None:
            continue
        j = back(j, lambda e, w: e['op'] == 0x11 and e['rs'] == 2 and e['rt'] == x and e['rd'] == 31, x, 6)     # cfc1 x,$31
        if j is None:
            continue
        # cvt.w / round.w / trunc.w / ceil.w / floor.w (.s / .d), with no other FCSR access in between
        cvt = back(j, lambda e, w: (e['op'] == 0x11 and e['rs'] in (16, 17) and e['fn'] in FPE_CVT_FN)
                   or (e['op'] == 0x11 and e['rs'] in (2, 6) and e['rd'] == 31), None, 8)
        if cvt is None or not (f(ws[cvt])['rs'] in (16, 17)):
            continue
        ctc = back(cvt, lambda e, w: (e['op'] == 0x11 and e['rs'] in (2, 6) and e['rd'] == 31)
                   or (e['op'] == 0x11 and e['rs'] in (16, 17) and e['fn'] in FPE_CVT_FN), None, 8)
        if ctc is None or f(ws[ctc])['rs'] != 6:      # the nearest FCSR access before the cvt must be ctc1 r,$31
            continue
        v = fl.const(ctc, f(ws[ctc])['rt'])            # ... of a constant (on every path) whose flag bits 2..6 are 0
        if v is None or v & 0x7C:                       # (IDO: li r,1 = round toward zero, flags clear)
            continue
        pc = base + 4 * k
        flag = 'fallthrough' if d['op'] in (4, 0x14) else 'taken'
        out[(pc, flag)] = ('IDO float->int conversion flag test (ctc1 $31 at 0x%08X clears the flags; cvt at 0x%08X; '
                           'cfc1/andi 0x78 at 0x%08X): the outcome needs O/V set by the conversion, but an out-of-range / '
                           'NaN cvt.w raises the unmaskable Unimplemented Operation exception on the R4300 instead '
                           '(float->int overflow = HWONLY, owner rule 2026-11-13)' % (base + 4 * ctc, base + 4 * cvt, base + 4 * j),
                           'fpe')
    return out


def hwreg_outcomes(ws, base):
    out = {}
    fl = _Flow(ws, base)
    for k, w in enumerate(ws):
        if not is_cbr(w):
            continue
        d = f(w)
        if d['op'] == 0x11:
            continue
        if d['op'] not in (4, 5, 0x14, 0x15) or d['rt'] != 0:     # beq/bne(l) STATUS, $zero only
            continue
        regs, masks, ok = fl.status(k, d['rs'])
        if not ok or not regs or any(r not in HWREG for r in regs):
            continue
        allowed = 0
        for r in regs:
            allowed |= HWREG[r][1]
        if not masks or any(m & ~allowed for m in masks):
            continue
        names = '/'.join(sorted({HWREG[r][0] for r in regs}))
        pc = base + 4 * k
        # the outcome taken when the masked status is non-zero (busy / error) is the hardware-only one
        op = d['op']
        busy = {4: 'fallthrough', 0x14: 'fallthrough', 5: 'taken', 0x15: 'taken'}.get(op)   # beq/bne x,zero
        if busy is None:
            continue
        out[(pc, busy)] = ('%s busy/error bits (mask 0x%X) set: the oracle reads every KSEG1 register as 0' % (names, masks[0]), 'hwreg')
    return out


# ---- proof of unreachability (batch 12 audit) -------------------------------------------------------
# A divide check is NOT hardware-only by itself: whether `break 7` (divisor == 0) or the overflow test
# (divisor == -1, numerator == INT_MIN) runs depends on data. An outcome is kept only when this analysis
# PROVES it can never run: a forward abstract interpretation of the function (per register: a signed
# interval, a "non-zero" flag and the pcs the fact rests on) over the instruction CFG with delay slots,
# where a conditional branch refines the registers it tests on each outcome edge (`bnez d` taken: d != 0;
# `blez d` fall-through: d >= 1; `beq d,zero` fall-through: d != 0; ...). An outcome is PROVEN unreachable
# when the abstract state on its edge is empty: the tested register is a constant that fails the
# condition, or a dominating guard / a value range (lbu, andi, slt, srl, ...) excludes it on every path.
# Soundness: the entry and every instruction the CFG cannot reach (not a delay slot) start from TOP; a
# register jump (`jr` not via $ra) flows its state into every instruction; calls clobber every
# caller-saved register; an unknown opcode makes its target register TOP; functions with
# branch-and-link (bltzal/bgezal) or a control instruction in a delay slot are not analysed (no proofs).
INT_MIN, INT_MAX = -0x80000000, 0x7FFFFFFF
REGN = ('zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra').split()
CLOBBER = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 31)
TOP = (INT_MIN, INT_MAX, False, frozenset())
NOWRITE_OPS = {0x01, 0x02, 0x04, 0x05, 0x06, 0x07, 0x14, 0x15, 0x16, 0x17, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E,
               0x2F, 0x31, 0x33, 0x35, 0x39, 0x3D, 0x3F, 0x12, 0x13}
NOWRITE_FN = {0x08, 0x0C, 0x0D, 0x0F, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x11, 0x13, 0x30, 0x31, 0x32,
              0x33, 0x34, 0x36}


def _s32(v):
    v &= 0xFFFFFFFF
    return v - 0x100000000 if v & 0x80000000 else v


def _val(lo, hi, nz=False, src=frozenset()):
    """normalised abstract value, None = empty (infeasible)"""
    if lo < INT_MIN or hi > INT_MAX:
        return TOP
    if nz and lo == 0:
        lo = 1
    if nz and hi == 0:
        hi = -1
    if lo > hi:
        return None
    nz = nz or lo > 0 or hi < 0
    if (lo, hi, nz) == (INT_MIN, INT_MAX, False):
        return TOP
    return (lo, hi, nz, frozenset(src))


def _const(v):
    return v[0] == v[1]


def _join(a, b):
    if a is None:
        return b
    if b is None:
        return a
    return _val(min(a[0], b[0]), max(a[1], b[1]), a[2] and b[2], a[3] | b[3])


def _ctl(w):
    d = f(w); op = d['op']
    return op in (1, 2, 3, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17) or (op == 0 and d['fn'] in (8, 9)) or (op == 0x11 and d['rs'] == 8)


def _xfer(S, w, pc):
    """state after instruction w (S: list of 32 values; returns a new list)"""
    if w == 0:
        return S
    S = list(S)
    d = f(w); op, rs, rt = d['op'], d['rs'], d['rt']
    A, B = S[rs], S[rt]
    me = frozenset([(pc, 'def')])
    rd, v = None, TOP

    def der(lo, hi, nz=False, *ops):
        src = me
        for o in ops:
            src |= o[3]
        return _val(lo, hi, nz, src)
    if op == 0:
        fn = d['fn']
        if fn == 9:                                   # jalr: handled as a call on the return edge
            return S
        if fn in NOWRITE_FN:
            return S
        rd = d['rd']
        if fn in (0x20, 0x21):                        # add(u)
            v = der(A[0] + B[0], A[1] + B[1], False, A, B) if B != TOP and A != TOP else TOP
            if rt == 0: v = A
            if rs == 0: v = B
        elif fn in (0x22, 0x23):                      # sub(u)
            v = der(A[0] - B[1], A[1] - B[0], False, A, B) if B != TOP and A != TOP else TOP
            if rt == 0: v = A
        elif fn == 0x25:                              # or
            if rt == 0: v = A
            elif rs == 0: v = B
            elif _const(A) and _const(B): v = der(_s32(A[0] | B[0]), _s32(A[0] | B[0]), False, A, B)
            elif A[2] or B[2]: v = der(INT_MIN, INT_MAX, True, A if A[2] else B)
        elif fn == 0x24:                              # and
            if _const(A) and _const(B): v = der(_s32(A[0] & B[0]), _s32(A[0] & B[0]), False, A, B)
            elif A[0] >= 0 and B[0] >= 0: v = der(0, min(A[1], B[1]), False, A, B)
            elif A[0] >= 0: v = der(0, A[1], False, A)
            elif B[0] >= 0: v = der(0, B[1], False, B)
        elif fn in (0x2A, 0x2B):                      # slt(u)
            v = der(0, 1)
        elif fn == 0x02:                              # srl
            sa = d['sh']
            if _const(B): v = der(_s32((B[0] & 0xFFFFFFFF) >> sa), _s32((B[0] & 0xFFFFFFFF) >> sa), False, B)
            elif sa == 0: v = B
            else: v = der(0, (1 << (32 - sa)) - 1)
        elif fn == 0x03:                              # sra
            v = der(B[0] >> d['sh'], B[1] >> d['sh'], False, B) if B != TOP else TOP
            if d['sh'] == 0: v = B
        elif fn == 0x00:                              # sll
            if _const(B): v = der(_s32(B[0] << d['sh']), _s32(B[0] << d['sh']), False, B)
            elif d['sh'] == 0: v = B
        elif fn in (0x26, 0x27):                      # xor / nor
            if _const(A) and _const(B):
                x = (A[0] ^ B[0]) if fn == 0x26 else ~(A[0] | B[0])
                v = der(_s32(x), _s32(x), False, A, B)
    elif op in (0x08, 0x09):                          # addi(u)
        rd = rt
        k = d['simm']
        v = A if k == 0 else (der(A[0] + k, A[1] + k, False, A) if A != TOP else TOP)
    elif op in (0x0A, 0x0B):                          # slti(u)
        rd, v = rt, der(0, 1)
    elif op == 0x0C:                                  # andi
        rd = rt
        v = der(_s32(A[0] & d['imm']), _s32(A[0] & d['imm']), False, A) if _const(A) else der(0, d['imm'])
    elif op == 0x0D:                                  # ori
        rd = rt
        if _const(A): v = der(_s32(A[0] | d['imm']), _s32(A[0] | d['imm']), False, A)
        elif d['imm'] == 0: v = A
        else: v = der(INT_MIN, INT_MAX, True)
    elif op == 0x0E:                                  # xori
        rd = rt
        if _const(A): v = der(_s32(A[0] ^ d['imm']), _s32(A[0] ^ d['imm']), False, A)
    elif op == 0x0F:                                  # lui
        rd, v = rt, der(_s32(d['imm'] << 16), _s32(d['imm'] << 16))
    elif op in (0x20, 0x21, 0x24, 0x25):              # lb lh lbu lhu
        rd = rt
        v = der(*{0x20: (-128, 127), 0x21: (-32768, 32767), 0x24: (0, 255), 0x25: (0, 65535)}[op])
    elif op in (0x10, 0x11, 0x12):                    # mfc / dmfc / cfc
        if rs in (0, 1, 2):
            rd = rt
    elif op == 0x03:                                  # jal: the call is applied on the return edge
        return S
    elif op in NOWRITE_OPS:
        return S
    else:                                             # any other opcode: assume it writes rt
        rd = rt
    if rd:
        S[rd] = v if v is not None else TOP
    return S


def _refine(S, w, pc, o):
    """the state on outcome o of conditional branch w (evaluated BEFORE its delay slot); None = infeasible"""
    d = f(w); op, rs, rt = d['op'], d['rs'], d['rt']
    g = frozenset([(pc, 'guard')])
    S = list(S)

    def put(r, v):
        if v is None:
            return False
        if r:
            S[r] = v
        return True

    def ne(r, c):
        a = S[r]
        if r == 0:
            return c != 0
        return put(r, _val(a[0] + (a[0] == c), a[1] - (a[1] == c), a[2] or c == 0, a[3] | g))
    cond = None
    if op in (4, 0x14): cond = 'eq' if o == 'taken' else 'ne'
    elif op in (5, 0x15): cond = 'ne' if o == 'taken' else 'eq'
    if cond == 'eq':
        A, B = S[rs], S[rt]
        v = _val(max(A[0], B[0]), min(A[1], B[1]), A[2] or B[2], A[3] | B[3] | g)
        return S if put(rs, v) and put(rt, v) else None
    if cond == 'ne':
        A, B = S[rs], S[rt]
        ok = ne(rs, B[0]) if _const(B) else True
        if ok and _const(A):
            ok = ne(rt, A[0])
        return S if ok else None
    lim = None
    if op in (6, 0x16): lim = (INT_MIN, 0) if o == 'taken' else (1, INT_MAX)
    elif op in (7, 0x17): lim = (1, INT_MAX) if o == 'taken' else (INT_MIN, 0)
    elif op == 1 and rt in (0, 2): lim = (INT_MIN, -1) if o == 'taken' else (0, INT_MAX)
    elif op == 1 and rt in (1, 3): lim = (0, INT_MAX) if o == 'taken' else (INT_MIN, -1)
    if lim:
        a = S[rs]
        return S if put(rs, _val(max(a[0], lim[0]), min(a[1], lim[1]), a[2], a[3] | g)) else None
    return S


class Prover:
    """forward abstract interpretation of one function (see the comment above). Nodes: instruction k (0..n-1),
    and per control instruction k two copies of its delay slot: n + 2k (taken / jump) and n + 2k + 1 (not
    taken), so each outcome's refinement applies to the values the branch tested, before the slot runs."""
    def __init__(self, ws, base, guards=True):
        self.ws, self.base, n = ws, base, len(ws)
        self.n, self.guards = n, guards
        self.ok = True
        self.edges = {}          # node -> [(dst, kind)], kind: None | ('call', rd) | ('br', k, outcome)
        slots = {}
        regjump = []
        for k, w in enumerate(ws):
            d = f(w)
            if d['op'] == 1 and d['rt'] in (0x10, 0x11, 0x12, 0x13):
                self.ok = False                       # branch-and-link: not analysed
        for k, w in enumerate(ws):
            d = f(w); op = d['op']
            e = self.edges.setdefault(k, [])
            if not _ctl(w):
                if not is_break(w) and not (op == 0 and d['fn'] == 0x0C) and k + 1 < n:
                    e.append((k + 1, None))
                continue
            if k + 1 >= n or _ctl(ws[k + 1]):
                self.ok = False
                continue
            sT, sF = n + 2 * k, n + 2 * k + 1
            slots[sT] = slots[sF] = k + 1
            eT, eF = self.edges.setdefault(sT, []), self.edges.setdefault(sF, [])
            if op in (2, 3) or (op == 0 and d['fn'] in (8, 9)):
                e.append((sT, None))
                if op == 2:
                    t = ((self.base + 4 * k) & 0xF0000000 | (w & 0x3FFFFFF) << 2)
                    if self.base <= t < self.base + 4 * n:
                        eT.append(((t - self.base) // 4, None))
                elif op == 3 or d['fn'] == 9:
                    if k + 2 < n:
                        eT.append((k + 2, ('call', d['rd'] if op == 0 else 31)))
                elif d['rs'] != 31:
                    regjump.append(sT)
                continue
            t = (target(self.base + 4 * k, w) - self.base) // 4
            e.append((sT, ('br', k, 'taken')))
            if 0 <= t < n:
                eT.append((t, None))
            if likely(w):
                if k + 2 < n: e.append((k + 2, ('br', k, 'fallthrough')))
            else:
                e.append((sF, ('br', k, 'fallthrough')))
                if k + 2 < n: eF.append((k + 2, None))
        self.slots = slots
        for sl in regjump:                            # register jump (jump table): may land anywhere
            self.edges[sl] = [(j, None) for j in range(n)]
        seen, st = set(), [0]
        while st:
            x = st.pop()
            if x in seen: continue
            seen.add(x)
            st += [y for y, _ in self.edges.get(x, [])]
        # (a delay-slot position is entered only through its control instruction's slot copies, so it is no seed)
        self.seeds = [0] + [k for k in range(1, n) if k not in seen and not _ctl(ws[k - 1])]
        self.IN = {}
        if self.ok:
            self._run()

    def instr(self, x):
        return self.ws[x] if x < self.n else self.ws[self.slots[x]]

    def pc(self, x):
        return self.base + 4 * (x if x < self.n else self.slots[x])

    def _edge(self, S, kind):
        if kind is None:
            return S
        if kind[0] == 'call':
            S = list(S)
            for r in CLOBBER + (kind[1],):
                if r: S[r] = TOP
            return S
        _, k, o = kind
        d = f(self.ws[k])
        if not self.guards and d['rs'] and d['rs'] != d['rt']:
            return S                                  # the no-guard run (proof kind): only `b` / never-taken forms prune
        return _refine(S, self.ws[k], self.base + 4 * k, o)

    def _run(self):
        top = [TOP] * 32
        top[0] = (0, 0, False, frozenset())
        IN, cnt, wl = self.IN, {}, []
        for s in self.seeds:
            IN[s] = list(top); wl.append(s)
        while wl:
            x = wl.pop()
            out = _xfer(IN[x], self.instr(x), self.pc(x))
            out[0] = top[0]
            for y, kind in self.edges.get(x, []):
                s = self._edge(out, kind)
                if s is None:
                    continue
                old = IN.get(y)
                new = list(s) if old is None else [_join(a, b) for a, b in zip(old, s)]
                if old is not None:
                    cnt[y] = cnt.get(y, 0) + 1
                    if cnt[y] > 12:                   # widening
                        new = [a if a == b else (_val(INT_MIN if a[0] < b[0] else a[0], INT_MAX if a[1] > b[1] else a[1], a[2], a[3]) or TOP)
                               for a, b in zip(new, old)]
                if new != old:
                    IN[y] = new
                    wl.append(y)

    def proof(self, k, o):
        """(kind, text) if outcome o of the branch at instruction k is proven never to run, else None.
        kind: const (a constant fails the condition), guard (a dominating branch excludes it), range (the value's
        range from its definitions excludes it), arm (the branch itself is unreachable)."""
        if not self.ok:
            return None
        if k not in self.IN:
            return ('arm', 'branch unreachable: every path into it crosses a proven-infeasible outcome')
        w = self.ws[k]
        S = _xfer(self.IN[k], w, self.pc(k))
        if _refine(S, w, self.pc(k), o) is not None:
            return None
        d = f(w)
        regs = [d['rs']] + ([d['rt']] if d['op'] in (4, 5, 0x14, 0x15) and d['rt'] else [])
        parts, kinds = [], set()
        for r in regs:
            v = S[r]
            if v == TOP or not r:
                continue
            defs = sorted(p for p, t in v[3] if t == 'def')
            gds = sorted(p for p, t in v[3] if t == 'guard')
            if _const(v):
                desc = '$%s = %d' % (REGN[r], v[0])
                kinds.add('guard' if gds else 'const')
            elif v[0] == INT_MIN and v[1] == INT_MAX:
                desc = '$%s != 0' % REGN[r]
                kinds.add('guard' if gds else 'range')
            else:
                desc = '$%s in [%d, %d]%s' % (REGN[r], v[0], v[1], ' and != 0' if v[0] < 0 < v[1] and v[2] else '')
                kinds.add('guard' if gds else 'range')
            parts.append(desc + ' on every path'
                         + (' (set at %s)' % ', '.join('0x%08X' % p for p in defs) if defs else '')
                         + (' (guard %s)' % ', '.join('0x%08X' % p for p in gds) if gds else ''))
        kind = 'guard' if 'guard' in kinds else 'range' if 'range' in kinds else 'const' if kinds else 'arm'
        return (kind, '; '.join(parts) or 'outcome edge infeasible')


def arm_outcomes(ws, base, tagged):
    cut = frozenset(((pc - base) // 4, o) for (pc, o) in tagged)
    full = reach(ws, base)
    kept = reach(ws, base, cut)
    one = {t: reach(ws, base, frozenset([((t[0] - base) // 4, t[1])])) for t in sorted(tagged)}
    out = {}
    for k in sorted(full - kept):
        if is_cbr(ws[k]):
            pc = base + 4 * k
            why = [t for t in sorted(tagged) if k not in one[t]] or sorted(tagged)
            for o in ('taken', 'fallthrough'):
                if (pc, o) not in tagged:
                    out[(pc, o)] = ('inside an arm reachable only through tagged outcome(s) %s' % ', '.join(
                        '0x%08X %s' % t for t in why), 'arm')
    return out


def classify(addr, size, image, nbr_expect=None, unproven=None):
    """the HWONLY rows of one function: trap candidates PROVEN never to run (method trap-break/<proof>,
    trap-ovf/<proof>), hardware-status outcomes (hwreg), and the arms reachable only through those (arm).
    Unproven candidates are appended to `unproven` (a list) when given."""
    ws = code(addr, size, image, nbr_expect)
    if not ws:
        return {}
    t = {}
    pr, p0 = Prover(ws, addr), Prover(ws, addr, guards=False)
    for (pc, o), (what, meth) in sorted(trap_candidates(ws, addr).items()):
        # a proof without any branch refinement is a const / range proof; else it needs a guard
        p = p0.proof((pc - addr) // 4, o) or pr.proof((pc - addr) // 4, o)
        if p:
            t[(pc, o)] = ('%s; never runs, proof (%s): %s' % (what, p[0], p[1]), '%s/%s' % (meth, p[0]))
        elif unproven is not None:
            unproven.append((addr, pc, o, meth, 'analysis skipped' if not pr.ok else 'data-dependent'))
    t.update(hwreg_outcomes(ws, addr))
    t.update(fpe_outcomes(ws, addr))
    t.update(arm_outcomes(ws, addr, set(t)))
    return t


# ---- the file ---------------------------------------------------------------------------------------
def read_rows(p=TSV):
    rows = []
    if os.path.exists(p):
        for l in open(p):
            if l.startswith('#') or not l.strip():
                continue
            t = l.rstrip('\n').split('\t')
            if t[0] == 'addr':
                continue
            rows.append(dict(zip(COLS, t)))
    return rows


def load(p=TSV):
    out = {}
    for r in read_rows(p):
        out.setdefault(int(r['addr'], 16), {})[(int(r['branch_pc'], 16), r['outcome'])] = (r['reason'], r['method'])
    return out


def uncovered_outcomes(kind):
    return {'never-taken': ('taken',), 'never-fallthrough': ('fallthrough',), 'unexec': ('taken', 'fallthrough')}.get(kind, ())


def read_uncovered(path):
    """oracle -C (`name ADDR PC:kind ...`) or oracle_fe10 -c (`name 0xPC kind`) -> {name: (addr|None, {(pc, outcome)})}"""
    out = {}
    if not path or not os.path.exists(path):
        return out
    for l in open(path):
        t = l.split()
        if not t:
            continue
        if len(t) >= 2 and ':' not in t[1] and not t[1].startswith('0x'):
            e = out.setdefault(t[0], [int(t[1], 16), set()])
            e[0] = int(t[1], 16)
            for x in t[2:]:
                pc, kind = x.split(':')
                for o in uncovered_outcomes(kind):
                    e[1].add((int(pc, 16), o))
        elif len(t) == 3 and t[1].startswith('0x'):
            e = out.setdefault(t[0], [None, set()])
            for o in uncovered_outcomes(t[2]):
                e[1].add((int(t[1], 16), o))
    return {n: (a, s) for n, (a, s) in out.items()}


def excluded(tags, addr, unc):
    """(n excluded, n contradicted): tagged outcomes of addr that are uncovered / that the oracle covered"""
    t = tags.get(addr, {})
    if unc is None:
        return len(t), 0
    n = sum(1 for k in t if k in unc)
    return n, len(t) - n


def gate_inputs(gcb):
    w = [os.path.join(gcb, 'ported/branches_unexecuted.txt')]
    w += sorted(glob.glob(os.path.join(gcb, 'wave2-*/*/evidence/branches_unexecuted.txt')))
    return w, os.path.join(gcb, 'fe10-test/branches_unexecuted.txt')


def fe10_addrs(oracle_log):
    """COVER lines of an fe10 oracle log: name -> (addr, branches)"""
    out = {}
    if oracle_log and os.path.exists(oracle_log):
        import re
        for l in open(oracle_log):
            m = re.match(r'COVER (\S+)\s+0x(\w+) branches (\d+)', l)
            if m:
                out[m.group(1)] = (int(m.group(2), 16), int(m.group(3)))
    return out


def covered_outcomes(gcb, fe10_unc=None, fe10_log=None):
    """{addr: {(pc, outcome)}} the conditional-branch outcomes some oracle run of the gate COVERED: for every
    function an uncovered-branch list names (wave 1 / wave 2 -C lists, fe10 -c list with the COVER lines of its
    log), every outcome of its branches the list does not name as uncovered."""
    sym = symbols()
    runs = []                                         # (addr, uncovered set)
    wl, fu = gate_inputs(gcb)
    for p in wl:
        for n, (a, s) in read_uncovered(p).items():
            if a is not None:
                runs.append((a, s))
    fe = fe10_addrs(fe10_log)
    fun = read_uncovered(fe10_unc or fu)
    for n, (a, nb) in fe.items():
        runs.append((a, fun.get(n, (None, set()))[1]))
    out = {}
    for a, unc in runs:
        img = 'ovl1' if a >= OVL_LO else 'static'
        sz = sym.get((img, a))
        ws = code(a, sz, img) if sz else None
        if not ws:
            continue
        cov = out.setdefault(a, set())
        for k, w in enumerate(ws):
            if is_cbr(w):
                for o in ('taken', 'fallthrough'):
                    if (a + 4 * k, o) not in unc:
                        cov.add((a + 4 * k, o))
    return out


def part_inputs(gcb, fe10_unc=None, fe10_log=None):
    """{part: [the uncovered-branch inputs of that part in this build dir]} (empty list = the part has no coverage)"""
    out = {'wave1': [p for p in [os.path.join(gcb, 'ported/branches_unexecuted.txt')] if os.path.exists(p)]}
    for b in ('loop', 'musyx', 'ui', 'vehicle', 'world'):
        out['wave2/' + b] = sorted(glob.glob(os.path.join(gcb, 'wave2-%s/*/evidence/branches_unexecuted.txt' % b)))
    fu = fe10_unc or os.path.join(gcb, 'fe10-test/branches_unexecuted.txt')
    # the fe10 list names branches by pc only: the function addresses come from the COVER lines of the oracle log,
    # so a log without them (e.g. a frontend.log of a suite that filtered them out) is no coverage at all
    out['fe10'] = [fu] if os.path.exists(fu) and fe10_addrs(fe10_log) else []
    return out


def row_parts(rows):
    """{part: number of MECHANICAL rows} (written rows survive a scan regardless): the evidence.tsv part of the
    row's function (tools/coverage/data/evidence.tsv), else fe10 (the front-end list is the only other input)"""
    import csv
    ev = {}
    evp = os.path.join(ROOT, 'tools/coverage/data/evidence.tsv')
    if os.path.exists(evp):
        for r in csv.DictReader(open(evp), delimiter='\t'):
            if r['addr']:
                ev.setdefault(int(r['addr'], 16), set()).add(r['part'])
    out = {}
    for r in rows:
        if r['method'] == 'written':
            continue
        for pt in ev.get(int(r['addr'], 16), {'fe10'}):
            out[pt] = out.get(pt, 0) + 1
    return out


def scan(gcb, fe10_unc=None, fe10_log=None, extra=()):
    inputs = part_inputs(gcb, fe10_unc, fe10_log)
    have_rows = row_parts(read_rows())
    rs = os.path.join(ROOT, 'SFRush2049-decomp/data/rom_symbols.json')
    if not os.path.exists(rs):        # without it every overlay function has no size: its rows would silently go
        print('hwonly: REFUSED: %s missing (function sizes; a fresh worktree needs SFRush2049-decomp linked from the '
              'main checkout). hwonly.tsv unchanged.' % os.path.relpath(rs, ROOT), file=sys.stderr)
        sys.exit(2)
    lacking = sorted(pt for pt, n in have_rows.items() if not inputs.get(pt))
    if lacking:
        print('hwonly: REFUSED: build dir %s has no uncovered-branch list for %s, which %s mechanical rows in %s; '
              'a scan would delete them. Run those suites in this build dir first (GC_BUILD_DIR=%s bash gamecore/run_all.sh; '
              'wave1 = ported, wave2/<b> = wave2/<b>, fe10 = frontend), or scan a build dir that has them. hwonly.tsv unchanged.' % (
                  gcb, ', '.join('%s (%d rows)' % (pt, have_rows[pt]) for pt in lacking), 'has' if len(lacking) == 1 else 'have',
                  os.path.relpath(TSV, ROOT), gcb), file=sys.stderr)
        sys.exit(2)
    sym = symbols()
    fns = {}     # (image, addr) -> nbr expected
    wl, fu = gate_inputs(gcb)
    for p in wl:
        for n, (a, s) in read_uncovered(p).items():
            if a is not None:
                fns.setdefault(('ovl1' if a >= OVL_LO else 'static', a), None)
    fe = fe10_addrs(fe10_log)
    for n, (a, s) in read_uncovered(fe10_unc or fu).items():
        if n in fe:
            fns[('ovl1' if fe[n][0] >= OVL_LO else 'static', fe[n][0])] = fe[n][1]
        else:
            # address from the first uncovered pc: the enclosing symbol
            pc = min(p for p, _ in s) if s else None
            for (img, a0), sz in sym.items():
                if img in ('ovl1',) and pc is not None and a0 <= pc < a0 + sz:
                    fns[(img, a0)] = None
    for a in extra:
        fns[('ovl1' if a >= OVL_LO else 'static', a)] = None
    written = [r for r in read_rows() if r['method'] == 'written']
    cov = covered_outcomes(gcb, fe10_unc, fe10_log)
    rows, unproven, contra = [], [], []
    for (img, a), nb in sorted(fns.items(), key=lambda kv: kv[0][1]):
        sz = sym.get((img, a))
        if not sz:
            continue
        for (pc, o), (why, meth) in sorted(classify(a, sz, img, nb, unproven).items()):
            if (pc, o) in cov.get(a, ()):
                contra.append((a, pc, o, meth))      # the oracle ran it: never a row
                continue
            rows.append(dict(addr='0x%08X' % a, branch_pc='0x%08X' % pc, outcome=o, reason=why, method=meth))
    have = {(r['addr'], r['branch_pc'], r['outcome']) for r in rows}
    rows += [r for r in written if (r['addr'], r['branch_pc'], r['outcome']) not in have
             and (int(r['branch_pc'], 16), r['outcome']) not in cov.get(int(r['addr'], 16), ())]
    rows.sort(key=lambda r: (r['addr'], r['branch_pc'], r['outcome']))
    with open(TSV + '.tmp', 'w') as fo:
        fo.write('# GENERATED by tools/port/hwonly.py scan (docs/056 sec. 9 Hardware-only branches; docs/070 batch 12).\n'
                 '# Every HWONLY exclusion of the project: outcomes PROVEN never to run, or gated by a hardware status the emulator never produces.\n'
                 '# method: trap-break/<proof>, trap-ovf/<proof> (a divide check whose triggering condition is proven unreachable; '
                 'proof = const | guard | range | arm, details in reason), hwreg, fpe (IDO float->int flag test), arm (reachable only through a row above), '
                 'written (hand-written reason, kept by scan). No row is an outcome an oracle run covered.\n')
        fo.write('\t'.join(COLS) + '\n')
        for r in rows:
            fo.write('\t'.join(r[c] for c in COLS) + '\n')
    os.replace(TSV + '.tmp', TSV)
    by = {}
    for r in rows:
        by[r['method']] = by.get(r['method'], 0) + 1
    ub = {}
    for x in unproven:
        ub[x[3] + ' ' + x[4]] = ub.get(x[3] + ' ' + x[4], 0) + 1
    print('hwonly: %d functions scanned, %d rows in %d functions (%s) -> %s' % (
        len(fns), len(rows), len({r['addr'] for r in rows}), ', '.join('%s %d' % kv for kv in sorted(by.items())),
        os.path.relpath(TSV, ROOT)))
    print('hwonly: trap candidates NOT proven (data-dependent, stay in the denominator): %s' % (
        ', '.join('%s %d' % kv for kv in sorted(ub.items())) or '0'))
    if contra:
        print('hwonly: WARNING %d proven/tagged outcomes were COVERED by an oracle run and are dropped (unsound proof?): %s' % (
            len(contra), ', '.join('0x%08X %s (%s)' % (pc, o, m) for a, pc, o, m in contra)))
    return rows, unproven, contra


def main():
    a = sys.argv[1:]
    if not a or a[0] not in ('scan', 'show'):
        print(__doc__); sys.exit(2)
    if a[0] == 'show':
        ad = int(a[1], 16)
        for r in read_rows():
            if int(r['addr'], 16) == ad:
                print('\t'.join(r[c] for c in COLS))
        return
    def opt(k, d=None):
        return a[a.index(k) + 1] if k in a else d
    gcb = opt('--gcb', os.environ.get('GC_BUILD_DIR', os.path.join(os.environ.get('TMPDIR', '/tmp'), 'gamecore-build')))
    extra = [int(x, 16) for x in (opt('--addrs', '') or '').split(',') if x]
    scan(gcb.rstrip('/'), opt('--fe10'), opt('--fe10-log', os.path.join(gcb, 'logs/frontend.log')), extra)


if __name__ == '__main__':
    main()
