#!/usr/bin/env python3
"""xref.py ADDR[,ADDR...] : find code computing these addresses (lui+addiu/lw/sw within 16 insns)
and jal calls to them, across boot, game code, ovl_a and ovl_b."""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import romimg

def segments(img):
    r = img.r
    yield 'boot', romimg.BOOT_VRAM, r[0x1000:0x283D0]
    yield 'game', romimg.GAME_VRAM, img.segs[1][1]
    for k in 'ab':
        o, _ = romimg.inflate_at(r, img.ovl_rom[k])
        yield 'ovl' + k, romimg.OVL_VRAM, o

def scan(img, targets, window=16):
    hits = []
    for name, base, b in segments(img):
        n = len(b) // 4
        ws = struct.unpack('>%dI' % n, b[:n * 4])
        lui = {}
        for i, w in enumerate(ws):
            op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31; imm = w & 0xFFFF
            simm = imm - 0x10000 if imm & 0x8000 else imm
            pc = base + 4 * i
            if op == 3:
                t = ((w & 0x3FFFFFF) << 2) | (pc & 0xF0000000)
                if t in targets: hits.append((name, pc, 'jal', t))
            if op == 0xF:
                lui[rt] = (imm << 16, i); continue
            if rs in lui and i - lui[rs][1] <= window and op in (9, 0x23, 0x2B, 0x20, 0x24, 0x21, 0x25, 0x28, 0x29, 0x31, 0x39, 0x0D):
                a = (lui[rs][0] + simm) & 0xFFFFFFFF if op != 0x0D else lui[rs][0] | imm
                for t in targets:
                    if isinstance(t, tuple):
                        if t[0] <= a < t[1]: hits.append((name, pc, 'ref', a))
                    elif a == t: hits.append((name, pc, 'ref', a))
            if op in (9, 0xF, 0x23, 0x21, 0x25, 0x24, 0x20, 0x0D) and rt in lui and not (op in (9, 0x0D) and rs == rt):
                if op != 0xF: lui.pop(rt, None)
    return hits

if __name__ == '__main__':
    img = romimg.Image()
    ts = set()
    for a in sys.argv[1].split(','):
        if '-' in a:
            lo, hi = a.split('-'); ts.add((int(lo, 16), int(hi, 16)))
        else: ts.add(int(a, 16))
    for h in scan(img, ts):
        print('%s %08X %s %08X' % h)
