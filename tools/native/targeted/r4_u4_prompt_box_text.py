"""Seeds for prompt_box_text_draw (0x800DD0C0): no session calls it. Rows 0 .. 3 and columns 0 and 1 (the record prompt_boxes[row * 2 + col]) with rectangles of positive and
negative coordinates, the game state 0, 1 (wide: no bit of 0x7C03FFFE) and 2, 0x40000 (not wide), the option flag byte (+1 of the record) 0 / 1 / 7, line heights 12 and 17,
the language and menu-asset strings from tables inside lang_data. The calls are the text lock, text_font_set, text_color_set, text_strcpy, text_strcat, text_draw_wrapped,
text_line_height and text_draw (registry calls: the declared log). Entry only; the reference records the result (seed_cases.py). Shares the scene of r3_u4_prompt_box_title, and its image base (T.based, T.chunk): the reference runs the text callees
for real, on the fonts and the language data of the session image, so the strings are the image's own (the table addresses below only steer the declared
log of the seed-log run). Each rectangle class is taken for two of the four boxes of a row pair, to keep the run at 240 seeds of a whole image each."""
import r3_u4_prompt_box_title as T

TEMPLATE = {'addr': 0x800DD0C0, 'sym': b'game/frontend/prompt_box_text_draw.c', 'ret': 'v', 'sp': 0x8081A538}
STRS, HDR, STRINGS = 0x8017A4E4, 0x8017A4EC, 0x8017A4F0
TAB, HTAB, STAB = 0x8019D600, 0x8019E000, 0x8019E100
S1A0, S19C, S198, S3B0, SMENU = 0x8019DA00, 0x8019DA40, 0x8019DA80, 0x8019DAC0, 0x8019DB00
GSTATE = 0x801174B4
STRCPY, STRCAT = 0x800BE6A4, 0x800BE4F0
FR = 0x8081A400


def seeds(D):
    out = []
    for row in range(4):
        for col in range(2):
            for rect in T.RECTS[(row * 2 + col) % 2:6:2]:
                for gs in (0, 1, 2, 0x40000):
                    for flag in (0, 1, 7):
                        if gs in (1, 0x40000) and flag == 7:
                            continue
                        x, y, wd, ht = [T.s16(v) for v in rect]
                        w = T.scene(row, col, rect)
                        n = 12 if (flag + row + col + gs) % 2 else 17
                        idx = 4 + row
                        base = T.BOXES + (row * 2 + col) * 44
                        w[base] = flag << 16
                        w[GSTATE] = gs
                        wide = (gs & 0x7C03FFFE) == 0
                        v = 40 if wide else 20
                        h = ht
                        kids = T.lock(D, 11) + [D.kid(T.COLOR, [1]), D.kid(STRCPY, [FR, S1A0], 0), D.kid(STRCAT, [FR, S19C if wide else S198], 0)]
                        kids += [D.kid(T.WRAPPED, [T.s16(T.cdiv(wd, 2) + x), T.s16(T.cdiv(h - v, 2) + y + 20), wd, T.s16(h - v), -1, 0, FR])]
                        if wide:
                            f = 1 if flag else 0
                            cx = T.s16(T.cdiv(wd, 2) + x)
                            bs = ht + y - n * 3
                            kids += [D.kid(T.LINEH, [], n)]
                            kids += T.lock(D, 11 if f else 10) + [D.kid(T.COLOR, [1 if f else 0x16]), D.kid(T.DRAW, [cx, T.s16(bs - (0 if f else 1) + n), S3B0])]
                            kids += T.lock(D, 10 if f else 11) + [D.kid(T.COLOR, [0x16 if f else 1]), D.kid(T.DRAW, [cx, T.s16(bs - (1 if f else 0)), SMENU])]
                        kids += T.lock(D, 11)
                        out.append({'args': [row, col], 'words': w, 'kids': kids})
    return [dict(args=x['args'], words=T.based(x['words']), kids=x['kids']) for x in T.chunk(out)]
