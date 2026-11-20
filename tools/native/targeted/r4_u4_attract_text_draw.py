"""Seeds for attract_text_draw (0x8010A53C): the sessions reach one corner and one page. Here: game-state bit 8 clear / set, the flag word 0x80138660 zero / not, the blit's hide byte
0 / 1 (UpdateBlit when it changes), the corner mode 0 .. 4, the inset 0x801543A8, the line count 0 .. 3, the page index 0 .. 2 with its title entry (header halfword 0 indexes
lang_text.strings) and page lines (0x80114A0C + page * 44). The calls are UpdateBlit, the text lock, text_font_set, text_color_set and text_draw (registry calls: the declared
log). Entry only; the reference records the result (seed_cases.py)."""
import itertools

TEMPLATE = {'addr': 0x8010A53C, 'sym': b'game/frontend/attract_text_draw.c', 'ret': 'i', 'sp': 0x8081A538}

UPDATE, RECV, SEND, FONT, COLOR, DRAW = 0x80094EC8, 0x80007270, 0x800075E0, 0x800B4200, 0x800B74A0, 0x800B71D4
LOCK, BLIT = 0x801461D0, 0x80146210 + 64 * 2
GSTATE, FLAG, MODE, INSET, COUNT, PAGE, ROWS = 0x801174B4, 0x80138660, 0x801543A0, 0x801543A8, 0x801543B0, 0x80154394, 0x80114A0C
HDR, STRINGS = 0x8017A4EC, 0x8017A4F0
HTAB, STAB = 0x8019E000, 0x8019E100


def s16(v):
    return ((v + 0x8000) & 0xFFFF) - 0x8000


def seeds(D):
    out = []
    for g8, flag, hide0, mode, count, page in itertools.product((0, 8), (0, 1), (0, 1), (0, 1, 2, 3, 4), (0, 1, 3), (0, 1, 2)):
        if (g8, flag) != (8, 1) and (mode, count, page) != (0, 1, 0):
            continue
        idx = 2 + page
        inset = 20 + 5 * page
        words = {GSTATE: 0x2000000 | g8, FLAG: flag, BLIT + 0x18: hide0 << 8, MODE: mode, INSET: inset, COUNT: count, PAGE: page,
                 HDR: HTAB, HTAB: 7 << 16, STRINGS: STAB, STAB + 7 * 4 + page * 4: 0x8019DA00 + page * 0x40}
        for i in range(3):
            words[ROWS + page * 44 + i * 4] = 0x8019DB00 + page * 0x100 + i * 0x20
        hv = 1 if (g8 == 0 or flag == 0) else 0
        kids = []
        if hv != hide0:
            kids.append(D.kid(UPDATE, [BLIT]))
        if not hv:
            if mode == 0:
                x, y = 30, 30
            elif mode == 1:
                x, y = 0x122 - inset, 30
            elif mode == 2:
                x, y = 30, 0x9B - count * 10
            else:
                x, y = 0x122 - inset, 0x9B - count * 10
            kids += [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [0xB]), D.kid(SEND, [LOCK, 0, 0]), D.kid(COLOR, [0xE]),
                     D.kid(DRAW, [s16(x) & 0xFFFFFFFF, s16(y) & 0xFFFFFFFF, 0x8019DA00 + page * 0x40]), D.kid(COLOR, [1])]
            y += 15
            for i in range(count):
                kids.append(D.kid(DRAW, [s16(x) & 0xFFFFFFFF, s16(y) & 0xFFFFFFFF, 0x8019DB00 + page * 0x100 + i * 0x20]))
                y += 10
        out.append({'args': [BLIT], 'words': words, 'kids': kids})
    return out
