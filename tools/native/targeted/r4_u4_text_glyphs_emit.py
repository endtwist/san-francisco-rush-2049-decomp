"""Seeds for text_glyphs_emit (0x800B6788): the sessions draw single-line strings with the draw flags 0. Here the font, glyph table and page words of a recorded call (the call with the
most touched words among the recorded ones: the model reads them as 0 where the call did not touch them) with other strings: newlines (the line gap and the two header heights),
spaces, characters the table maps to no glyph, repeated pairs (the kerning rows), the 16-bit form (0xFF prefix), lengths 1, 2 and 3 (the early exit at `count <= 0`), a
character count that stops before the terminator, the draw flags word with bit 0x20 (the fade byte of the colour: float to unsigned conversion of values below 0, in range and
above 255), the cursor and the character gap. The calls are the font refresh, ui_clip_rect_set, ui_draw_flags_set / _clear, ui_palette_set, tex_image_load_emit and draw_tex_rect
(registry calls: the declared log, computed by a model of the original's loop). Entry only; the reference records the result (seed_cases.py)."""
import glob
import os
import random
import struct

import dcc_lib

TEMPLATE = {'addr': 0x800B6788, 'sym': b'game/frontend/text_glyphs_emit.c', 'ret': 'v', 'sp': 0x8081A538}
CASES = os.environ.get('DC_CASES') or '/tmp/native-r4-U4-frontend-save-text/cases'
REFRESH, CLIP, FSET, FCLR, PAL, TEXLOAD, RECT = 0x800B3D18, 0x8008A3E4, 0x800878E0, 0x8008705C, 0x8008A148, 0x80087A08, 0x80087110
STR = 0x80155200


def base_case():
    best = None
    for f in sorted(glob.glob(CASES + '/*/800B6788.dcc')):
        for c in dcc_lib.read(f):
            if best is None or len(c['w']) > len(best['w']):
                best = c
    return best


def f2u_rz(f):
    """IDO unsigned float to int under round-to-zero"""
    f = struct.unpack('<f', struct.pack('<I', f))[0]
    if -2147483648.0 <= f < 2147483648.0:
        r = int(f)
        return 0xFFFFFFFF if r < 0 else r
    g = f - 2147483648.0
    if -2147483648.0 <= g < 2147483648.0:
        return (int(g) & 0xFFFFFFFF) | 0x80000000
    return 0xFFFFFFFF


def seeds(D):
    base = base_case()
    words = {a | 0x80000000: e for a, e, x in base['w']}
    glyph_chars = []
    cg = {}

    def rd(a, n=4):
        v = words.get(a & ~3, 0)
        return v

    def u8(a):
        return (rd(a) >> (24 - 8 * (a & 3))) & 255

    def s8(a):
        v = u8(a)
        return v - 256 if v & 128 else v

    def u16(a):
        return (u8(a) << 8) | u8(a + 1)

    def s16(a):
        v = u16(a)
        return v - 65536 if v & 0x8000 else v

    bank, glyphs, page0 = rd(0x801497F0), rd(0x80149800), rd(0x80149820)
    for ch in range(256):
        g = s16(0x80149878 + 2 * ch)
        if g >= 0 and ch != 32:
            glyph_chars.append(ch)
    glyph_chars = [c for c in glyph_chars if rd(glyphs + 12 * s16(0x80149878 + 2 * c)) != 0 and u8(glyphs + 12 * s16(0x80149878 + 2 * c) + 8) != 0] or glyph_chars
    rnd = random.Random(1234)
    out = []

    def one(string, length, flags, fade, x, y, gap, lgap, wide):
        w = dict(words)
        raw = bytes(string)
        for i in range(0, len(raw), 4):
            w[STR + i] = int.from_bytes(raw[i:i + 4].ljust(4, b'\0'), 'big')
        w[0x80149B88] = flags
        w[0x80114748] = fade
        w[0x80149D90] = (w.get(0x80149D90, 0) & 0xFFFF0000) | (x & 0xFFFF)
        w[0x80149D9C] = (w.get(0x80149D9C, 0) & 0xFFFF0000) | (y & 0xFFFF)
        w[0x80149B70] = (gap & 0xFF) << 24
        w[0x80149B60] = (lgap & 0xFF) << 24

        def b(a):
            v = w.get(a & ~3, 0)
            return (v >> (24 - 8 * (a & 3))) & 255

        def sb(a):
            v = b(a)
            return v - 256 if v & 128 else v

        def h16(a):
            return (b(a) << 8) | b(a + 1)

        def sh16(a):
            v = h16(a)
            return v - 65536 if v & 0x8000 else v

        sw, sh = w.get(0x8002AFC0, 0x140), w.get(0x8002AFC4, 0xDC)
        fmt, siz = w.get(0x80149B08, 0), w.get(0x80149B28, 0)
        kids = [D.kid(REFRESH, [0]), D.kid(CLIP, [0, 0, sw - 1, sh - 1]), D.kid(FSET, [flags]), D.kid(FCLR, [~flags & 0xFFFFFFFF])]
        col = w.get(0x80149B48, 0)
        if flags & 0x20:
            col = (col & 0xFFFFFF00) | (f2u_rz(fade) & 0xFF)
            w[0x80149B48] = w.get(0x80149B48, 0)
        kids.append(D.kid(PAL, [0x80149B48, fmt, siz, 0]))

        def page_setup(pg):
            a3, v1 = h16(pg + 0x10), h16(pg + 0x12)
            img = w.get((pg + 0x18) & ~3, 0)
            kids.append(D.kid(TEXLOAD, [img, fmt & 0xFFFF, siz & 0xFFFF, a3, v1, 0, 0, (a3 - 1) & 0xFFFFFFFF, (v1 - 1) & 0xFFFFFFFF, 0, 0]))
        page_setup(page0)
        s0 = length & 0xFFFF
        if raw[0] == 0xFF:
            s0 = (s0 - 2) & 0xFFFF
            t2, is_wide, step = STR + 1, 1, 2
        else:
            s0 = (s0 - 1) & 0xFFFF
            t2, is_wide, step = STR, 0, 1
        s2, s4, v1, s6, s3 = s16w(x), s16w(y), -1, 0, 0
        count = s0
        if count > 0x7FFFFFFF:
            count -= 1 << 32
        if count > 0:
            while True:
                if is_wide:
                    s1 = (b(t2 + s3) << 8) | b(t2 + s3 + 1)
                else:
                    s1 = b(t2 + s3)
                nxt = None
                if s1 == 0x0A:
                    s2 = s16w(x)
                    s4 = s4 + b(bank + 2) + b(bank + 3) + lgap_s8(lgap)
                    s1 = -1
                elif s1 == 0x20 or s1 >= 0x100 or sh16(0x80149878 + s1 * 2) < 0:
                    s1 = -1
                    if b(bank + 9) == 0:
                        s2 += b(bank + 7)
                    else:
                        s2 += b(bank + 6) + sb(0x80149B70)
                else:
                    gi = sh16(0x80149878 + s1 * 2)
                    s1 = gi
                    if v1 > 0:
                        if b(bank + 0xA) != 0 and b(bank + 9) == 0:
                            rowaddr = w.get((glyphs + gi * 12) & ~3, 0)
                            s2 -= b(rowaddr + v1)
                    g = glyphs + gi * 12
                    t0 = b(g + 5)
                    if s6 != t0:
                        s6 = t0
                        page_setup(w.get((0x80149820 + t0 * 4) & ~3, 0))
                    t1, gw = b(g + 8), b(g + 6)
                    off = 0
                    if b(bank + 9) != 0:
                        num = b(bank + 6) - t1 + gw - 1
                        off = int(num / 2)
                    a0 = off + s2
                    t7, gh = b(g + 9), b(g + 7)
                    kids.append(D.kid(RECT, [a0 & 0xFFFFFFFF, s4 & 0xFFFFFFFF, (t1 + a0 - gw) & 0xFFFFFFFF, (t7 + s4 - gh) & 0xFFFFFFFF, gw, gh]))
                    adv = b(bank + 6) if b(bank + 9) != 0 else b(g + 8) - b(g + 6) + 1
                    s2 = s2 + adv + sb(0x80149B70)
                v1 = s1
                s3 += step
                if not s3 < count:
                    break
        return {'args': [STR, length], 'words': w, 'kids': kids}

    def s16w(v):
        v &= 0xFFFF
        return v - 65536 if v & 0x8000 else v

    def lgap_s8(v):
        v &= 0xFF
        return v - 256 if v & 0x80 else v

    plain = glyph_chars[:12] or [65, 66, 67]
    sp = lambda n: [rnd.choice(plain) for _ in range(n)]
    strs = []
    for n in (1, 2, 3, 6, 11):
        strs.append(sp(n) + [0])
    strs.append(sp(3) + [0x0A] + sp(4) + [0])
    strs.append([0x0A] + sp(2) + [0])
    strs.append(sp(2) + [0x20] + sp(3) + [0])
    strs.append([0x20, 0x20] + sp(2) + [0])
    strs.append(sp(2) + [0x7F, 1] + sp(2) + [0])
    strs.append([plain[0]] * 4 + [plain[1]] * 3 + [0])
    strs.append(sp(10) + [0x0A] + sp(10) + [0x0A] + sp(3) + [0])
    for s in strs:
        for flags, fade, x, y, gap, lgap in ((0, 0, 20, 30, 1, 2), (0x20, 0x3F800000, -5, 7, 0xFF, 0xFD), (0x20, 0x43700000, 100, -20, 0, 0),
                                              (0x20, 0xBF800000, 3, 4, 2, 1), (0x20, 0x4F000000, 0, 0, 3, 3), (0x20, 0x4F800000, 0, 0, 3, 3)):
            if flags == 0x20 and (len(s) > 8 or s[0] == 0x0A):
                continue
            for length in (len(s), len(s) - 1, 2, 3, len(s) + 3):
                if length < 0:
                    continue
                out.append(one(bytes(s), length, flags, fade, x, y, gap, lgap, 0))
    # 16-bit strings: 0xFF prefix, two bytes a character
    for chars in (sp(3), sp(5) + [0x0A] + sp(2), [0x20] + sp(2), sp(2) + [0x120, 0x2000] + sp(1)):
        raw = bytes([0xFF] + [c2 for c in chars for c2 in (c >> 8, c & 255)] + [0, 0])
        for length in (len(raw), len(raw) - 2, 3, 4):
            out.append(one(raw, length, 0, 0, 12, 14, 1, 2, 1))
    return out
