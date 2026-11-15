#!/usr/bin/env python3
"""livein.py — which registers does a ROM function READ before writing?
(backward liveness over its basic blocks, decoded from the game image in a
real dump). For a function compiled o32 the live-in argument registers are
a subset of a0..a3/f12/f14; a function from an -O3 group TU whose callers pass
arguments in other registers (IPA) shows s0/s3/t1/... live-in. That is the
evidence for an `args=` map (the oracle's IPA argument capture).

Conservative rules: prologue saves of callee-saved registers to the stack
(sw/sd/sdc1 sN|fp|ra|f20.., off(sp)) are not uses; a jal uses a0..a3 and
clobbers the caller-saved set; branch delay slots belong to the branch block.

  livein.py NAME [NAME ...]   (uses tools/port/data/functable.json + a dump)
"""
import json, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../../..'))
GPR = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
       's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
CALLER_SAVED = set(range(1, 16)) | {24, 25, 31} | {32 + i for i in range(20)}
CALLEE_SAVED = set(range(16, 24)) | {30, 31} | {32 + i for i in range(20, 32)}
IGNORE = {0, 26, 27, 28, 29, 31}


def F(i):
    return 32 + i


def decode(w):
    """-> (uses, defs, kind, target_offset_or_None). Registers: GPR 0-31, FPR 32-63."""
    op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31; rd = (w >> 11) & 31
    fn = w & 63; imm = w & 0xFFFF; simm = imm - 0x10000 if imm & 0x8000 else imm
    u, d = set(), set()
    if op == 0:
        if fn in (0, 2, 3, 56, 58, 59, 60, 62, 63):       # shifts by sa
            u = {rt}; d = {rd}
        elif fn in (4, 6, 7, 20, 22, 23):
            u = {rs, rt}; d = {rd}
        elif fn == 8:
            return {rs}, set(), 'jr', None
        elif fn == 9:
            return {rs}, set(CALLER_SAVED), "call", None
        elif fn in (16, 18):
            d = {rd}
        elif fn in (17, 19):
            u = {rs}
        elif 24 <= fn <= 31:
            u = {rs, rt}
        elif fn in (12, 13, 15):
            pass
        else:
            u = {rs, rt}; d = {rd}
        return u, d, None, None
    if op == 1:
        return {rs}, set(), 'br', simm
    if op == 2:
        return set(), set(), 'j', None
    if op == 3:
        return set(), set(CALLER_SAVED), "call", None
    if op in (4, 5, 20, 21):
        return {rs, rt}, set(), 'brl' if op >= 20 else 'br', simm
    if op in (6, 7, 22, 23):
        return {rs}, set(), 'brl' if op >= 20 else 'br', simm
    if 8 <= op <= 14 or op in (24, 25):
        return {rs}, {rt}, None, None
    if op == 15:
        return set(), {rt}, None, None
    if op == 17:                                          # COP1
        fmt = rs; ft = rt; fs = rd; fd = (w >> 6) & 31
        if fmt == 0:   return {F(fs)}, {rt}, None, None      # mfc1
        if fmt == 1:   return {F(fs), F(fs + 1 & 31)}, {rt}, None, None
        if fmt == 2:   return set(), {rt}, None, None        # cfc1
        if fmt == 4:   return {rt}, {F(fs)}, None, None      # mtc1
        if fmt == 5:   return {rt}, {F(fs), F(fs + 1 & 31)}, None, None
        if fmt == 6:   return {rt}, set(), None, None
        if fmt == 8:   return set(), set(), 'brl' if (rt & 2) else 'br', simm  # bc1
        dbl = fmt in (17, 21)
        def fr(r):
            return {F(r), F(r + 1 & 31)} if dbl else {F(r)}
        if fn >= 48:   return fr(fs) | fr(ft), set(), None, None   # c.cond
        if fn in (4, 5, 6, 7) or fn >= 32 or fn in (12, 13, 14, 15, 8, 9, 10, 11):
            dd = {F(fd), F(fd + 1 & 31)} if fn in (33,) or (dbl and fn < 32) else {F(fd)}
            return fr(fs), dd, None, None
        return fr(fs) | fr(ft), ({F(fd), F(fd + 1 & 31)} if dbl else {F(fd)}), None, None
    if op in (32, 33, 35, 36, 37, 39, 55, 26, 27):
        return {rs}, {rt}, None, None
    if op in (34, 38):                                    # lwl/lwr
        return {rs, rt}, {rt}, None, None
    if op in (49,):  return {rs}, {F(rt)}, None, None
    if op in (53,):  return {rs}, {F(rt), F(rt + 1 & 31)}, None, None
    if op in (40, 41, 42, 43, 46, 63, 44, 45):
        if rs == 29 and rt in CALLEE_SAVED:
            return {rs}, set(), 'save', None
        return {rs, rt}, set(), None, None
    if op == 57:
        return ({rs} if (rs == 29 and F(rt) in CALLEE_SAVED) else {rs, F(rt)}), set(), None, None
    if op == 61:
        return ({rs} if (rs == 29 and F(rt) in CALLEE_SAVED) else {rs, F(rt), F(rt + 1 & 31)}), set(), None, None
    if op == 47:  # cache
        return {rs}, set(), None, None
    return set(), set(), None, None


def restores(words):
    """(reg, sp offset) pairs reloaded from the stack: a store of the same
    pair is a callee-saved SAVE; an unmatched store of a callee-saved
    register is a spill of an incoming (IPA) argument, i.e. a use."""
    out = set()
    for w in words:
        op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31; off = w & 0xFFFF
        if rs != 29:
            continue
        if op in (35, 55):
            out.add((rt, off))
        elif op in (49, 53):
            out.add((F(rt), off))
    return out


def live_in(words, base):
    n = len(words)
    rest = restores(words)
    info = []
    for w in words:
        u, d, k, off = decode(w)
        op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31
        if rs == 29 and op in (40, 41, 42, 43, 46, 63, 44, 45, 57, 61):
            reg = F(rt) if op in (57, 61) else rt
            if reg in CALLEE_SAVED and (reg, w & 0xFFFF) not in rest:
                u = u | {reg}
        info.append((u, d, k, off))
    # successors per instruction index (delay slot folded into the branch)
    succ = {}
    for i in range(n):
        u, d, k, off = info[i]
        if k in ('br', 'brl'):
            t = i + 1 + off
            succ[i] = [i + 1]                       # delay slot next
            succ[i + 1] = [s for s in (t, i + 2) if 0 <= s < n] if i + 1 < n else []
        elif k == 'jr':
            succ[i] = [i + 1]; succ[i + 1] = []
        elif k == 'j':
            succ[i] = [i + 1]; succ[i + 1] = []     # tail jump: end
        elif i not in succ:
            succ[i] = [i + 1] if i + 1 < n else []
    live = [set() for _ in range(n + 1)]
    changed = True
    while changed:
        changed = False
        for i in range(n - 1, -1, -1):
            u, d, k, off = info[i]
            out = set().union(*[live[s] for s in succ.get(i, [])]) if succ.get(i) else set()
            new = u | (out - d)
            if new != live[i]:
                live[i] = new; changed = True
    return live[0]


def name_regs(s):
    out = []
    for r in sorted(s):
        if r < 32:
            if r not in IGNORE:
                out.append(GPR[r])
        else:
            out.append('f%d' % (r - 32))
    return out


def main():
    sys.path.insert(0, HERE)
    from survey_all import read_dump
    ft = json.load(open(os.path.join(ROOT, 'tools/port/data/functable.json')))
    d = read_dump(os.path.join(ROOT, 'gamecore/battle/fixtures/race_t1.bin.gz'))
    for name in sys.argv[1:]:
        a, sz = ft[name]['addr'], ft[name]['size']
        o = a & 0x7FFFFF
        words = list(struct.unpack('>%dI' % (sz // 4), d[o:o + sz]))
        print(name, ','.join(name_regs(live_in(words, a))))


if __name__ == '__main__':
    main()
