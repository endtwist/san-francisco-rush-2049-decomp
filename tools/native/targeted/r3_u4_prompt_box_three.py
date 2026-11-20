"""Seeds for prompt_box_title_three_options_draw (0x800DC99C): no session calls it. Rows 0 .. 3 and columns 0 and 1 (the record prompt_boxes[row * 2 + col]) with
rectangles of positive and negative coordinates, the option flags f1 and f2 in {0, 1}, a line height of 12 and 17, the strings as byte buffers at distinct
addresses. The calls are the text lock, text_font_set, text_color_set, text_draw_wrapped, text_line_height and text_draw (registry calls: the declared log, with
the results they return). Entry only; the reference records the result (seed_cases.py). Shares the scene of r3_u4_prompt_box_title."""
import r3_u4_prompt_box_title as T

TEMPLATE = {'addr': 0x800DC99C, 'sym': b'game/frontend/prompt_box_title_three_options_draw.c', 'ret': 'v', 'sp': 0x8081A538}


def seeds(D):
    out = []
    for row in range(4):
        for col in range(2):
            for rect in T.RECTS[:6]:
                for f1 in (0, 1):
                    for f2 in (0, 1):
                        x, y, wd, ht = [T.s16(v) for v in rect]
                        w = T.scene(row, col, rect)
                        n = 12 if (f1 + f2 + row) % 2 else 17
                        buf, s1, s2, s3 = [0x80155000 + 0x40 * (row * 2 + col) + 0x10 * i for i in range(4)]
                        h = ht - 40
                        cx = T.s16(T.cdiv(wd, 2) + x)
                        base = ht + y - n * 3
                        anyf = 1 if (f1 or f2) else 0
                        kids = T.lock(D, 11) + [D.kid(T.COLOR, [1]),
                                                D.kid(T.WRAPPED, [T.s16(T.cdiv(wd, 2) + x), T.s16(T.cdiv(h, 2) + y + 20), wd, T.s16(h), -1, 0, buf]),
                                                D.kid(T.LINEH, [], n)]
                        kids += T.lock(D, 10 if f1 else 11) + [D.kid(T.COLOR, [0x16 if f1 else 1]), D.kid(T.DRAW, [cx, T.s16(base - (1 if f1 else 0)), s1])]
                        kids += T.lock(D, 10 if f2 else 11) + [D.kid(T.COLOR, [0x16 if f2 else 1]), D.kid(T.DRAW, [cx, T.s16(base - (1 if f2 else 0) + n), s2])]
                        kids += T.lock(D, 11 if anyf else 10) + [D.kid(T.COLOR, [1 if anyf else 0x16]),
                                                                D.kid(T.DRAW, [cx, T.s16(base - (0 if anyf else 1) + n * 2), s3])]
                        out.append({'args': [f1, row, col, f2, buf, s1, s2, s3], 'words': w, 'kids': kids})
    return out
