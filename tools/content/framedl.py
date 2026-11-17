#!/usr/bin/env python3
"""Walk the game's per-frame F3DEX2 display list (as left in RDRAM) and
record every object-stream draw with the modelview matrix in force.

Root: the frame DL starts with the projection load (G_MTX param 7) followed
by modelview loads (5, 3); the two frame buffers sit at 0x80062488 and
0x80073E48 in every race dump captured for references/tracks-and-roads.md (found by scanning for
DA380007). G_MTX semantics (F3DEX2): p = (w0&0xFF) ^ G_MTX_PUSH; PUSH=1,
LOAD=2, PROJECTION=4; MV' = M x MV (row vectors, N64 convention).
Mtx format: 16 s16 integer halves then 16 u16 fractions, element (r,c) at
index r*4+c, value = (int<<16|frac)/65536.
"""
import re
import f3dex2


def read_mtx(ram, a):
    m = [[0.0] * 4 for _ in range(4)]
    for i in range(16):
        hi = ram.s16(a + 2 * i)
        lo = ram.u16(a + 32 + 2 * i)
        m[i // 4][i % 4] = ((hi << 16) | lo) / 65536.0
    return m


def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def find_roots(ram):
    out = []
    for m in re.finditer(b'\xda\x38\x00\x07', ram.d[:0x200000]):
        if m.start() % 8 == 0:
            out.append(0x80000000 + m.start())
    return out


def walk(ram, root, stop_at=None, max_cmds=400000):
    """-> list of draws: dict(target, mv, depth, at)."""
    draws = []
    tlut = None        # (addr, count) of the last LOADTLUT issued by the frame DL
    timg = None
    curtex = None      # last texture program CALLED by the frame DL (wheels get theirs this way)
    mv = [[1.0 if i == j else 0.0 for j in range(4)] for i in range(4)]
    stack = []
    callstack = []
    a = root
    n = 0
    stop_at = stop_at or set()
    while n < max_cmds:
        n += 1
        w0, w1 = ram.u32(a), ram.u32(a + 4)
        op = w0 >> 24
        if op == 0xDA:
            p = (w0 & 0xFF) ^ 1
            m = read_mtx(ram, w1 | 0x80000000)
            if not (p & 4):          # modelview
                if p & 1:
                    stack.append(mv)
                mv = m if (p & 2) else mul(m, mv)
        elif op == 0xD8:
            for _ in range(max(1, w1 // 64)):
                if stack:
                    mv = stack.pop()
        elif op == 0xDE:
            tgt = w1 | 0x80000000
            push = ((w0 >> 16) & 0xFF) == 0
            if tgt in stop_at:
                draws.append({'target': tgt, 'mv': mv, 'at': a, 'depth': len(callstack), 'tlut': tlut,
                              'tex': curtex})
                a += 8
                continue
            if not (0x80000000 <= tgt < 0x80800000):
                raise f3dex2.UnknownCommand('frame DL call out of RAM at %08x -> %08x' % (a, tgt))
            # texture programs (start with FD) are not descended
            if (ram.u32(tgt) >> 24) == 0xFD:
                curtex = '%08X' % tgt
                a += 8
                continue
            if push:
                callstack.append(a + 8)
            a = tgt
            continue
        elif op == 0xFD:
            timg = w1 | 0x80000000
        elif op == 0xF0:
            tlut = (timg, ((w1 >> 14) & 0x3FF) + 1)
        elif op == 0xDF:
            if not callstack:
                return draws
            a = callstack.pop()
            continue
        elif op == 0x01:
            # geometry directly in the frame DL / a sub-DL we descended into
            if not draws or draws[-1].get('inline_at') != a:
                draws.append({'target': None, 'inline_at': a, 'mv': mv, 'at': a, 'depth': len(callstack)})
        a += 8
    raise f3dex2.UnknownCommand('frame DL from %08x did not end' % root)
