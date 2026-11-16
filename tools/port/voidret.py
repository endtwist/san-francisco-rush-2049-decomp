#!/usr/bin/env python3
"""tools/port/voidret.py [DISPATCH.tsv] — ROM check of the void return class (docs/135).

A production port whose dispatch entry returns 'v' hands its callers 0 (PPRet zeroed). The ROM function
may still return a value: the decomp typed it void, but the ROM leaves a callee's v0 (or its own) in v0
and a ROM caller reads it. engine_rpm_calc 0x800AB70C was that case (docs/135; sign_extend_call 0x8008E398
before it, docs/127 sec. 5): the car-select stat bars stored its v0 as an object handle, the port gave 0.
Neither function's own oracle compares a return it declares void, and the callers' oracles run every
callee as ROM code (pp_prefer_ports = 0), so no per-function test sees it.

The check reads the ROM code (tools/census/romimg.py: boot segment, game image, ovl_a, ovl_b), finds
every `jal` to each 'v' target, and walks the caller's code after the delay slot (both sides of every
branch, up to 256 instructions): a read of v0 before a write of v0 or the next call is a READ; reaching
the caller's `jr ra` with v0 untouched is a PASS (the caller hands the value on to its own caller).
Each finding is reviewed in tools/port/data/voidret_allow.txt (`ADDR SITE reason`); an unreviewed
READ or PASS is an error (exit 1). PASS rows of a caller are only interesting when that caller's v0 is
itself read; the review says so.
Usage: voidret.py [DISPATCH.tsv] [--all] (default dispatch: tools/coverage/data/dispatch.tsv; --all prints reviewed rows too).
Exit 0 clean, 1 findings, 2 SKIP (no ROM; GC_ROM names it, default the repo's z64).
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'census'))
import romimg   # noqa: E402

TEXT = {   # code extents (resources MANIFEST: text rows)
    'boot': [(0x80000400, 0x80000400 + 0xC580), (0x8000C990, 0x8000C990 + 0x1AE40)],
    'game': [(0x80086A50, 0x80086A50 + 0x89330)],
    'ovl_a': [(0x8038A400, 0x8038A400 + 0x25578)],
    'ovl_b': [(0x8038A400, 0x8038A400 + 0x9734)],
}


def load_dispatch(p):
    out = {}
    for line in open(p).read().splitlines()[1:]:
        a, name, sig, ret, origin, tier = line.split('\t')
        out.setdefault(int(a, 16), []).append((name, ret, tier))
    return out


def images():
    r = romimg.rom()
    base = romimg.Image(r)
    seg = {}
    for v, b in base.segs:
        seg['boot' if v == romimg.BOOT_VRAM else 'game'] = (v, b)
    for k in ('a', 'b'):
        o, _ = romimg.inflate_at(r, base.ovl_rom[k])
        seg['ovl_' + k] = (romimg.OVL_VRAM, o)
    return seg


class Code:
    def __init__(self, vram, data, extents):
        self.vram, self.data, self.ext = vram, data, extents

    def ok(self, a):
        return any(lo <= a < hi for lo, hi in self.ext)

    def word(self, a):
        o = a - self.vram
        return int.from_bytes(self.data[o:o + 4], 'big')


def decode(w, a):
    """(reads, writes, kind, target): GPR sets of one MIPS III instruction; kind None | 'call' | 'jr' |
    'jump' (unconditional, target) | 'branch' (conditional, target) | 'likely' (conditional, slot annulled
    when not taken)."""
    op, rs, rt, rd, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, w & 63
    simm = (w & 0xFFFF) - ((w & 0x8000) << 1)
    btgt = (a + 4 + (simm << 2)) & 0xFFFFFFFF
    R, W = set(), set()
    if op == 0:
        if fn == 8: return {rs}, set(), 'jr', rs
        if fn == 9: return {rs}, {rd}, 'call', None
        if fn in (0, 2, 3, 0x38, 0x3A, 0x3B, 0x3C, 0x3E, 0x3F): R, W = {rt}, {rd}
        elif fn in (4, 6, 7, 0x14, 0x16, 0x17) or 0x20 <= fn <= 0x2F: R, W = {rs, rt}, {rd}
        elif fn in (0x10, 0x12): W = {rd}
        elif fn in (0x11, 0x13): R = {rs}
        elif 0x18 <= fn <= 0x1F or 0x30 <= fn <= 0x36: R = {rs, rt}
    elif op == 1:
        R = {rs}
        likely = rt in (2, 3, 0x12, 0x13)
        if rt in (0x10, 0x11, 0x12, 0x13):
            return R, {31}, 'call', None
        return R, W, 'likely' if likely else 'branch', btgt
    elif op in (2, 3):
        t = ((a + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
        return set(), ({31} if op == 3 else set()), 'call' if op == 3 else 'jump', t
    elif op in (4, 5, 0x14, 0x15):
        if op == 4 and rs == 0 and rt == 0: return set(), set(), 'jump', btgt
        return {rs, rt}, set(), 'likely' if op >= 0x14 else 'branch', btgt
    elif op in (6, 7, 0x16, 0x17):
        return {rs}, set(), 'likely' if op >= 0x16 else 'branch', btgt
    elif 8 <= op <= 0xE or op in (0x18, 0x19): R, W = {rs}, {rt}
    elif op == 0xF: W = {rt}
    elif op in (0x10, 0x11, 0x12):
        if rs in (0, 1, 2): W = {rt}
        elif rs in (4, 5, 6): R = {rt}
        elif op == 0x11 and rs == 8:
            return set(), set(), 'likely' if rt & 2 else 'branch', btgt
    # lwl/lwr/ldl/ldr merge into rt, but the compiler emits them in pairs that write all of rt: a write
    elif 0x20 <= op <= 0x27 or op in (0x30, 0x34, 0x37): R, W = {rs}, {rt}
    elif 0x28 <= op <= 0x2E or op in (0x38, 0x3C, 0x3F): R = {rs, rt}
    elif op in (0x2F, 0x31, 0x35, 0x39, 0x3D): R = {rs}
    return R - {0}, W - {0}, None, None


V0N = 2


def walk(code, start, limit=256):
    """READ / PASS / None for the path(s) from start (the instruction after a jal's delay slot)."""
    todo, seen, n = [start], set(), 0
    res = None
    while todo and n < limit:
        a = todo.pop()
        while code.ok(a) and a not in seen and n < limit:
            seen.add(a); n += 1
            rd, wr, kind, tgt = decode(code.word(a), a)
            if V0N in rd:
                return 'READ', a
            if kind is None:
                if V0N in wr:
                    break
                a += 4
                continue
            sr, sw, _k, _t = decode(code.word(a + 4), a + 4)
            if V0N in sr:
                return 'READ', a + 4
            if kind == 'call':
                break   # the next call returns its own v0
            if kind == 'jr':
                if V0N not in sw and tgt == 31:
                    res = res or ('PASS', a)
                break   # jr ra ends the caller; a jump table is not followed
            if kind == 'jump':
                if V0N not in sw:
                    todo.append(tgt)
                break
            # conditional: taken path runs the slot; not taken runs it too unless likely
            if V0N not in sw:
                todo.append(tgt)
            if kind == 'likely' or V0N not in sw:
                todo.append(a + 8)
            break
    return res if res else (None, None)


def load_allow():
    p = os.path.join(HERE, 'data', 'voidret_allow.txt')
    allow = {}
    if os.path.exists(p):
        for line in open(p):
            t = line.split(None, 2)
            if len(t) >= 2 and not t[0].startswith('#'):
                allow[(int(t[0], 16), int(t[1], 16))] = t[2].strip() if len(t) > 2 else ''
    return allow


OVL = 0x8038A400


def fkey(img, a):
    """a function's identity: overlay addresses belong to the image that holds them"""
    return (img if a >= OVL else 'main', a)


def main():
    if not os.path.exists(romimg.ROM_PATH):
        print('voidret: SKIP (no ROM at %s; GC_ROM names it)' % romimg.ROM_PATH)
        return 2
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    disp = load_dispatch(args[0] if args else os.path.join(ROOT, 'tools', 'coverage', 'data', 'dispatch.tsv'))
    void = {a: v[0][0] for a, v in disp.items() if all(r == 'v' for _n, r, _t in v)}
    seg = images()
    allow, used = load_allow(), set()
    rows, starts = [], {}
    for img, (vram, data) in seg.items():
        code = Code(vram, data, TEXT[img])
        st = starts.setdefault(img, set())
        for lo, hi in TEXT[img]:
            for a in range(lo, hi, 4):
                w = code.word(a)
                if w >> 26 != 3:
                    continue
                t = (a & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
                if code.ok(t):
                    st.add(t)
                kind, at = walk(code, a + 8)
                if kind:
                    rows.append((fkey(img, t), img, a, kind, at))
    inv = {'static': 'boot', 'game': 'game', 'ovl1': 'ovl_a', 'ovl2': 'ovl_b'}   # the function inventory's starts
    p = os.path.join(ROOT, 'tools', 'plan', 'inventory', 'functions.csv')
    for line in open(p).read().splitlines()[1:]:
        t = line.split(',')
        if t[0] in inv:
            starts[inv[t[0]]].add(int(t[1], 16))
    for img in starts:
        starts[img] = sorted(starts[img] | {a for a in disp if any(lo <= a < hi for lo, hi in TEXT[img])})

    def container(img, a):
        st = starts[img]
        lo, hi = 0, len(st)
        while lo < hi:
            m = (lo + hi) // 2
            if st[m] <= a: lo = m + 1
            else: hi = m
        return fkey(img, st[lo - 1]) if lo else None

    # a function returns a value when a ROM caller reads its v0, or when it hands a callee's v0 on (PASS)
    # to a caller that returns a value (fixpoint)
    valued = {}
    for t, img, a, kind, at in rows:
        if kind == 'READ' and t not in valued:
            valued[t] = (img, a, at, None)
    changed = True
    while changed:
        changed = False
        for t, img, a, kind, at in rows:
            if kind == 'PASS' and t not in valued:
                f = container(img, a)
                if f in valued:
                    valued[t] = (img, a, at, f)
                    changed = True
    err = 0
    nvoid = 0
    for (fimg, t), (img, a, at, via) in sorted(valued.items(), key=lambda kv: kv[0][1]):
        if t not in void:
            continue
        nvoid += 1
        why = allow.get((t, a))
        if why is not None:
            used.add((t, a))
        else:
            err += 1
        if why is None or '--all' in sys.argv:
            how = ('v0 read at 0x%08X' % at) if via is None else \
                  ('v0 handed on at 0x%08X by 0x%08X, whose own v0 is used' % (at, via[1]))
            print('%s 0x%08X %s returns a value in the ROM (port ret \'v\'): jal at 0x%08X (%s), %s%s' % (
                'reviewed' if why is not None else 'ERROR', t, void[t], a, img, how, ('  # ' + why) if why else ''))
    for key in sorted(set(allow) - used):
        print('STALE allow-list line 0x%08X 0x%08X: no such finding any more (delete it)' % key)
        err += 1
    nread = sum(1 for r in rows if r[3] == 'READ')
    print('voidret: %d void ports; %d jal sites read v0, %d hand it on; %d functions return a value, %d of them '
          'void ports; %d unreviewed' % (len(void), nread, len(rows) - nread, len(valued), nvoid, err))
    return 1 if err else 0


if __name__ == '__main__':
    sys.exit(main())
