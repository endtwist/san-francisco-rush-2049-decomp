"""Seeds for prompt_box_title_draw (0x800DC88C) and prompt_box_title_three_options_draw (0x800DC99C): no session calls them. Rows 0 .. 3 and columns 0 and 1
(the record prompt_boxes[row * 2 + col]) with rectangles of positive and negative coordinates (x, y, width, height halfwords: odd and even widths and heights),
the option flags 0 and 1 for the three-option function, the strings as byte buffers at distinct addresses. The calls are the text lock (osRecvMesg / osSendMesg),
text_font_set, text_color_set, text_draw_wrapped, text_line_height and text_draw (registry calls: the declared log, with the results they return). Entry only; the
reference records the result (seed_cases.py). Use one entry function per ROM function: seeds_title, seeds_three.

With the callees running for real in the reference (seed_cases.py), text_font_set finds the font's resources in the resource slot table and text_draw_wrapped
reads the font tables: words no seed can invent. The seeds of title_draw, two_options_draw and text_draw (based()) therefore start from the whole memory of
a recorded session at a screen that holds the frontend fonts (image_state.py; PB_IMAGE=session:state, default the title screen of the menu_options session),
with their own prompt box record, title buffer and arguments on top, and the strings of the language data the image holds. Every seed carries the whole
image, so a run takes the seeds of one chunk (PB_CHUNK=i/n: the seeds i, i + n, ...; seed_cases.py --merge adds each chunk's records) and keeps the words
the reference touched (DC_SEED_TOUCHED=1)."""
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from image_state import image_words  # noqa: E402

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


IMAGE = os.environ.get('PB_IMAGE', 'menu_options:0x200')
TITLE = b'SAVE GHOST TO CONTROLLER PAK?\0'


def chunk(seeds):
    """the seeds of chunk PB_CHUNK=i/n (all of them without it)"""
    c = os.environ.get('PB_CHUNK')
    if not c:
        return seeds
    i, n = (int(x) for x in c.split('/'))
    return seeds[i::n]


def based(w, buf=None):
    """the words of the session image with the seed's words `w` on top (and, at `buf`, the title string)"""
    session, state = IMAGE.split(':')
    out = dict(image_words(session, int(state, 0)))
    out.update(w)
    if buf is not None:
        t = TITLE + b'\0' * (-len(TITLE) % 4)
        for i in range(0, len(t), 4):
            out[buf + i] = int.from_bytes(t[i:i + 4], 'big')
    return out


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
                out.append({'args': [row, col, buf], 'words': w, 'kids': kids, 'buf': buf})
    return [dict(args=x['args'], words=based(x['words'], x['buf']), kids=x['kids']) for x in chunk(out)]
