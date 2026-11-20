"""Seeds for prompt_box_title_draw (0x800DC88C) and prompt_box_title_three_options_draw (0x800DC99C): no session calls them. Rows 0 .. 3 and columns 0 and 1
(the record prompt_boxes[row * 2 + col]) with rectangles of positive and negative coordinates (x, y, width, height halfwords: odd and even widths and heights),
the option flags 0 and 1 for the three-option function, the strings as byte buffers at distinct addresses. The calls are the text lock (osRecvMesg / osSendMesg),
text_font_set, text_color_set, text_draw_wrapped, text_line_height and text_draw (registry calls: the declared log, with the results they return). Entry only; the
reference records the result (seed_cases.py). Use one entry function per ROM function: seeds_title, seeds_three."""

RECV, SEND, FONT, COLOR, WRAPPED, LINEH, DRAW = 0x80007270, 0x800075E0, 0x800B4200, 0x800B74A0, 0x800BE078, 0x800B3F50, 0x800B71D4
LOCK, BOXES = 0x801461D0, 0x80153FD8
RECTS = [(10, 20, 300, 100), (-7, 33, 301, 99), (160, -5, 64, 57), (0, 0, 321, 111), (123, 45, 2, 3), (-300, -200, 100, 50), (32000, 100, 100, 100), (4, 9, 0, 0)]


def s16(v):
    return ((v + 0x8000) & 0xFFFF) - 0x8000


def cdiv(a, b):
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


def halfwords(w, addr, hi, lo):
    w[addr] = ((hi & 0xFFFF) << 16) | (lo & 0xFFFF)


def scene(row, col, rect):
    w = {}
    base = BOXES + (row * 2 + col) * 44
    x, y, wd, ht = rect
    halfwords(w, base + 0x18, x, y)
    halfwords(w, base + 0x1C, wd, ht)
    return w


def lock(D, font):
    return [D.kid(RECV, [LOCK, 0, 1]), D.kid(FONT, [font], 5), D.kid(SEND, [LOCK, 0, 0])]


TEMPLATE_T = {'addr': 0x800DC88C, 'sym': b'game/frontend/prompt_box_title_draw.c', 'ret': 'v', 'sp': 0x8081A538}
TEMPLATE = TEMPLATE_T


def seeds(D):
    out = []
    for row in range(4):
        for col in range(2):
            for rect in RECTS:
                x, y, wd, ht = [s16(v) for v in rect]
                w = scene(row, col, rect)
                buf = 0x80155000 + 0x40 * (row * 2 + col)
                kids = lock(D, 11) + [D.kid(COLOR, [1]), D.kid(WRAPPED, [s16(cdiv(wd, 2) + x), s16(cdiv(ht, 2) + y), wd, ht, -1, 0, buf])]
                out.append({'args': [row, col, buf], 'words': w, 'kids': kids})
    return out
