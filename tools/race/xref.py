#!/usr/bin/env python3
"""xref.py jal TARGET  -> list call sites of TARGET in resident main code.
   xref.py addr ADDR   -> list lui/(addiu|lw|sw|lh|...) pairs resolving to ADDR (+-range)
   xref.py fn ADDR     -> containing function (rom_symbols.json boundaries)
"""
import sys, struct, json, bisect
from mdis import ram
LO, HI = 0x80086A50, 0x80110000
SYMS = '/Users/joshuagross/Source/rush-2149-rebuild/SFRush2049-decomp/data/rom_symbols.json'
_f = []
def funcs():
    if not _f:
        for s in json.load(open(SYMS)):
            if s['name'] in ('main', 'boot'):
                for f in s['functions']:
                    _f.append((f['vram'], f['size'], f['name']))
        _f.sort()
    return _f
def fn_of(a):
    fs = funcs(); i = bisect.bisect_right([x[0] for x in fs], a) - 1
    if i >= 0 and fs[i][0] <= a < fs[i][0] + fs[i][1]: return fs[i]
    return None
def code():
    r = ram(); return r[LO & 0x1FFFFFF: HI & 0x1FFFFFF]
def jal_sites(t):
    c = code(); want = 0x0C000000 | ((t >> 2) & 0x3FFFFFF)
    return [LO + i for i in range(0, len(c), 4) if struct.unpack_from('>I', c, i)[0] == want]
def addr_sites(target, rng=0):
    c = code(); out = []
    n = len(c) // 4
    W = struct.unpack('>%dI' % n, c[:n*4])
    for i, w in enumerate(W):
        if w >> 26 == 0x0F:  # lui
            rt = (w >> 16) & 31; hi = (w & 0xFFFF) << 16
            for j in range(i + 1, min(i + 24, n)):
                w2 = W[j]; op = w2 >> 26
                if op in (0x09, 0x20, 0x21, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2B, 0x31, 0x39, 0x35, 0x3D) and ((w2 >> 21) & 31) == rt:
                    imm = w2 & 0xFFFF; imm = imm - 0x10000 if imm & 0x8000 else imm
                    a = (hi + imm) & 0xFFFFFFFF
                    if target <= a <= target + rng: out.append((LO + j*4, a))
                if w2 >> 26 == 0x0F and ((w2 >> 16) & 31) == rt: break
    return out
if __name__ == '__main__':
    k, a = sys.argv[1], int(sys.argv[2], 16)
    if k == 'jal':
        for s in jal_sites(a): f = fn_of(s); print('0x%08X in %s' % (s, f and '%s(0x%X)' % (f[2], f[0])))
    elif k == 'addr':
        r = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0
        for s, v in addr_sites(a, r): f = fn_of(s); print('0x%08X -> 0x%08X in %s' % (s, v, f and '0x%X' % f[0]))
    elif k == 'fn':
        print(fn_of(a))
