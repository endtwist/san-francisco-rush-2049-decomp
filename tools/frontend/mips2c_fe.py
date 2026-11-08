#!/usr/bin/env python3
"""mips2c_fe.py — static 1:1 translator: ROM MIPS function -> C over FeCpu.

Produces T3 ("mechanical translation") functions for gamecore/frontend.
Every instruction becomes one C statement on the register file c->r/c->f
and the RDRAM mirror accessors; branches become gotos with the delay slot
emitted in the architecturally correct place. Independent of the test
interpreter (test/mipsi.c), so a differential PASS is a real cross-check.

usage: mips2c_fe.py <dump.bin> <out.c> <addr> [<addr> ...]
"""
import sys, os, json, re
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rdram

SYMS = '/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'
SIZES = {}
for s in json.load(open(SYMS)):
    if s['name'] in ('main', 'ovl1', 'boot'):
        for f in s['functions']:
            SIZES[f['vram']] = f['size']

def sx16(v): return v - 0x10000 if v & 0x8000 else v

class Fn:
    def __init__(self, r, addr):
        self.r = r; self.addr = addr; self.size = SIZES[addr]
        self.words = [r.u32(addr + 4 * i) for i in range(self.size // 4)]
        self.end = addr + self.size

    def inside(self, a): return self.addr <= a < self.end

def is_branch(w):
    op = w >> 26
    if op in (0x04, 0x05, 0x06, 0x07, 0x14, 0x15, 0x16, 0x17, 0x02, 0x03): return True
    if op == 0x01: return True
    if op == 0x00 and (w & 63) in (0x08, 0x09): return True
    if op == 0x11 and ((w >> 21) & 31) == 0x08: return True
    return False

def R(n): return f'c->r[{n}]'

def jump_table(fn, idx):
    """find the table for a 'jr $tX' at instruction idx: pattern
    sltiu at,tY,N ; ... lui at,HI ; addu at,at,tZ ; lw tX,LO(at) ; jr tX"""
    hi = None; lo = None; n = None
    for k in range(idx - 1, max(0, idx - 12), -1):
        w = fn.words[k]; op = w >> 26
        if op == 0x23 and lo is None: lo = sx16(w & 0xFFFF); base_reg = (w >> 21) & 31
        elif op == 0x0F and lo is not None and hi is None and ((w >> 16) & 31) == base_reg: hi = (w & 0xFFFF) << 16
        elif op == 0x0B and n is None: n = sx16(w & 0xFFFF)
    if hi is None or lo is None or n is None:
        raise SystemExit(f'cannot decode jump table at {fn.addr + 4*idx:08X}')
    base = (hi + lo) & 0xFFFFFFFF
    return [fn.r.u32(base + 4 * i) for i in range(n)]

def translate_one(w, pc, fn):
    """non-branch instruction -> C statement(s)"""
    op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31; rd = (w >> 11) & 31
    sa = (w >> 6) & 31; imm = sx16(w & 0xFFFF); uimm = w & 0xFFFF
    fs, ft, fd = rd, rt, sa
    ea = f'({R(rs)} + 0x{imm & 0xFFFFFFFF:X}u)'
    def setr(n, expr):
        return f'{R(n)} = {expr};' if n else '/* write to $zero */;'
    if w == 0: return ';'
    if op == 0x00:
        fu = w & 63
        t = {0x00: f'{R(rt)} << {sa}', 0x02: f'{R(rt)} >> {sa}', 0x03: f'(u32)((s32){R(rt)} >> {sa})',
             0x04: f'{R(rt)} << ({R(rs)} & 31)', 0x06: f'{R(rt)} >> ({R(rs)} & 31)',
             0x07: f'(u32)((s32){R(rt)} >> ({R(rs)} & 31))',
             0x10: 'c->hi', 0x12: 'c->lo',
             0x20: f'{R(rs)} + {R(rt)}', 0x21: f'{R(rs)} + {R(rt)}', 0x22: f'{R(rs)} - {R(rt)}', 0x23: f'{R(rs)} - {R(rt)}',
             0x24: f'{R(rs)} & {R(rt)}', 0x25: f'{R(rs)} | {R(rt)}', 0x26: f'{R(rs)} ^ {R(rt)}',
             0x27: f'~({R(rs)} | {R(rt)})', 0x2A: f'(u32)((s32){R(rs)} < (s32){R(rt)})', 0x2B: f'(u32)({R(rs)} < {R(rt)})'}
        if fu in t: return setr(rd, t[fu])
        if fu == 0x11: return f'c->hi = {R(rs)};'
        if fu == 0x13: return f'c->lo = {R(rs)};'
        if fu == 0x18: return f'{{ int64_t m = (int64_t)(s32){R(rs)} * (s32){R(rt)}; c->lo = (u32)m; c->hi = (u32)(m >> 32); }}'
        if fu == 0x19: return f'{{ uint64_t m = (uint64_t){R(rs)} * {R(rt)}; c->lo = (u32)m; c->hi = (u32)(m >> 32); }}'
        if fu == 0x1A: return (f'{{ s32 a = (s32){R(rs)}, b = (s32){R(rt)}; if (b == 0) {{ c->lo = a < 0 ? 1u : 0xFFFFFFFFu; c->hi = (u32)a; }} '
                               f'else if (a == (s32)0x80000000 && b == -1) {{ c->lo = (u32)a; c->hi = 0; }} '
                               f'else {{ c->lo = (u32)(a / b); c->hi = (u32)(a % b); }} }}')
        if fu == 0x1B: return f'{{ u32 a = {R(rs)}, b = {R(rt)}; if (b == 0) {{ c->lo = 0xFFFFFFFFu; c->hi = a; }} else {{ c->lo = a / b; c->hi = a % b; }} }}'
        if fu == 0x0F: return ';'
        if fu in (0x0D, 0x34): return f'fe_t3_fatal(0x{pc:08X}u, "break/trap");'
        raise SystemExit(f'unhandled SPECIAL {fu:02X} at {pc:08X}')
    if op in (0x08, 0x09): return setr(rt, f'{R(rs)} + 0x{imm & 0xFFFFFFFF:X}u')
    if op == 0x0A: return setr(rt, f'(u32)((s32){R(rs)} < {imm})')
    if op == 0x0B: return setr(rt, f'(u32)({R(rs)} < 0x{imm & 0xFFFFFFFF:X}u)')
    if op == 0x0C: return setr(rt, f'{R(rs)} & 0x{uimm:X}u')
    if op == 0x0D: return setr(rt, f'{R(rs)} | 0x{uimm:X}u')
    if op == 0x0E: return setr(rt, f'{R(rs)} ^ 0x{uimm:X}u')
    if op == 0x0F: return setr(rt, f'0x{uimm << 16:08X}u')
    if op == 0x20: return setr(rt, f'(u32)(s32)fe_rs8{ea}')
    if op == 0x21: return setr(rt, f'(u32)(s32)fe_rs16{ea}')
    if op == 0x23: return setr(rt, f'fe_r32{ea}')
    if op == 0x24: return setr(rt, f'(u32)fe_r8{ea}')
    if op == 0x25: return setr(rt, f'(u32)fe_r16{ea}')
    if op == 0x28: return f'fe_w8({ea}, {R(rt)});'
    if op == 0x29: return f'fe_w16({ea}, {R(rt)});'
    if op == 0x2B: return f'fe_w32({ea}, {R(rt)});'
    if op == 0x2F: return ';'
    if op == 0x31: return f'c->f[{ft}] = fe_r32{ea};'
    if op == 0x39: return f'fe_w32({ea}, c->f[{ft}]);'
    if op == 0x35: return f'{{ u32 a = {ea}; c->f[{ft + 1}] = fe_r32(a); c->f[{ft}] = fe_r32(a + 4); }}'
    if op == 0x3D: return f'{{ u32 a = {ea}; fe_w32(a, c->f[{ft + 1}]); fe_w32(a + 4, c->f[{ft}]); }}'
    if op == 0x11:
        if rs == 0x00: return setr(rt, f'c->f[{fs}]')
        if rs == 0x02: return setr(rt, '0x00000000u' if fs != 31 else '(u32)(c->fcc << 23)')
        if rs == 0x04: return f'c->f[{fs}] = {R(rt)};'
        if rs == 0x06: return '/* ctc1 (rounding mode assumed nearest) */;'
        if rs in (0x10, 0x11):
            fu = w & 63; d = rs == 0x11
            A = f'fe_cd(c, {fs})' if d else f'fe_cf(c, {fs})'
            B = f'fe_cd(c, {ft})' if d else f'fe_cf(c, {ft})'
            st = (lambda e: f'fe_csd(c, {fd}, {e});') if d else (lambda e: f'fe_csf(c, {fd}, {e});')
            if fu >= 0x30: return f'c->fcc = fe_fcmp({A}, {B}, {fu & 15});'
            if fu == 0x00: return st(f'{A} + {B}')
            if fu == 0x01: return st(f'{A} - {B}')
            if fu == 0x02: return st(f'{A} * {B}')
            if fu == 0x03: return st(f'{A} / {B}')
            if fu == 0x04: return st(f'sqrt({A})' if d else f'sqrtf({A})')
            if fu == 0x05: return st(f'fabs({A})' if d else f'fabsf({A})')
            if fu == 0x06: return (f'c->f[{fd}] = c->f[{fs}]; c->f[{fd + 1}] = c->f[{fs + 1}];' if d else f'c->f[{fd}] = c->f[{fs}];')
            if fu == 0x07: return st(f'-{A}')
            if fu in (0x0C, 0x0D, 0x0E, 0x0F): return f'c->f[{fd}] = (u32)fe_cvtw({A}, {fu - 0x0C});'
            if fu == 0x24: return f'c->f[{fd}] = (u32)fe_cvtw({A}, 0);'
            if fu == 0x20 and d: return f'fe_csf(c, {fd}, (f32){A});'
            if fu == 0x21 and not d: return f'fe_csd(c, {fd}, (double){A});'
            raise SystemExit(f'unhandled COP1 fmt {rs:X} fn {fu:02X} at {pc:08X}')
        if rs == 0x14:
            fu = w & 63
            if fu == 0x20: return f'fe_csf(c, {fd}, (f32)(s32)c->f[{fs}]);'
            if fu == 0x21: return f'fe_csd(c, {fd}, (double)(s32)c->f[{fs}]);'
        raise SystemExit(f'unhandled COP1 rs {rs:X} at {pc:08X}')
    raise SystemExit(f'unhandled opcode {op:02X} at {pc:08X} ({w:08X})')

def branch_cond(w, pc):
    op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31
    if op in (0x04, 0x14): return f'{R(rs)} == {R(rt)}', op == 0x14
    if op in (0x05, 0x15): return f'{R(rs)} != {R(rt)}', op == 0x15
    if op in (0x06, 0x16): return f'(s32){R(rs)} <= 0', op == 0x16
    if op in (0x07, 0x17): return f'(s32){R(rs)} > 0', op == 0x17
    if op == 0x01:
        if rt in (0, 2, 0x10): return f'(s32){R(rs)} < 0', rt == 2
        if rt in (1, 3, 0x11): return f'(s32){R(rs)} >= 0', rt == 3
    if op == 0x11:
        tf = rt & 1; lk = (rt & 2) != 0
        return ('c->fcc' if tf else '!c->fcc'), lk
    raise SystemExit(f'bad branch {w:08X} at {pc:08X}')

def translate(fn):
    n = len(fn.words)
    labels = set()
    tables = {}
    for i, w in enumerate(fn.words):
        pc = fn.addr + 4 * i; op = w >> 26
        if is_branch(w) and op not in (0x00, 0x02, 0x03):
            labels.add((pc + 4 + (sx16(w & 0xFFFF) << 2)) & 0xFFFFFFFF)
        if op == 0x02:
            t = (pc & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            if fn.inside(t): labels.add(t)
        if op == 0x00 and (w & 63) == 0x08 and ((w >> 21) & 31) != 31:
            tbl = jump_table(fn, i); tables[pc] = tbl; labels.update(tbl)
        if op == 0x01 and ((w >> 16) & 31) in (0x10, 0x11):
            raise SystemExit(f'bltzal/bgezal at {pc:08X} unsupported')
    out = [f'/* T3 mechanical translation of ROM 0x{fn.addr:08X} ({fn.size} B) — GENERATED by tools/frontend/mips2c_fe.py */',
           f'void fe_t3_{fn.addr:08X}(FeCpu *c)', '{', '    u32 bt; int bc; (void)bt; (void)bc;']
    i = 0
    delay_of = set()
    while i < n:
        w = fn.words[i]; pc = fn.addr + 4 * i
        if pc in labels: out.append(f'L_{pc:08X}:;')
        if not is_branch(w):
            out.append(f'    {translate_one(w, pc, fn)}  /* {pc:08X} */')
            i += 1; continue
        # branch / jump with delay slot at i+1
        dw = fn.words[i + 1]; dpc = pc + 4
        if is_branch(dw): raise SystemExit(f'branch in delay slot at {dpc:08X}')
        dly = translate_one(dw, dpc, fn)
        op = w >> 26
        if op == 0x02 or op == 0x03:
            t = (pc & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            if op == 0x03:
                out.append(f'    {dly}  /* {dpc:08X} delay */')
                out.append(f'    c->r[31] = 0x{pc + 8:08X}u; fe_t3_call(c, 0x{t:08X}u);  /* {pc:08X} jal */')
            elif fn.inside(t):
                out.append(f'    {dly}  /* {dpc:08X} delay */')
                out.append(f'    goto L_{t:08X};  /* {pc:08X} j */')
            else:
                out.append(f'    {dly}  /* {dpc:08X} delay */')
                out.append(f'    fe_t3_call(c, 0x{t:08X}u); return;  /* {pc:08X} j (tail call) */')
        elif op == 0x00:
            fu = w & 63; rs = (w >> 21) & 31; rd = (w >> 11) & 31
            if fu == 0x08 and rs == 31:
                out.append(f'    {dly}  /* {dpc:08X} delay */')
                out.append(f'    return;  /* {pc:08X} jr ra */')
            elif fu == 0x08:
                out.append(f'    bt = {R(rs)};  /* {pc:08X} jr (jump table) */')
                out.append(f'    {dly}  /* {dpc:08X} delay */')
                out.append('    switch (bt) {')
                for t in sorted(set(tables[pc])):
                    out.append(f'    case 0x{t:08X}u: goto L_{t:08X};')
                out.append(f'    default: fe_t3_fatal(0x{pc:08X}u, "jump table target"); return;')
                out.append('    }')
            else:  # jalr
                out.append(f'    bt = {R(rs)};  /* {pc:08X} jalr */')
                out.append(f'    {dly}  /* {dpc:08X} delay */')
                out.append(f'    c->r[{rd}] = 0x{pc + 8:08X}u; fe_t3_call(c, bt);')
        else:
            cond, likely = branch_cond(w, pc)
            t = (pc + 4 + (sx16(w & 0xFFFF) << 2)) & 0xFFFFFFFF
            if not fn.inside(t): raise SystemExit(f'branch out of function at {pc:08X}')
            if likely:
                out.append(f'    if ({cond}) {{ {dly} goto L_{t:08X}; }}  /* {pc:08X} likely, delay {dpc:08X} */')
            else:
                out.append(f'    bc = {cond};  /* {pc:08X} */')
                out.append(f'    {dly}  /* {dpc:08X} delay */')
                out.append(f'    if (bc) goto L_{t:08X};')
        # delay slot reachable by its own label?
        if dpc in labels:
            out.append(f'    goto L_{pc + 8:08X};')
            out.append(f'L_{dpc:08X}:;')
            out.append(f'    {dly}  /* {dpc:08X} (as branch target) */')
            labels.add(pc + 8)
        i += 2
    if (fn.end) in labels: out.append(f'L_{fn.end:08X}:;')
    out.append('}')
    # labels added late (pc+8 after reachable delay slot) must exist
    text = '\n'.join(out)
    for l in labels:
        if f'L_{l:08X}:' not in text:
            raise SystemExit(f'label {l:08X} not emitted in {fn.addr:08X}')
    return text

def main():
    r = rdram.load(sys.argv[1])
    outp = sys.argv[2]
    addrs = [int(a, 16) for a in sys.argv[3:]]
    parts = ['/* GENERATED by tools/frontend/mips2c_fe.py — do not edit by hand.',
             ' * T3 mechanical translations of ROM functions (see fe_cpu.h).',
             f' * source dump: {os.path.basename(sys.argv[1])} */',
             '#include "fe_cpu.h"', '#pragma GCC diagnostic ignored "-Wunused-label"', '']
    for a in addrs:
        parts.append(f'void fe_t3_{a:08X}(FeCpu *c);')
    parts.append('')
    for a in addrs:
        parts.append(translate(Fn(r, a))); parts.append('')
    parts.append('const struct { u32 addr; FeT3Fn fn; } fe_t3_table[] = {')
    for a in addrs: parts.append(f'    {{0x{a:08X}u, fe_t3_{a:08X}}},')
    parts.append('    {0, 0}\n};')
    open(outp, 'w').write('\n'.join(parts) + '\n')
    print(f'wrote {len(addrs)} functions to {outp}')

if __name__ == '__main__':
    main()
