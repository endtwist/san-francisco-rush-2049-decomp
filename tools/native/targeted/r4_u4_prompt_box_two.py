"""Seeds for prompt_box_title_two_options_draw (0x800DCDF4): no session calls it. Rows 0 .. 3 and columns 0 and 1 (the record prompt_boxes[row * 2 + col]) with
rectangles of positive and negative coordinates, the option flag in {0, 1, 5}, line heights 12 and 17, the title buffer at distinct addresses, the two option strings
named by the language table (lang_text.strs entry 0x3B0) and the menu-asset table (lang_text.header +0x32 indexes lang_text.strings), tables inside lang_data. The calls
are the text lock, text_font_set, text_color_set, text_draw_wrapped, text_line_height and text_draw (registry calls: the declared log). Entry only; the reference
records the result (seed_cases.py). Shares the scene of r3_u4_prompt_box_title, and its image base (T.based, T.chunk): the reference runs the text callees
for real, on the fonts and the language data of the session image, so the option strings are the image's own (the table words below only steer the declared
log of the seed-log run)."""
import r3_u4_prompt_box_title as T

TEMPLATE = {'addr': 0x800DCDF4, 'sym': b'game/frontend/prompt_box_title_two_options_draw.c', 'ret': 'v', 'sp': 0x8081A538}
STRS, HDR, STRINGS = 0x8017A4E4, 0x8017A4EC, 0x8017A4F0
TAB, HTAB, STAB = 0x8019D600, 0x8019E000, 0x8019E100
MSG1, MSG2 = 0x8019DA00, 0x8019DA40


def seeds(D):
    out = []
    for row in range(4):
        for col in range(2):
            for rect in T.RECTS[:6]:
                for flag in (0, 1, 5):
                    x, y, wd, ht = [T.s16(v) for v in rect]
                    w = T.scene(row, col, rect)
                    n = 12 if (flag + row + col) % 2 else 17
                    idx = 3 + row
                    buf = 0x80155000 + 0x40 * (row * 2 + col)
                    h = ht - 40
                    cx = T.s16(T.cdiv(wd, 2) + x)
                    base = ht + y - n * 3
                    f = 1 if flag else 0
                    kids = [D.kid(T.COLOR, [1])] + T.lock(D, 11)
                    kids += [D.kid(T.WRAPPED, [T.s16(T.cdiv(wd, 2) + x), T.s16(T.cdiv(h, 2) + y + 20), wd, T.s16(h), -1, 0, buf]), D.kid(T.LINEH, [], n)]
                    kids += T.lock(D, 11 if f else 10) + [D.kid(T.COLOR, [1 if f else 0x16]), D.kid(T.DRAW, [cx, T.s16(base - (0 if f else 1) + n), MSG1])]
                    kids += T.lock(D, 10 if f else 11) + [D.kid(T.COLOR, [0x16 if f else 1]), D.kid(T.DRAW, [cx, T.s16(base - (1 if f else 0)), MSG2])]
                    out.append({'args': [flag, row, col, buf], 'words': w, 'kids': kids, 'buf': buf})
    return [dict(args=x['args'], words=T.based(x['words'], x['buf']), kids=x['kids']) for x in T.chunk(out)]
