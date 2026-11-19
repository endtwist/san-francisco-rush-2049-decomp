"""Seeds for draw_tex_rect (0x80087110): every comparison of the clip against the clip rectangle and of the empty-rectangle test taken
at its boundary (value = bound - 1, bound, bound + 1), for each flip / double-height flag and both draw modes. The sessions seldom put
a rectangle exactly on the clip edge. Entry only; the reference records the result (seed_cases.py)."""

FLAGS = 0x8012E608
CLIP_X0, CLIP_Y0, CLIP_X1, CLIP_Y1 = 0x8012E60C, 0x8012E668, 0x8012E610, 0x8012E674
MODE = 0x8014A248
CURSOR = 0x80149438
LIST = 0x80124FE8


def seeds(D):
    out = []
    x0, y0, x1, y1 = 4, 8, 315, 231
    rects = []
    for x in (x0 - 1, x0, x0 + 1):
        rects.append((x, 50, x + 20, 70))
    for y in (y0 - 1, y0, y0 + 1):
        rects.append((50, y, 70, y + 20))
    for r in (x1 - 1, x1, x1 + 1):
        rects.append((r - 20, 50, r, 70))
    for b in (y1 - 1, y1, y1 + 1):
        rects.append((50, b - 20, 70, b))
    for d in (-1, 0, 1):                       # right against x, bottom against y: the empty-rectangle test
        rects.append((60, 50, 60 + d, 70))
        rects.append((60, 50, 80, 50 + d))
    for flags in (0, 4, 8, 12, 0x8000, 0x8004, 0x800C):
        for mode in (0, 1):
            for (x, y, r, b) in rects:
                out.append({'args': [x, y, r, b, 17, 23],
                            'words': {FLAGS: flags, MODE: mode, CLIP_X0: x0, CLIP_Y0: y0, CLIP_X1: x1, CLIP_Y1: y1, CURSOR: LIST},
                            'kids': []})
    return out
